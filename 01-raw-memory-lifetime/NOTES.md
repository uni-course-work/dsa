# Module 01: Raw Memory & Object Lifetime — Architecture & Design Notes (`01-01` to `01-07`)

## The Big Picture: Why Separate Storage from Lifetime?
In high-level C++, `new T[N]` allocates raw bytes **and** default-constructs `N` objects immediately. For containers (`vector`, `deque`, `hash_table`, `small_vector`), that is fatal:
1. You waste CPU constructing `capacity` objects when `size == 0`.
2. Types `T` without a default constructor (`T() = delete`) cannot be stored.
3. Moving or erasing elements requires destroying old objects in-place without freeing the underlying memory block.

Module 01 splits memory management into **four distinct layers**:
* **Raw Bytes (`raw_buffer`)** -> **Lifetime Ops (`construct_at` / `destroy_at`)** -> **Allocators (`arena` / `pool` / `dsa_allocator`)** -> **Smart Pointers (`unique_ptr` / `shared_ptr`)**

---

## 01-01: `dsa::raw_buffer<T>` — Aligned Uninitialized Storage

### What It Is & How It’s Built
* **Purpose:** Move-only RAII owner of a contiguous block of uninitialized, properly aligned heap bytes sized for `N` objects of type `T`.
* **Core Mechanics:**
  * Uses `::operator new(bytes, std::align_val_t{alignof(T)})` and `::operator delete(ptr, bytes, std::align_val_t{alignof(T)})`.
  * Stores `T* data_` and `std::size_t capacity_` (typed pointer for convenient pointer arithmetic, even though no `T` objects are alive yet).
  * **Move-only:** Copying a raw buffer is meaningless because `raw_buffer` doesn't know which slots hold live `T` objects. Move constructor/assignment uses `std::exchange` to leave the moved-from buffer empty (`nullptr, 0`).

### Trade-offs & Design Decisions
* **Zero-size (`capacity == 0`):** Returns `nullptr` without calling `::operator new`—avoiding wasted heap allocations for default-constructed empty containers.
* **Sized & Aligned Deallocation:** Passing both `bytes` and `std::align_val_t{alignof(T)}` to `::operator delete` lets the system allocator skip size-lookup metadata and handle over-aligned types (like SIMD vectors or cache-line-aligned structs) without UB.

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::allocator<T>::allocate(n)` / `deallocate(p, n)`, or `std::unique_ptr<std::byte[]>`.
* **Used In:** `01-03-arena_allocator` (owns the backing slab as `raw_buffer<std::byte>`), `02-02-vector` (or via `dsa_allocator`), `04-circular-buffer`, and `07-hash-tables`.

---

## 01-02: Uninitialized Lifetime Algorithms

### What They Are & How They’re Built
* **Purpose:** Safe primitives for starting and ending object lifetimes inside raw storage (`construct_at`, `destroy_at`, `destroy`, `uninitialized_copy`, `uninitialized_move`, `uninitialized_fill`).
* **Core Mechanics:**
  * `construct_at(T* p, Args&&... args)`: Invokes placement `new (static_cast<void*>(p)) T(std::forward<Args>(args)...)` and returns `std::launder(p)` (crucial when reusing storage so the compiler doesn't optimize using stale pointer provenance).
  * `destroy_at(T* p)`: Explicitly invokes `p->~T()`.
  * **Exception-Safe Rollback:** In `uninitialized_copy` / `fill` / `move`, if constructing the $k$-th element throws, a `catch (...)` block destroys elements $k-1$ down to $0$ in **reverse order** using `dsa::destroy_at` before rethrowing—preventing resource leaks and partial-construction bugs.
  * **Namespace Qualification:** Explicitly calling `dsa::construct_at` and `dsa::destroy_at` inside algorithms prevents Argument-Dependent Lookup (ADL) from colliding with `std::construct_at` / `std::destroy_at` when `T` lives in `std::`.

### Trade-offs & Design Decisions
* **Strong Exception Guarantee in Range Algorithms:** Reverse-order rollback ensures zero leaked objects on throw, at the cost of a small `try/catch` frame (optimized to zero overhead on the happy path via table-based unwinding).
* **Move vs. Copy Safety:** If `T`'s move constructor can throw, `uninitialized_move` cannot roll back the source range cleanly—which is why containers like `dsa::vector` check `std::is_nothrow_move_constructible_v<T>` before choosing move over copy during reallocation.

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `<memory>` (`std::construct_at`, `std::destroy_at`, `std::destroy`, `std::uninitialized_copy`, `std::uninitialized_move`, `std::uninitialized_fill`).
* **Used In:** Every single node-based and array-based container in the library (`vector`, `small_vector`, `deque`, `list`, `bst`, `heap`).

---

## 01-03: `dsa::arena_allocator` — Linear Bump Allocator

### What It Is & How It’s Built
* **Purpose:** Ultra-fast $O(1)$ linear allocator for phase-based or scoped allocations where objects share a lifetime and are freed all at once.
* **Core Mechanics:**
  * Owns a contiguous `raw_buffer<std::byte>` of size `capacity` and tracks a single `offset_` cursor.
  * `allocate(bytes, alignment)`: Rounds `offset_` up to the next multiple of `alignment` using overflow-safe power-of-two bitwise math (`(offset + align - 1) & ~(align - 1)`), checks `aligned_offset + bytes <= capacity`, advances `offset_`, and returns `buffer.data() + aligned_offset`.
  * `deallocate(...)`: Intentional no-op.
  * `reset()`: Resets `offset_ = 0` in $O(1)$ time, reusing the entire slab without touching the OS heap.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Fastest possible allocation (just a pointer bump + bounds check). | Cannot free individual allocations before `reset()`. |
| Zero per-allocation header overhead; perfect cache locality. | Fixed capacity (throws `std::bad_alloc` when full instead of chaining blocks). |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::pmr::monotonic_buffer_resource` (which additionally supports chaining fallback upstream buffers when the initial buffer fills up).
* **Used In:** Graph traversals (`13-*`), parser/AST nodes, temporary DP tables (`15-*`), and frame-scoped scratch memory.

---

## 01-04: `dsa::pool_allocator` — Fixed-Size Intrusive Free-List Allocator

### What It Is & How It’s Built
* **Purpose:** $O(1)$ allocation and individual $O(1)$ deallocation for uniform-size objects (like linked-list nodes or tree nodes).
* **Core Mechanics:**
  * Pre-allocates a slab divided into `N` equal slots of `slot_size >= sizeof(void*)` and `slot_align >= alignof(void*)`.
  * **Intrusive Free List:** When a slot is free, its own raw bytes store the `void* next` pointer to the next free slot—requiring **zero extra metadata memory**.
  * `allocate()`: Pops the head of the free list in $O(1)$.
  * `deallocate(void* p)`: Validates that `p` falls inside the slab and sits on an exact slot boundary (`(byte_ptr - base) % slot_size == 0`), then pushes `p` back onto the free list head in $O(1)$.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| $O(1)$ individual `allocate` **and** `deallocate` with zero fragmentation. | Every allocation is rounded up to `slot_size` (internal fragmentation if used for mixed sizes). |
| Strict pointer validation catches invalid/misaligned frees immediately. | Does not detect double-free unless you scan the free list or add debug bitmaps. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::pmr::unsynchronized_pool_resource` (which manages multiple size-class pools automatically).
* **Used In:** `03-linked-lists` (nodes), `09-binary-trees-bst` (tree nodes), `10-balanced-ordered-structures` (AVL/RB nodes), and `12-tries`.

---

## 01-05: `dsa::dsa_allocator<T>` — Type-Erased Allocator Adapter

### What It Is & How It’s Built
* **Purpose:** Bridges your custom memory backends (`Global heap`, `arena_allocator&`, `pool_allocator&`) to the C++ `std::allocator_traits` container model.
* **Core Mechanics:**
  * Lightweight value handle holding a tagged union / backend pointer (non-owning reference to `arena_allocator` or `pool_allocator`, or global default).
  * **Cross-Type Rebinding (`rebind<U>` & converting constructor `dsa_allocator(const dsa_allocator<U>&)`):** Essential because a container like `std::list<int>` asks for `dsa_allocator<int>`, then internally rebinds it to `dsa_allocator<Node<int>>` to allocate list nodes.
  * **Equality (`operator==`):** Two `dsa_allocator` instances compare equal **if and only if** they point to the exact same backend instance (so `vector::swap` or move-assignment knows whether memory from one allocator can be freed by the other).

### Trade-offs & Design Decisions
* **Non-owning handle:** Copying `dsa_allocator` is trivial ($O(1)$), meaning passing allocators by value into containers is cheap, while the caller retains lifetime ownership of the underlying `arena_allocator` or `pool_allocator`.
* **Propagate-on-copy/move traits:** Configuring `propagate_on_container_move_assignment` / `swap` dictates whether moving a `dsa::vector` transfers its arena handle or keeps the destination's arena.

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::pmr::polymorphic_allocator<T>` (which wraps `std::pmr::memory_resource*`).
* **Used In:** Every container from Module 02 onward (`dsa::vector`, `dsa::string`, `dsa::list`, `dsa::bst`, etc.) as the default `Allocator = dsa_allocator<T>` template parameter.

---

## 01-06: `dsa::unique_ptr<T, Deleter>` — Zero-Overhead Exclusive Ownership

### What It Is & How It’s Built
* **Purpose:** Move-only RAII smart pointer guaranteeing single, unambiguous ownership of a heap resource with deterministic cleanup on scope exit.
* **Core Mechanics:**
  * Stores `T* ptr_` and `[[no_unique_address]] Deleter deleter_`.
  * **Zero-Size Deleter Optimization:** Using `[[no_unique_address]]` (C++20) ensures that when `Deleter` is stateless (like `default_delete<T>` or a captureless lambda), `sizeof(dsa::unique_ptr<T>) == sizeof(T*)` (8 bytes on 64-bit)—zero memory overhead compared to a raw pointer.
  * **Move-Only Semantics:** Copy constructor and copy assignment are `= delete`. Move constructor transfers `ptr_` via `std::exchange(other.ptr_, nullptr)` and moves `deleter_`.
  * **Self-Reset Guard (`reset(T* p = nullptr)`):** Always save `T* old = std::exchange(ptr_, p);` *before* calling `if (old) deleter_(old);`. If `old->~T()` indirectly accesses this `unique_ptr` during destruction, `ptr_` already holds its new valid state (preventing double-free or dangling observation).
  * **`make_unique<T>(args...)`:** Wraps `new T(std::forward<Args>(args)...)` inside a single function call, preventing exception-safety leaks when multiple arguments are evaluated in a single expression (e.g., `foo(make_unique<A>(), may_throw())`).

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Zero runtime overhead over a raw pointer (`sizeof == 8` bytes, no ref-count atomics). | Cannot be copied; transferring ownership requires explicit `std::move`. |
| Custom deleters bake into the static type (inlined by the compiler). | Different deleters produce distinct C++ types (`unique_ptr<T, D1>` != `unique_ptr<T, D2>`). |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::unique_ptr<T, Deleter>` and `std::make_unique<T>` (`<memory>`).
* **Used In:** Binary trees (`09-binary-trees-bst` child pointers), trie nodes (`12-strings-tries`), Pimpl idioms, and owning dynamic resources inside RAII classes.

---

## 01-07: `dsa::shared_ptr<T>` & `dsa::weak_ptr<T>` — Reference-Counted Shared Ownership

### What It Is & How It’s Built
* **Purpose:** Shared ownership of a dynamically allocated object across multiple owners (`shared_ptr`), paired with non-owning observers (`weak_ptr`) that break reference cycles and safely check object liveness.
* **Core Mechanics (The Control Block Architecture):**
  * `shared_ptr<T>` holds **two pointers** (`sizeof == 16` bytes):
    1. `T* ptr_`: Direct pointer to the managed object (fast dereference `*p` / `p->` without indirecting through the control block, and supports aliasing constructors).
    2. `ControlBlock* ctrl_`: Pointer to a heap-allocated control block holding `strong_count` and `weak_count`.
  * **Two-Counter Lifecycle (`strong_count` & `weak_count`):**
    * **`strong_count`:** Number of active `shared_ptr` owners. When `strong_count` hits `0`, the managed object `T` is **destroyed** (`destroy_at(ptr_)`), even if `weak_ptr`s still exist.
    * **`weak_count`:** Number of active `weak_ptr`s **plus 1** (a collective sentinel representing all `shared_ptr`s while `strong_count > 0`). When `strong_count` hits `0`, that sentinel `+1` is decremented. The control block itself is freed **only when `weak_count == 0`**.
  * **`weak_ptr::lock()`:** Safely checks if `strong_count > 0`. If alive, increments `strong_count` and returns a valid `shared_ptr<T>`; if `strong_count == 0`, returns an empty `shared_ptr<T>{}` (eliminating dangling-pointer races).
  * **`make_shared<T>(args...)`:** Allocates the `ControlBlock` and the `T` storage together in **one single heap allocation** instead of two separate `new` calls—cutting allocator overhead in half and keeping `T` cache-adjacent to its counters.
  * **Overflow Protection:** Checks `strong_count` / `weak_count` against `std::numeric_limits<std::size_t>::max()` before incrementing.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Safe shared lifetime across graphs, caches, and callbacks; `weak_ptr` breaks parent-child cycles cleanly. | `sizeof(shared_ptr) == 16` bytes (2x raw pointer) plus control block heap allocation. |
| `make_shared` fuses control block + object into 1 allocation for better cache locality. | With `make_shared`, the *memory* of `T` stays allocated until the last `weak_ptr` dies (even though `T::~T()` already ran when `strong_count` hit 0). |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::shared_ptr<T>`, `std::weak_ptr<T>`, and `std::make_shared<T>` (`<memory>`). (Note: `std::shared_ptr` uses atomic increments/decrements for thread safety, whereas single-threaded DSA builds avoid atomic lock prefixes when concurrency isn't needed).
* **Used In:** Cyclic graphs (`13-graph-foundations`), doubly-linked parent back-pointers, shared AST/expression DAGs, and memoization caches (`15-dynamic-programming-i`).

---

## Module 01 Architecture Summary & Decision Matrix

### How All 7 Components Fit Together

| **Component** | **Primary Role** | **Allocation Cost** | **Deallocation Model** | **C++ Standard Counterpart** |
|---|---|---|---|---|
| **`raw_buffer<T>`** | Owns aligned uninitialized bytes | 1 heap call (`::operator new`) | Automatic on scope exit (RAII) | `std::allocator::allocate` |
| **`uninitialized_*`** | Constructs/destroys `T` in raw bytes | Zero (placement `new`) | Explicit `destroy_at` + rollback | `std::construct_at` / `destroy` |
| **`arena_allocator`** | Linear bump allocation | $O(1)$ pointer bump | Bulk `reset()` only (no-op free) | `std::pmr::monotonic_buffer_resource` |
| **`pool_allocator`** | Fixed-slot node allocation | $O(1)$ free-list pop | $O(1)$ individual free-list push | `std::pmr::unsynchronized_pool_resource` |
| **`dsa_allocator<T>`** | Adapts backends to containers | Delegates to backend | Delegates to backend | `std::pmr::polymorphic_allocator<T>` |
| **`unique_ptr<T>`** | Exclusive single ownership | 1 heap call (`make_unique`) | Deterministic on scope exit | `std::unique_ptr<T>` |
| **`shared_ptr<T>`** | Shared reference-counted ownership | 1 (`make_shared`) or 2 calls | When last `shared_ptr` dies | `std::shared_ptr<T>` / `weak_ptr<T>` |

### Quick Decision Guide: Which Tool Should I Reach For?
1. **Building a contiguous container (`vector`, `ring_buffer`, `hash_table`)?**
   * Use `dsa_allocator<T>` + `uninitialized_move` / `uninitialized_copy` / `destroy_at`.
2. **Building a node-based container (`linked_list`, `bst`, `trie`) with uniform node sizes?**
   * Back `dsa_allocator<Node>` with a **`pool_allocator`** for $O(1)$ node reuse and zero heap fragmentation.
3. **Running a graph traversal, parser, or temporary algorithm where everything dies together at the end?**
   * Back `dsa_allocator<T>` with an **`arena_allocator`** and call `reset()` once at the end.
4. **Managing a single polymorphic or heap-owned object with one clear owner?**
   * Use **`dsa::unique_ptr<T>`** (`make_unique`).
5. **Managing shared nodes in a DAG or parent-child structure that might have back-references?**
   * Use **`dsa::shared_ptr<T>`** (`make_shared`) for owning edges and **`dsa::weak_ptr<T>`** for back-edges.
