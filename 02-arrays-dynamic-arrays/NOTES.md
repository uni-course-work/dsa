# Module 02: Arrays & Dynamic Arrays — Architecture & Design Notes (`02-01` to `02-09`)

## The Big Picture: Contiguous Memory & Cache Locality
Every structure in Module 02 stores elements in **contiguous memory**. On modern CPUs, contiguous layouts outperform pointer-based structures (`03-linked-lists`, `09-bst`) in real-world speed because hardware prefetchers pull entire 64-byte cache lines into L1/L2 cache ahead of sequential reads.

Module 02 explores the **spectrum of contiguous storage**:
* **Owning Fixed/Dynamic:** `Fixed array` (`02-01`) -> `Dynamic vector` (`02-02`) -> `Small vector` (`02-03`)
* **Circular & Non-Owning:** `Ring buffer` (`02-04`) -> `Span view` (`02-05`)
* **Specialized Packed Layouts:** `Small string` (`02-06`) -> `Packed bits` (`02-07`, stretch)

---

## 02-01: Fixed Array (`dsa::array<T, N>`)

### What It Is & How It’s Built
* **Purpose:** Fixed-size, stack-friendly array with value semantics, bounds-checked access (`at()`), iterators, and C++ structured bindings (`auto [a, b] = arr;`).
* **Core Mechanics:**
  * **Aggregate Type:** No user-declared constructors, private non-static data members, or virtual functions—enabling brace initialization (`dsa::array<int, 3>{1, 2, 3}`) and trivial copy/move when `T` is trivial.
  * **Zero-Size Specialization (`N == 0`):** Because `T elems[0]` is illegal in C++, `dsa::array<T, 0>` holds a dummy empty member so `begin() == end()` (`nullptr`), `empty() == true`, and `at(0)` throws `std::out_of_range`.
  * **Tuple Protocol:** Specializing `std::tuple_size`, `std::tuple_element`, and `get<I>` enables C++ structured bindings.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Zero heap allocation; `sizeof(dsa::array<T, N>) == N * sizeof(T)` for $N > 0$. | Size `N` must be a compile-time constant (`constexpr`). |
| Does not decay to `T*` when passed by value (unlike `T arr[N]`). | Moving an `array<T, N>` is $O(N)$ element-by-element. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::array<T, N>` (`<array>`).
* **Used In:** Fixed-dimension matrices (`19-math-geometry`), fixed-degree graph edges, and small lookup tables.

---

## 02-02: Dynamic Vector (`dsa::vector<T, Allocator>`)

### What It Is & How It’s Built
* **Purpose:** Resizable contiguous array combining $O(1)$ random access with amortized $O(1)$ tail insertion (`push_back` / `emplace_back`) and full `dsa_allocator` integration.
* **Core Mechanics:**
  * **Three-Member State:** Tracks `data_`, `size_`, and `capacity_`, plus `[[no_unique_address]] Allocator alloc_`.
  * **RAII `allocation_guard`:** During reallocation, a stack-local guard owns the newly allocated raw buffer and tracks constructed elements. If any constructor throws mid-transfer, the guard destroys constructed elements in reverse and deallocates the raw buffer—giving a **Strong Exception Guarantee**.
  * **Move vs. Copy on Reallocation:** Uses `uninitialized_move` only when `std::is_nothrow_move_constructible_v<T> || !std::is_copy_constructible_v<T>`; otherwise falls back to `uninitialized_copy` so a throwing move never corrupts the original buffer.
  * **Self-Aliasing Safety:** `push_back(v)` or `insert(pos, v)` when full constructs the new element in the *new* buffer *before* destroying and freeing the old buffer.
  * **Allocator Propagation:** Honors `POCCA`, `POCMA`, and `POCS` traits so moving or swapping vectors backed by different `arena_allocator` or `pool_allocator` instances stays memory-safe.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Best-in-class CPU cache locality and $O(1)$ indexing (`v[i]`). | Any reallocation invalidates **all** pointers, references, and iterators. |
| Amortized $O(1)$ `push_back` via geometric capacity growth ($1.5\times$ or $2\times$). | Middle `insert` / `erase` is $O(N)$ due to shifting elements. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::vector<T, Allocator>` (`<vector>`).
* **Used In:** Backing storage for heaps (`08-*`), hash table buckets (`07-*`), graph adjacency lists (`13-*`, `14-*`), DP tables (`15-*`, `16-*`), and `SOLVE` problems (`02-08`, `02-09`).

---

## 02-03: Small Vector (`dsa::small_vector<T, N, Allocator>`)

### What It Is & How It’s Built
* **Purpose:** Hybrid vector combining `dsa::array`'s zero-heap speed for small sizes ($\le N$) with `dsa::vector`'s unbounded heap growth beyond $N$.
* **Core Mechanics:**
  * Stores an inline uninitialized byte buffer (`alignas(T) std::byte inline_buf_[N * sizeof(T)]`) inside the object; `data_` initially points to `inline_buf_` (`capacity_ == N`).
  * Once `size_ == N`, pushing another element allocates a heap buffer via `dsa_allocator`, moves/copies the $N$ inline elements onto the heap, destroys the inline copies, and switches `data_` to the heap.
  * **Move/Swap Trade-off:** When inline (`is_small() == true`), move/swap must move elements one-by-one in $O(N)$ instead of stealing a heap pointer in $O(1)$, and invalidates iterators into the inline storage.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Eliminates heap allocations for small collections ($\le N$ items). | Larger stack footprint (`sizeof` includes `N * sizeof(T)`). |
| Keeps small datasets hot in L1 stack cache alongside local variables. | Move/swap is $O(N)$ when inline (cannot just swap pointers). |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** No standard equivalent yet (`llvm::SmallVector<T, N>`, `boost::container::small_vector<T, N>`).
* **Used In:** Sparse graph adjacency lists (`13-*`), recursion worklists, and temporary node buffers.

---

## 02-04: Ring Buffer (`dsa::ring_buffer<T, Allocator>`)

### What It Is & How It’s Built
* **Purpose:** Fixed-capacity (or growable) circular FIFO queue stored in a single contiguous buffer, achieving $O(1)$ `push_back`, `push_front`, `pop_front`, and `pop_back` without shifting elements.
* **Core Mechanics:**
  * Uses raw uninitialized storage (`raw_buffer<T>` / `dsa_allocator`) plus `head_` (index of oldest element), `size_` (number of live elements), and `capacity_`.
  * **Wrap-Around Arithmetic:** Physical slot for logical index `i` is `(head_ + i) % capacity_` (or `(head_ + i) & (capacity_ - 1)` when `capacity_` is a power of two).
  * **Tracking `size_` vs. Sentinel Slot:** Explicitly storing `size_` cleanly distinguishes **empty** (`size_ == 0`) from **full** (`size_ == capacity_`) without wasting a buffer slot or needing `head_ == tail_` ambiguity checks.
  * **Destructor / Clear:** Destroys only the `size_` live elements along the wrapped range `[head_, head_ + size_)` in logical order.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| $O(1)$ double-ended push/pop with contiguous cache locality and zero per-node allocations. | Logical range can split across the physical end-to-start boundary (cannot expose a single raw `T*` span when wrapped). |
| Bounded memory footprint when used as a fixed-capacity queue. | Growing a full ring buffer requires unwrapping elements into linear order during reallocation. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::deque<T>` (segmented chunks, unbounded) or `boost::circular_buffer<T>` (exact match).
* **Used In:** Module `04-stacks-queues-deques` (array-backed queues/deques), BFS queues (`13-graph-foundations`), and sliding-window buffers.

---

## 02-05: Span View (`dsa::span<T, Extent>`)

### What It Is & How It’s Built
* **Purpose:** Lightweight, non-owning "fat pointer" (`T* ptr_` + `std::size_t size_`) representing a contiguous sequence of objects without copying or taking ownership.
* **Core Mechanics:**
  * **Trivial Value Semantics:** `sizeof(dsa::span<T>) == 16` bytes (two registers—passed by value in CPU registers on System V ABI).
  * **Slicing Operations (`first(n)`, `last(n)`, `subspan(offset, count)`):** Adjust pointer and length in $O(1)$ with zero allocations.
  * **Const-Correctness (`span<const T>` vs. `const span<T>`):** `const span<T>` means the *view* cannot be reseated, while `span<const T>` means the *viewed elements* cannot be modified (analogous to `T* const` vs. `const T*`).

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Decouples algorithms from container types (accepts `array`, `vector`, `small_vector`, C arrays). | Non-owning: caller must ensure the underlying buffer outlives the `span` (dangling risk if backing `vector` reallocates). |
| Zero allocation and $O(1)$ sub-slicing. | Only works on contiguous memory (cannot wrap a `ring_buffer` or `linked_list`). |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::span<T, Extent>` (`<span>`, C++20).
* **Used In:** Divide-and-conquer slices (`05-recursion-divide-conquer`), sorting algorithms (`06-sorting`), and binary search helpers.

---

## 02-06: Small String (`dsa::string`)

### What It Is & How It’s Built
* **Purpose:** Owning, null-terminated character sequence that avoids heap allocations for short strings using a compact 24-byte Small String Optimization (SSO) `union` layout.
* **Core Mechanics (The Remaining-Capacity Trick):**
  * Total `sizeof(dsa::string) == 24` bytes on 64-bit, split into a `union` of two layouts:
    * **Heap Layout (24 bytes):** `char* ptr` (8B), `std::size_t size` (8B), `std::size_t capacity` (8B, with the **most significant bit (MSB) set to `1`** as the heap flag).
    * **SSO Inline Layout (24 bytes):** `char buf[23]` (23 payload bytes) + `uint8_t rem_cap` (byte 23, storing `23 - size`, with MSB `0`).
  * **Why `rem_cap = 23 - size` Is Clever:** When `size == 23` (maximum inline string), `rem_cap == 0`—which **doubles as the mandatory `'\0'` null terminator** at index 23. That squeezes **23 inline characters** into a 24-byte struct (matching `libc++`'s SSO design).
  * **Embedded NUL Support:** Tracks explicit `size_` rather than relying on `std::strlen`, so `dsa::string` handles embedded `'\0'` bytes cleanly while maintaining a trailing `'\0'` for `.c_str()`.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| Zero heap allocations for strings up to 23 bytes (covers most identifiers, tokens, and keys). | Moving an SSO string must copy 24 bytes (still tiny—3 registers) and invalidates pointers into the string. |
| `sizeof == 24` bytes (more compact than `libstdc++`'s 32-byte `std::string`). | Bit-masking the MSB of `capacity` requires careful flag handling on every `size()` / `capacity()` call. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::string` (`<string>`) and `std::string_view` (non-owning character slice).
* **Used In:** `12-strings-tries` (pattern matching, KMP, Z-algorithm, tries) and key storage in `07-hashing`.

---

## 02-07: Packed Bits (`dsa::vector<bool>`) *(Stretch — Not Yet Built)*

### What It Is & How It’s Built
* **Purpose:** Space-optimized specialization of `dsa::vector` that packs **8 booleans per byte** (64 booleans per `uint64_t` word) instead of 1 byte per `bool`—an **$8\times$ memory reduction**.
* **Core Mechanics (The Proxy Reference Pattern):**
  * **The C++ Addressability Problem:** C++ cannot form a `bool&` reference to a single bit inside a `uint64_t` word, so `v[i]` **cannot** return `bool&`.
  * **Proxy `reference` Class:** `v[i]` returns a lightweight value object (`bit_reference`) holding `(uint64_t* word_ptr, uint64_t mask)`:
    * `operator bool() const`: Reads `(word & mask) != 0`.
    * `operator=(bool val)`: Sets (`*word |= mask`) or clears (`*word &= ~mask`) the single bit using bitwise operations.
    * `flip()`: Toggles the bit via `*word ^= mask`.
  * **Word Indexing:** Uses `word_idx = i >> 6` (`i / 64`) and `bit_mask = 1ULL << (i & 63)` (`i % 64`) for fast bit addressing.

### Trade-offs & Design Decisions

| **Pros** | **Cons** |
|---|---|
| $8\times$ denser memory footprint—fits $8\times$ more flags in L1/L2 cache (ideal for prime sieves and visited arrays). | **Not a standard container:** `&v[0]` is not a `bool*`, `auto& x = v[0]` fails to compile (must use `auto&&` or `bool`), and concurrent writes to adjacent bits in the same 64-bit word cause data races. |
| Enables word-level bulk operations (clearing/counting 64 bits at once via `std::popcount`). | Slightly more CPU instructions per single-element access (shift + mask) compared to byte-addressed `vector<uint8_t>`. |

### C++ Standard Equivalent & Upcoming Usage
* **C++ Alternative:** `std::vector<bool>` (`<vector>`) and `std::bitset<N>` (compile-time fixed size).
* **Used In:** Graph `visited` arrays (`13-graph-foundations`), Bloom filters (`07-hashing`), DP bitmask states (`16-dynamic-programming-ii`), and prime sieves (`19-math-geometry`).

---

## 02-08 & 02-09: Algorithmic Patterns & Defensive CLI Engineering (`SOLVE`)

### What They Teach Beyond Data Structures
1. **`02-08` (Range Totals):**
   * **Algorithmic Insight:** Naive range updates + range queries cost $O(nq)$, which times out at $2 \times 10^5$. This sets up **prefix sums / difference arrays** (for static ranges) and foreshadows **Fenwick Trees / Segment Trees (`11-range-queries-augmentation`)** for $O(\log n)$ dynamic range updates + range sums.
   * **Systems Insight:** Strict base-10 parsing via `std::from_chars`, `int64_t` overflow checking (`__builtin_add_overflow`), and **all-or-nothing buffered `stdout`** (zero bytes emitted if any token later in the stream is invalid).
2. **`02-09` (Window Constraints):**
   * **Algorithmic Insight:** **Variable-Size Sliding Window (Two-Pointer)** technique. Because all elements are non-negative ($x_i \ge 0$), window sum is monotonic—allowing `left` and `right` to sweep forward in $O(n)$ time and $O(1)$ auxiliary space instead of $O(n^2)$ brute force or $O(n \log n)$ binary search on prefix sums.

---

## Module 02 Architecture Summary & Decision Matrix

| **ID & Structure** | **Storage Location** | **Random Access** | **Insert / Erase (Ends)** | **Insert / Erase (Middle)** | **C++ Counterpart** |
|---|---|---|---|---|---|
| **`02-01` Fixed array** | Stack / Inline | $O(1)$ | N/A (Fixed `N`) | N/A (Fixed `N`) | `std::array<T, N>` |
| **`02-02` Dynamic vector** | Heap (`dsa_allocator`) | $O(1)$ | Amortized $O(1)$ (tail) | $O(N)$ | `std::vector<T>` |
| **`02-03` Small vector** | Stack ($\le N$) / Heap ($> N$) | $O(1)$ | Amortized $O(1)$ (tail) | $O(N)$ | `llvm::SmallVector` |
| **`02-04` Ring buffer** | Heap (circular) | $O(1)$ | $O(1)$ (both ends) | $O(N)$ | `boost::circular_buffer` |
| **`02-05` Span view** | Non-owning (`T* + size`) | $O(1)$ | N/A (Read/write view) | N/A | `std::span<T>` |
| **`02-06` Small string** | Stack ($\le 23\text{B}$) / Heap ($> 23\text{B}$) | $O(1)$ | Amortized $O(1)$ (tail) | $O(N)$ | `std::string` |
| **`02-07` Packed bits** | Heap (1 bit / elem) | $O(1)$ (via proxy) | Amortized $O(1)$ (tail) | $O(N)$ | `std::vector<bool>` |

### Key Takeaways Carrying Forward into Module 03 (`03-linked-lists`)
* **When Contiguous Fails:** Contiguous containers struggle when you need $O(1)$ insertion or deletion in the middle of a sequence without invalidating iterators to other elements—which is the exact problem **Module 03 (`singly_linked_list` & `doubly_linked_list` backed by your `01-04-pool_allocator`)** solves.
