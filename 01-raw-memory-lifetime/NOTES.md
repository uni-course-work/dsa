# Module 01: C++ Raw Memory & Custom Allocators

## 1. Architecture Overview: How the Stack Fits Together

In C++, `new T[N]` couples memory allocation (reserving bytes from the OS) with object construction (running `T::T()`). High-performance containers and systems separate these two responsibilities into distinct layers.

## 2. 01-01: `dsa::raw_buffer<T>` (Untyped Raw Memory RAII)

### What It Does

- Reserves a contiguous block of uninitialized heap bytes sized and aligned for `N` elements of type `T`.
- Automatically releases the raw storage on destruction without calling any `T::~T()` destructors.

### How & Why It Works That Way

- **Aligned Allocation (`::operator new` / `::operator delete`):** Passes `std::align_val_t{alignof(T)}` so over-aligned types (such as `alignas(32)` SIMD structs) never trigger hardware misalignment faults.
- **Separation of Concerns:** Containers like `std::vector` maintain spare capacity (`capacity > size`) where objects do not exist yet. Using `new T[N]` would waste CPU cycles default-constructing unused slots—or fail to compile if `T` lacks a default constructor.
- **Move-Only Ownership:** Copying is deleted (`= delete`) to prevent double-frees; moving transfers the raw pointer and zeroes the moved-from object via `std::exchange`.

### Trade-offs & Usage

- **Pros:** Zero construction overhead; full RAII leak safety for raw bytes.
- **Cons:** The caller must track which slots hold live objects and destroy them before `raw_buffer` goes out of scope.

## 3. 01-02: Uninitialized Object Algorithms

### What They Do

Manage the lifecycle of real C++ objects inside raw storage (`raw_buffer`, arenas, or pools):

- `construct_at(ptr, args...)`: Starts an object's lifetime at `ptr` via placement `::new` with perfect forwarding.
- `destroy_at(ptr)` & `destroy(first, last)`: Ends object lifetimes by invoking `~T()` in forward order without freeing underlying memory.
- `uninitialized_copy` / `uninitialized_move` / `uninitialized_fill`: Populates an uninitialized destination range one element at a time using constructors rather than `operator=` (which assumes an already-live object).

### How & Why They Work That Way

- **Voidifying Pointers:** Casting through `const_cast<void*>(static_cast<const volatile void*>(ptr))` and using `std::addressof(*itr)` ensures placement `new` works even if `T` is `const`/`volatile` or overloads `operator&`.
- **Reverse-Order Exception Rollback:** If element `k` throws during construction, `catch (...)` walks backward from `k - 1` down to `first`, calling `destroy_at` on every constructed element before rethrowing (`throw;`):
  - `uninitialized_copy` provides the strong exception guarantee (source unchanged, partial destination cleaned up).
  - `uninitialized_move` prevents memory leaks on throw, though previously moved-from source objects remain in a valid-but-unspecified state (containers use `std::move_if_noexcept` to preserve strong guarantees).

## 4. 01-03: `dsa::arena_allocator` (Linear / Bump Allocator)

### What It Does

Pre-allocates a single fixed `raw_buffer<std::byte>` and hands out variable-sized, properly aligned memory slices in $O(1)$ time by advancing a byte offset (`used_`). Individual allocations cannot be freed; `reset()` wipes the entire arena back to `used_ = 0` in $O(1)$ time.

### How & Why It Works That Way

- **Bitwise Power-of-Two Alignment:**

  ```cpp
  const std::size_t mask = alignment - 1;
  const std::size_t aligned = (used_ + mask) & ~mask;
  ```

  Adding `alignment - 1` pushes any unaligned offset past the next boundary, and `& ~mask` clears the lower bits to round down to an exact multiple of `alignment`.
- **Overflow-Safe Bounds Checking:** Checks `used_ > SIZE_MAX - mask` and `bytes > capacity() - aligned` instead of `aligned + bytes > capacity()` so huge `bytes` arguments (like `SIZE_MAX`) cannot wrap around to small numbers.

### Trade-offs & Usage

- **Pros:** Fastest possible allocation (a few CPU instructions, zero fragmentation, zero per-allocation metadata headers).
- **Cons:** Cannot reclaim individual objects until `reset()`; `reset()` does not run destructors.
- **Where Used:** Game engines (per-frame temporary allocations), compilers (AST nodes during parsing), and web servers (per-HTTP-request scratch memory).

## 5. 01-04: `dsa::pool_allocator` (Fixed-Slot Free-List Allocator)

### What It Does

Divides a single `raw_buffer<std::byte>` into `N` equal-sized, aligned slots and supports both $O(1)$ `allocate()` and $O(1)$ individual `deallocate(ptr)`.

### How & Why It Works That Way

- **Intrusive Free List (Zero Extra Memory):**

  ```cpp
  struct FreeNode { FreeNode* next; };
  ```

  When a slot is unused, its raw bytes store a `FreeNode*` pointing to the next free slot. Every slot's stride is clamped to at least `sizeof(FreeNode)` and aligned to `alignof(FreeNode)`, then rounded up to a multiple of `effective_alignment`.
- **Defensive `deallocate(ptr)` Validation:** Before mutating `free_head_` or `available_`, `deallocate` rejects:
  1. Null pointers (`ptr == nullptr`).
  2. Foreign pointers outside `[base, base + capacity * stride)`.
  3. Misaligned pointers (`(addr - base) % stride != 0`).
  4. Double-frees (walking `free_head_` to confirm `ptr` is not already free).

### Trade-offs & Usage

- **Pros:** $O(1)$ individual allocation and deallocation; zero external fragmentation; tight cache locality.
- **Cons:** Every slot must fit within one fixed `block_size` and `block_alignment`.
- **Where Used:** Node-based containers (`std::list`, `std::map`, `std::set`), particle/projectile systems, network packet buffers, and ECS components.

## 6. 01-05: `dsa::dsa_allocator<T>` (C++20 Allocator Traits Adapter)

### What It Does

Wraps global `::operator new`, an `arena_allocator&`, or a `pool_allocator&` inside a standard C++20 typed allocator interface (`value_type`, `allocate(n)`, `deallocate(p, n)`, `max_size()`, `operator==`) compatible with `std::allocator_traits` and STL containers (`std::vector`, `std::list`).

### How & Why It Works That Way

- **Non-Owning Handle:** `arena_allocator` and `pool_allocator` are non-copyable, whereas STL containers require allocators to be copyable. `dsa_allocator<T>` stores only a backend enum tag and a non-owning pointer (`arena_*` or `pool_*`).
- **Converting Rebind Constructor (`template <typename U> dsa_allocator(const dsa_allocator<U>&)`):** Allows `std::list<int, dsa_allocator<int>>` to rebind `dsa_allocator<int>` to `dsa_allocator<ListNode<int>>` while keeping the exact same underlying arena or pool. Pool size/alignment compatibility is re-checked in `allocate(n)` so rebound node types that exceed slot bounds throw `std::invalid_argument`.

## 7. 01-06: `dsa::unique_ptr<T, Deleter>` (Exclusive Ownership RAII)

### What It Does

Enforces strictly one owner for a dynamically allocated object and automatically invokes a stored `Deleter` when destroyed, reassigned, or reset.

### How & Why It Works That Way

- **Move-Only Semantics:** Copy constructor and copy assignment are `= delete` to prevent accidental double-frees. Moving (`std::move`) transfers `ptr_` and `deleter_` while leaving the source pointer `nullptr`.
- **Zero-Overhead Empty Deleter (`[[no_unique_address]]`):** Allows stateless deleters (such as `dsa::default_delete<T>`) to occupy `0` bytes inside the object layout, keeping `sizeof(dsa::unique_ptr<T>) == sizeof(T*)`.
- **Re-Entrancy-Safe `reset(new_ptr)`:**

  ```cpp
  T* old = std::exchange(ptr_, new_ptr);
  if (old != nullptr) {
    deleter_(old);
  }
  ```

  Updating `ptr_` before calling `deleter_(old)` guarantees that if `old`'s destructor indirectly inspects or resets this `unique_ptr`, `old` will never be deleted twice.
- **Constrained Single-Argument Constructor:** `explicit unique_ptr(T* ptr)` requires `std::is_default_constructible_v<Deleter>`, which prevents instantiating a stateful custom deleter without providing its required state.

### Trade-offs & Usage

- **Pros:** Zero runtime overhead over a raw pointer; unambiguous single ownership; supports stateful and move-only custom deleters (e.g., returning slots to a `pool_allocator`).
- **Cons:** Cannot be shared across multiple owners without transferring ownership.
- **Where Used:** Default smart pointer in modern C++; factory return values (`make_unique`), polymorphic base pointers, PIMPL idioms, and recursive tree nodes (`BinaryTree`, `Trie`).

## 8. 01-07: `dsa::shared_ptr<T>` & `dsa::weak_ptr<T>` (Reference-Counted Ownership)

### What They Do

- `shared_ptr<T>`: Allows multiple owners to co-own a single heap-allocated object; automatically destroys the object when the last `shared_ptr` exits scope.
- `weak_ptr<T>`: Observes a `shared_ptr`-managed object without incrementing `strong_count`, preventing circular-reference memory leaks and safely testing liveness via `expired()` and `lock()`.

### How & Why They Work That Way

- **Heap Control Block Architecture:**
  - `strong_count` tracks live `shared_ptr` owners. When `strong_count` drops to `0`, the managed `T` object is deleted (`delete old_ptr`) and the collective weak reference is decremented (`--weak_count`).
  - `weak_count` keeps the control block alive so remaining `weak_ptr`s can safely call `expired()` without reading freed memory. When `weak_count` drops to `0`, the `control_block` itself is deleted.
- **Leak-Safe Construction:** `explicit shared_ptr(T* ptr)` wraps `ptr` in a temporary `dsa::unique_ptr<T>` before allocating `control_block` so `ptr` is never leaked if `new control_block` throws `std::bad_alloc`.
- **Overflow & Strong Exception Guarantees:**
  - Copy constructors and `weak_ptr::lock()` check `count == std::numeric_limits<std::size_t>::max()` and throw `std::overflow_error` before mutating counts.
  - Copy assignment uses copy-and-swap (`shared_ptr(other).swap(*this)`), ensuring `*this` remains completely unchanged if an overflow exception is thrown.

### Trade-offs & Usage

- **Pros:** Automatic lifetime management across shared graphs; breaks parent-child cycles via `weak_ptr`.
- **Cons:** Extra heap allocation for the control block; footprint is `2 * sizeof(void*)` (`ptr_` + `ctrl_`); non-atomic counts in this implementation are single-threaded only.
- **Where Used:** Shared graph nodes, asset/resource caches, parent back-pointers in trees (`weak_ptr`), and observer/callback registrations.

## 9. Quick Decision Matrix: Which Tool to Pick?

| Scenario | Best Choice | Why |
| :--- | :--- | :--- |
| Contiguous raw storage for a custom container (`vector`, hash table) | `raw_buffer<T>` + 01-02 algos | Separates capacity from construction with exception-safe rollback |
| Thousands of short-lived, mixed-size objects freed together | `arena_allocator` | $O(1)$ bump allocation and $O(1)$ bulk `reset()` |
| Frequent single-object alloc/free of identical sizes (nodes, entities) | `pool_allocator` | $O(1)$ alloc & free with zero heap fragmentation |
| Using an STL container (`std::vector`, `std::list`) with an arena/pool | `dsa_allocator<T>` | Bridges C++20 `allocator_traits` to your custom resources |
| Single clear owner of a heap object or tree node | `unique_ptr<T>` | Zero runtime overhead; prevents accidental copies |
| Multiple owners sharing an object across scopes/graphs | `shared_ptr<T>` | Automatically destroys object when last owner exits |
| Back-pointer to a `shared_ptr` parent or optional cache reference | `weak_ptr<T>` | Prevents circular memory leaks; safe `.lock()` promotion |