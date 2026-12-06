# 02 — Arrays and dynamic arrays

**Theme:** Linear structures

Paths below are relative to `02-arrays-dynamic-arrays/`.

## Problem index

- [02-01 Fixed array](#problem-02-01) (BUILD): Fixed-size aggregate and tuple interface.
- [02-02 Dynamic vector](#problem-02-02) (BUILD): Allocator-aware contiguous sequence.
- [02-03 Small vector](#problem-02-03) (BUILD): Inline-capacity sequence.
- [02-04 Ring buffer](#problem-02-04) (BUILD): Bounded circular sequence.
- [02-05 Span view](#problem-02-05) (BUILD): Non-owning contiguous range.
- [02-06 Small string](#problem-02-06) (BUILD): UTF-8 byte string with inline storage.
- [02-07 Packed bits (stretch)](#problem-02-07) (BUILD): Packed Boolean sequence.
- [02-08 Range totals](#problem-02-08) (SOLVE): Range additions and sum queries.
- [02-09 Window constraints](#problem-02-09) (SOLVE): Longest bounded-sum window.

BUILD components are in namespace `dsa`; indices are zero-based. Container sizes/capacities are `std::size_t`. Sizes exceeding representable allocation or `max_size()` throw `std::length_error`; allocation failure throws `std::bad_alloc`. These components accept no stdin.

## Problem statements

<a id="problem-02-01"></a>
## Problem 02-01: Fixed array

**Kind:** BUILD · **Difficulty:** 3/5

### Contract

Implement `dsa::array<T,N>` in `lib/dsa/02-01-array.hpp` as an aggregate-like fixed contiguous sequence. Provide `value_type`, `size`, `empty`, `data`, `begin/end`, `operator[]`, checked `at` (throws `out_of_range`), `front/back`, and `get<I>` plus `std::tuple_size`/`tuple_element` interoperability. `size()` always returns `N`; `empty()` is true exactly when `N==0`. `N==0` is valid; begin equals end and element access is invalid (`at` throws; unchecked access is a precondition). Element copy/move semantics follow `T`; no dynamic allocation is performed.

**Files/dependencies:** `lib/dsa/02-01-array.hpp`; none. Tests: `tests/02-01.cpp`.

**Example**
```cpp
dsa::array<int, 3> a{{4, 7, 9}};
std::cout << std::get<1>(a) << ' ' << (a.end() - a.begin()); // 7 3
```

<a id="problem-02-02"></a>
## Problem 02-02: Dynamic vector

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::vector<T,Allocator=dsa_allocator<T>>` in `lib/dsa/02-02-vector.hpp`. Required interface: default/allocator/size and iterator-range construction, copy/move, `size`, `capacity`, `empty`, `data`, contiguous `begin/end`, `operator[]`, checked `at`, `front/back`, `reserve`, `clear`, `push_back`, `emplace_back`, `pop_back`, single-position `insert` and `erase`. `reserve(n)` never shrinks; `pop_back` on empty is a precondition violation. Insertion gives the strong exception guarantee when `T` is copyable or nothrow-movable; otherwise it gives the basic guarantee. Reallocation preserves element order and follows the same guarantee. Growth is geometric but its exact factor is unspecified. Reallocation invalidates all iterators/references/pointers; non-reallocating append preserves existing element references, while insert/erase invalidate at and after the position. Capacity is bounded by allocator `max_size`; checked indexing throws `out_of_range`.

**Files/dependencies:** `lib/dsa/02-02-vector.hpp`; `raw_buffer`, `uninitialized_algorithms`, `dsa_allocator`. Tests: `tests/02-02.cpp`.

**Example**
```cpp
dsa::vector<int> v;
v.push_back(4); v.push_back(6);
std::cout << v.size() << ' ' << v[1]; // 2 6
```

<a id="problem-02-03"></a>
## Problem 02-03: Small vector

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::small_vector<T,InlineCapacity>` in `lib/dsa/02-03-small_vector.hpp`. Provide the same public operations and semantics as 02-02 Dynamic vector, plus `capacity`; store up to `InlineCapacity` elements in the object itself, spilling to dynamic storage only when needed. `InlineCapacity==0` is valid. Copy is deep; move preserves values and leaves the source empty. Growth, checked-index, empty-pop, invalidation, and exception rules match 02-02; moving/spilling invalidates pointers into the source or inline storage. Dependencies: `vector`. Tests: `tests/02-03.cpp`.

**Example**
```cpp
dsa::small_vector<int, 2> v;
v.push_back(3); v.push_back(5); v.push_back(8);
std::cout << v.size() << ' ' << v[2]; // 3 8
```

<a id="problem-02-04"></a>
## Problem 02-04: Ring buffer

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::ring_buffer<T,Allocator>` in `lib/dsa/02-04-ring_buffer.hpp`. Constructor takes a fixed capacity. Provide `capacity`, `size`, `empty`, `full`, `front`, `back`, checked `at(i)`, `try_push_back(value)`, `try_push_front(value)`, `pop_front`, and `pop_back`. A successful push returns `true`; when full it returns `false` and leaves contents unchanged. Pop on empty returns `false`; otherwise it removes one element and returns `true`. `at` uses logical order from the front and throws `out_of_range`; front/back on empty are precondition violations. Capacity zero is valid and always full, with all pushes rejected. No overwrite-on-full behavior. Dependencies: `raw_buffer`, `dsa_allocator`. Tests: `tests/02-04.cpp`.

**Example**
```cpp
dsa::ring_buffer<int> q(2);
q.try_push_back(1); q.try_push_back(2); q.pop_front(); q.try_push_back(3);
std::cout << q.front() << ' ' << q.back(); // 2 3
```

<a id="problem-02-05"></a>
## Problem 02-05: Span view

**Kind:** BUILD · **Difficulty:** 3/5

### Contract

Implement `dsa::span<T,Extent=dsa::dynamic_extent>` in `lib/dsa/02-05-span.hpp`. It is non-owning and stores a pointer and a size for dynamic extent; fixed extent is encoded by the template argument. Provide pointer/count and pointer-pair construction, compatible `array`/`vector` construction, `data`, `size`, `size_bytes`, `empty`, iterators, `operator[]`, checked `at`, `front/back`, and `subspan(offset,count)`. At runtime, fixed-extent construction with a count other than `Extent` throws `invalid_argument`; statically known compatible ranges construct normally. `subspan` out of range throws `out_of_range`. Empty spans are valid; no lifetime extension or ownership is implied. Dependencies: `array`, `vector`. Tests: `tests/02-05.cpp`.

**Example**
```cpp
int a[] = {2, 4, 6};
dsa::span<int> s(a, 3);
std::cout << s.subspan(1).front() << ' ' << s.size_bytes(); // 4 12
```

<a id="problem-02-06"></a>
## Problem 02-06: Small string

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::string` in `lib/dsa/02-06-string.hpp` as an owning, null-terminated string of bytes with small-string optimization. Store at least 15 payload bytes inline before dynamic allocation is required; the exact inline capacity may be larger. UTF-8 is stored verbatim and is not validated; `size`, indexing, and iteration count bytes, not Unicode code points. Provide default, C-string, pointer/length construction; copy/move; `size`, `capacity`, `empty`, `data`, `c_str`, iterators, `operator[]`, checked `at`, `clear`, `reserve`, `push_back(char)`, and `append(string_view)`/`+=`. `data()[size()]` is always `'\0'`; embedded NUL bytes are allowed in pointer/length construction and counted by size. `at` throws `out_of_range`; growth overflow throws `length_error`. Dependencies: `vector`, `dsa_allocator`. Tests: `tests/02-06.cpp`.

**Example**
```cpp
dsa::string s("cat");
s += "s";
std::cout << s.size() << ' ' << s.c_str(); // 4 cats
```

<a id="problem-02-07"></a>
## Problem 02-07: Packed bits (stretch)

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::vector_bool` in `lib/dsa/02-07-vector_bool.hpp` with packed storage and a writable proxy returned by non-const `operator[]`. Provide `size`, `capacity`, `empty`, `push_back(bool)`, `pop_back`, `clear`, `reserve`, `operator[]`, checked `at`, and const/non-const iteration. Proxy assignment updates exactly one bit; proxy converts to `bool` and supports assignment from another proxy. Bits are indexed from zero; growth initializes new bits to false. `at` throws `out_of_range`; `pop_back` on empty is a precondition violation. Reallocation invalidates all iterators and proxies. Dependencies: `vector`. Tests: `tests/02-07.cpp`.

**Example**
```cpp
dsa::vector_bool bits;
bits.push_back(false); bits.push_back(true); bits[0] = bits[1];
std::cout << bits[0] << ' ' << bits.size(); // 1 2
```

<a id="problem-02-08"></a>
## Problem 02-08: Range totals

**Kind:** SOLVE · **Difficulty:** 3/5

### Input and output

Input is ASCII whitespace-delimited:
```
n q
a0 a1 ... a(n-1)
q lines: SUM l r | ADD l r delta
```
`0 <= n,q <= 200000`; `-10^9 <= ai,delta <= 10^9`. Indices are zero-based and ranges are inclusive. `SUM` prints the current sum on its own line. `ADD` adds `delta` to every element in the range and prints nothing. For `n==0`, only `q==0` is valid. Valid range requires `0<=l<=r<n`. Every array element and every queried sum must fit signed 64-bit; all intermediate range-update/prefix arithmetic must be checked, and any overflow invalidates the entire input.

Output is exactly one decimal signed sum plus newline per `SUM`, in request order; no extra spaces or headers. Duplicate requests are processed independently. Malformed tokens, unknown operations, out-of-range indices, truncated input, extra non-whitespace tokens, or overflow are errors: return nonzero, write a diagnostic to stderr, and produce no stdout. Numeric fields must be base-10 integers.

**Example**
```text
input:
4 3
1 2 3 4
SUM 0 3
ADD 1 2 -1
SUM 1 3
output:
10
8
```

**Files:** `psets/02-08.cpp`; golden cases `tests/02-08.json`; dependency: `vector`.

<a id="problem-02-09"></a>
## Problem 02-09: Window constraints

**Kind:** SOLVE · **Difficulty:** 4/5

### Input and output

Input:
```
n limit
x0 x1 ... x(n-1)
```
`0<=n<=200000`, `0<=limit<=10^18`, and `0<=xi<=10^9`; input values are nonnegative, so a two-pointer window is valid. Find the longest contiguous inclusive interval whose sum is at most `limit`. If several have maximum length, choose the one with smallest left index. Empty input array or no qualifying nonempty interval yields `0 -1 -1`. Otherwise print `length left right` using zero-based indices. Accumulation uses signed 64-bit (the maximum total is at most `2*10^14`).

Output is one line, three decimal integers and newline. Malformed, truncated, out-of-range, negative, or extra-token input is an error: nonzero exit, diagnostic on stderr, no stdout. A singleton whose value exceeds the limit is not feasible; ties are resolved by earliest left endpoint.

**Example**
```text
input:
5 5
2 1 3 2 1
output:
2 0 1
```

**Files:** `psets/02-09.cpp`; golden cases `tests/02-09.json`; dependency: `vector`.
