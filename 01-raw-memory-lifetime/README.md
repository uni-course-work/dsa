# 01 — Raw memory and lifetime

**Theme:** Foundations

Paths below are relative to `01-raw-memory-lifetime/`.

## Problem index

- [01-01 Aligned raw buffer](#problem-01-01) (BUILD): Aligned raw storage.
- [01-02 Lifetime algorithms](#problem-01-02) (BUILD): Uninitialized construction, destruction, and rollback.
- [01-03 Bump arena](#problem-01-03) (BUILD): Monotonic aligned allocation.
- [01-04 Free-list pool](#problem-01-04) (BUILD): Fixed-block recycling.
- [01-05 Allocator traits adapter](#problem-01-05) (BUILD): Allocator requirements adapter.
- [01-06 Unique owner](#problem-01-06) (BUILD): Move-only ownership and deleters.
- [01-07 Shared owner](#problem-01-07) (BUILD): Shared ownership and weak observation.

The public namespace for this chapter is `dsa`. All capacities and byte counts use `std::size_t`; size arithmetic that cannot be represented throws `std::length_error`. Allocation failure throws `std::bad_alloc`. These components accept no stdin.

## Problem statements

<a id="problem-01-01"></a>
## Problem 01-01: Aligned raw buffer

**Kind:** BUILD · **Difficulty:** 3/5

### Contract

Implement `dsa::raw_buffer<T>` in `lib/dsa/01-01-raw_buffer.hpp`. It owns storage for `capacity` objects of `T` but does not construct or destroy any `T`. Constructor `explicit raw_buffer(std::size_t capacity)`, `T* data() noexcept`, const overload, and `std::size_t capacity() const noexcept` are required. Storage is aligned for `T`; capacity zero has `data()==nullptr`. It is move-only; moving transfers the allocation and leaves the source empty. Destruction frees storage without invoking element destructors. Reject byte-size overflow with `length_error`; allocation failure is `bad_alloc`.

**Files/dependencies:** Public header `01-raw-memory-lifetime/lib/dsa/01-01-raw_buffer.hpp`; no curriculum dependencies. Tests: `tests/01-01.cpp`.

**Example**
```cpp
dsa::raw_buffer<int> b(2);
std::construct_at(b.data(), 7);
std::cout << b.capacity() << ' ' << *b.data(); // 2 7
std::destroy_at(b.data());
```

<a id="problem-01-02"></a>
## Problem 01-02: Lifetime algorithms

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::construct_at`, `destroy_at`, `destroy`, `uninitialized_copy`, `uninitialized_move`, and `uninitialized_fill` in `lib/dsa/01-02-uninitialized_algorithms.hpp`. The range algorithms take input `[first,last)` and an output start, construct exactly one destination per input element, and return the end output iterator. Empty ranges do nothing. `destroy` destroys in forward order. If a construction throws, destroy all objects successfully constructed by that call, in reverse order, then rethrow; source objects are unchanged by `uninitialized_copy`. `uninitialized_move` gives only the guarantees of the element move constructor. This header depends on `raw_buffer` (01-01); public operations follow standard iterator bounds and do not allocate. Tests: `tests/01-02.cpp`.

**Example**
```cpp
int src[] = {2, 4};
dsa::raw_buffer<int> b(2);
dsa::uninitialized_copy(src, src + 2, b.data());
std::cout << b.data()[0] + b.data()[1]; // 6
dsa::destroy(b.data(), b.data() + 2);
```

<a id="problem-01-03"></a>
## Problem 01-03: Bump arena

**Kind:** BUILD · **Difficulty:** 3/5

### Contract

Implement `dsa::arena_allocator` in `lib/dsa/01-03-arena_allocator.hpp` with `explicit arena_allocator(std::size_t bytes)`, `void* allocate(std::size_t bytes, std::size_t alignment)`, `reset() noexcept`, `capacity()`, and `used()`. The arena owns one fixed `raw_buffer<std::byte>` (01-01), advances monotonically, and never frees individual allocations. Zero-byte allocation returns `nullptr` without changing `used()`. Alignment must be a nonzero power of two no greater than `alignof(std::max_align_t)`; otherwise throw `std::invalid_argument`. Exhaustion throws `std::bad_alloc`. `reset` sets usage to zero and invalidates every prior pointer; it does not run destructors. Align-up and capacity arithmetic must be overflow-safe. Arena is noncopyable and movable.

**Files/dependencies:** `lib/dsa/01-03-arena_allocator.hpp`; `raw_buffer`. Tests: `tests/01-03.cpp`.

**Example**
```cpp
dsa::arena_allocator a(32);
auto* p = static_cast<char*>(a.allocate(1, alignof(char)));
*p = 9;
std::cout << *p << ' ' << a.used(); // 9 1
```

<a id="problem-01-04"></a>
## Problem 01-04: Free-list pool

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::pool_allocator` in `lib/dsa/01-04-pool_allocator.hpp`. Constructor `(block_size, block_alignment, block_count)` reserves a fixed number of equal-sized raw slots. Each slot's stride is `block_size` rounded up to a multiple of `block_alignment`, so every slot is aligned. Block size and count must be positive; alignment must be a nonzero power of two no greater than `alignof(std::max_align_t)`. Invalid dimensions or size arithmetic overflow throw `invalid_argument` or `length_error`, respectively. `void* allocate()` returns a distinct aligned slot; `void deallocate(void*)` returns a live slot; `capacity()` and `available()` report slot counts. Exhaustion throws `bad_alloc`. A null, foreign, misaligned, or already-freed pointer passed to `deallocate` throws `invalid_argument` without changing the pool. Destruction releases raw storage but never destroys objects placed in slots. Pool is noncopyable and movable; no individual slot can be allocated with a different size/alignment.

**Files/dependencies:** `lib/dsa/01-04-pool_allocator.hpp`; `raw_buffer`. Tests: `tests/01-04.cpp`.

**Example**
```cpp
dsa::pool_allocator p(sizeof(int), alignof(int), 2);
auto* x = static_cast<int*>(p.allocate());
*x = 5;
std::cout << *x << ' ' << p.available(); // 5 1
p.deallocate(x);
```

<a id="problem-01-05"></a>
## Problem 01-05: Allocator traits adapter

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::dsa_allocator<T>` in `lib/dsa/01-05-dsa_allocator.hpp` as a C++20 allocator usable by `std::allocator_traits` and standard containers. Provide `value_type`, converting rebind construction, `allocate(n)`, `deallocate(p,n)`, `max_size()`, and equality. Provide default construction for aligned global allocation, plus explicit constructors from `arena_allocator&` and `pool_allocator&`. A resource-bound allocator is non-owning: the resource must outlive all allocations and allocator copies. Arena-backed allocation reserves `n*sizeof(T)` bytes aligned to `alignof(T)`; deallocation is a no-op, so the arena must not be reset while allocated objects are live. Pool-backed allocation supports only `n==1` and requires its block size/alignment to fit `T`; a mismatch throws `invalid_argument`, while deallocation returns that slot to the pool. Rebinding preserves the resource. `max_size()` is the largest representable count for global allocation, at most `arena.capacity()/sizeof(T)` for an arena, and 1 for a pool. Default instances compare equal; resource-backed instances compare equal only when they use the same resource and backend. `allocate(0)` returns null; `n > max_size()` throws `length_error`; allocation failure throws `bad_alloc`. Deallocation requires the matching pointer/count and is nonthrowing. Tests: `tests/01-05.cpp`.

**Files/dependencies:** `lib/dsa/01-05-dsa_allocator.hpp`; `arena_allocator`, `pool_allocator`.

**Example**
```cpp
dsa::dsa_allocator<int> a;
int* p = std::allocator_traits<decltype(a)>::allocate(a, 2);
p[0] = 4; p[1] = 6;
std::cout << p[0] + p[1]; // 10
std::allocator_traits<decltype(a)>::deallocate(a, p, 2);
```

**Example**
```cpp
std::vector<int, dsa::dsa_allocator<int>> v;
v.push_back(3); v.push_back(8);
std::cout << v.size() << ' ' << v[1]; // 2 8
```

<a id="problem-01-06"></a>
## Problem 01-06: Unique owner

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::unique_ptr<T,Deleter>` in `lib/dsa/01-06-unique_ptr.hpp`, including a default deleter and custom deleter support. Required constructors: default, `nullptr`, `explicit unique_ptr(T*)` when using the default deleter, and `unique_ptr(T*, Deleter)` for a supplied deleter. Required operations: move construction/assignment, `get`, `operator*`, `operator->`, explicit `bool`, `release`, `reset`, and `swap`. The deleter is stored by value and may be stateful. Copy operations are deleted. Empty dereference is a caller precondition violation. Replacing/resetting a non-null pointer invokes its deleter exactly once; destruction does likewise. The deleter must be nonthrowing when called. Ownership is never duplicated, and moving leaves the source null. Tests: `tests/01-06.cpp`.

**Files/dependencies:** `lib/dsa/01-06-unique_ptr.hpp`; none.

**Example**
```cpp
dsa::unique_ptr<int> p(new int(12));
auto q = std::move(p);
std::cout << static_cast<bool>(p) << ' ' << *q; // 0 12
```

<a id="problem-01-07"></a>
## Problem 01-07: Shared owner

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::shared_ptr<T>` and `dsa::weak_ptr<T>` in `lib/dsa/01-07-shared_ptr.hpp` and `01-07-weak_ptr.hpp`. Required shared operations: default/null and raw-pointer construction, copy/move, `get`, dereference/member access, `use_count`, `reset`, and `swap`; provide `make_shared<T>(args...)`. Weak operations: construction/assignment from shared or weak, `expired`, `use_count`, and `lock` returning an empty shared owner after expiration. The last shared owner destroys the object exactly once; weak owners keep only the control block alive. Empty dereference is a precondition violation. Count overflow must throw `std::overflow_error` before changing ownership. Allocation/construction failure leaves no leaked object or control block. Reference counts need not be atomic; concurrent access that mutates the same ownership group is not supported. Tests: `tests/01-07.cpp`.

**Files/dependencies:** `lib/dsa/01-07-shared_ptr.hpp`, `01-07-weak_ptr.hpp`; `unique_ptr`. Tests: `tests/01-07.cpp`.

**Example**
```cpp
auto p = dsa::make_shared<int>(6);
dsa::weak_ptr<int> w = p;
auto q = w.lock();
std::cout << p.use_count() << ' ' << *q; // 2 6
```
