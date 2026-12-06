# 11 — Range queries and augmentation

**Theme:** Trees

## Problem index

- [11-01 Fenwick family](#problem-11-01) (BUILD)
- [11-02 Segment trees](#problem-11-02) (BUILD)
- [11-03 Static range structures](#problem-11-03) (BUILD)
- [11-04 Interval tree](#problem-11-04) (BUILD)
- [11-05 Offline range queries](#problem-11-05) (SOLVE)
- [11-06 Fenwick inversions](#problem-11-06) (SOLVE)
- [11-07 rangeq engine](#problem-11-07) (TOOL)

All ranges in this chapter are half-open `[first,last)`. Unless a problem says otherwise, values and sums use signed 64-bit integers; input exceeding a stated bound or an arithmetic result outside `int64_t` is rejected (BUILD APIs throw `std::invalid_argument` for invalid ranges/arguments and `std::overflow_error` for overflow).

## Problem statements

<a id="problem-11-01"></a>
## Problem 11-01: Fenwick family

**Kind:** BUILD · **Difficulty:** 4/5  
Implement one-dimensional, two-dimensional, and range-add Fenwick trees.

**Public files:** `11-range-queries-augmentation/lib/dsa/11-01-fenwick_tree.hpp`; namespace `dsa`. Preserve the path. C++20, dependency `vector`.

**API contract:** expose `FenwickTree(size_t n)`, `size()`, `add(size_t i,int64_t delta)`, `prefix_sum(size_t end)`, and `range_sum(size_t first,size_t last)`. Indices are zero-based; `prefix_sum(end)` sums `[0,end)`. Expose `Fenwick2D(size_t rows,size_t cols)`, `add(r,c,delta)`, `prefix_sum(r_end,c_end)`, and `rectangle_sum(r0,r1,c0,c1)` with both dimensions half-open. Expose `RangeFenwick(size_t n)`, `add_range(first,last,delta)`, `prefix_sum(end)`, and `range_sum(first,last)`. Empty dimensions/ranges are legal; `add` must address an element, not an end sentinel. Support negative values and deltas. Construction with zero dimensions is valid.

**Bounds:** each dimension and operation count is at most 1,000,000; for `Fenwick2D`, `rows*cols <= 1,000,000`; each initial/delta value has magnitude at most `10^12`; callers must ensure all stored sums fit `int64_t`. Complexity: O(log n), O(log rows log cols), and O(log n) respectively.

**Example:**
```cpp
dsa::FenwickTree f(4);
f.add(1, 7); f.add(3, -2);
auto s = f.range_sum(1, 4); // s == 5
```

<a id="problem-11-02"></a>
## Problem 11-02: Segment trees

**Kind:** BUILD · **Difficulty:** 5/5  
Implement an iterative range-sum tree and a range-add/range-sum lazy tree.

**Public files:** `11-range-queries-augmentation/lib/dsa/11-02-segment_tree.hpp` and `11-range-queries-augmentation/lib/dsa/11-02-lazy_segment_tree.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `SegmentTree(std::span<const int64_t>)`, `size()`, `assign(size_t i,int64_t value)`, and `query(size_t first,size_t last)`. `LazySegmentTree(std::span<const int64_t>)`, `size()`, `add(size_t first,size_t last,int64_t delta)`, and `query(size_t first,size_t last)`. Queries return the sum on `[first,last)`, including zero on an empty range. Empty trees are valid. Out-of-bounds endpoints or `first > last` throw `std::invalid_argument`; point assignment requires `i < size()`. Updates are applied atomically with respect to overflow: throw `std::overflow_error` rather than leave a partially changed tree. Query/update complexity O(log n).

**Bounds:** `n <= 1,000,000`, input values and deltas have magnitude at most `10^12`; every represented point and queried sum must fit signed 64-bit.

**Example:**
```cpp
std::array<int64_t,3> a{2, -1, 4};
dsa::LazySegmentTree t(a);
t.add(0, 2, 3);
auto s = t.query(0, 3); // s == 11 (5 + 2 + 4)
```

<a id="problem-11-03"></a>
## Problem 11-03: Static range structures

**Kind:** BUILD · **Difficulty:** 4/5  
Implement immutable idempotent minimum queries and mutable block-decomposition sums.

**Public files:** `11-range-queries-augmentation/lib/dsa/11-03-sparse_table.hpp` and `11-range-queries-augmentation/lib/dsa/11-03-sqrt_decomposition.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `SparseTable(std::span<const int64_t>)`, `size()`, and `query_min(first,last)`; return the minimum over nonempty `[first,last)`. `SqrtDecomposition(std::span<const int64_t>)`, `size()`, `assign(i,value)`, and `range_sum(first,last)`; sum is zero for an empty range. Empty construction is legal; a sparse-table empty query is invalid. All indices must be in bounds. Sparse table uses O(n log n) memory/O(1) query time; decomposition uses O(n) memory/O(sqrt n) update/query time.

**Bounds:** `n <= 1,000,000`, values have magnitude at most `10^12`; sum queries must fit `int64_t`.

**Example:**
```cpp
std::array<int64_t,4> a{8, 3, 5, 6};
dsa::SparseTable st(a);
auto m = st.query_min(1, 4); // m == 3
```

<a id="problem-11-04"></a>
## Problem 11-04: Interval tree

**Kind:** BUILD · **Difficulty:** 5/5  
Implement an AVL-augmented interval tree with overlap search and invariant validation.

**Public file:** `11-range-queries-augmentation/lib/dsa/11-04-interval_tree.hpp`; namespace `dsa`; dependency `avl_tree`.

**API contract:** `Interval` contains `std::int64_t start,end`; `IntervalTree` provides `insert(int64_t start,int64_t end) -> bool`, `erase(start,end) -> bool`, `overlaps(start,end) const -> vector<Interval>`, `find_any_overlap(start,end) const -> optional<Interval>`, and `validate() const -> bool`. Intervals are nonempty half-open `[start,end)` with `start < end`; exact duplicate insertion is a no-op returning false. A pair overlaps iff `a.start < b.end && b.start < a.end` (touching endpoints do not overlap). `overlaps` returns all hits in ascending `(start,end)` order; `find_any_overlap` returns the first hit in that same order, or empty when there is no hit. Invalid intervals throw `std::invalid_argument`. Coordinates are any `int64_t`; complexity O(log n + k) to report k overlaps.

**Example:**
```cpp
dsa::IntervalTree t;
t.insert(2, 7);
auto hits = t.overlaps(7, 9); // hits.empty(): intervals touching at 7 do not overlap
```

<a id="problem-11-05"></a>
## Problem 11-05: Offline range queries

**Kind:** SOLVE · **Difficulty:** 5/5  
Process a skyline and a batch of offline range-sum queries.

Curriculum dependencies: `fenwick_tree`, `segment_tree`.

**Input grammar (one dataset):**
```
n
h1 h2 ... hn
q
l1 r1
...
lq rq
```
`n` is 0..200,000; heights are 0..10^9. Then `q` is 0..200,000; each query uses zero-based inclusive endpoints `0 <= l <= r < n`. If `n==0`, require `q==0`. EOF after the final query is required. Any missing/extra token or out-of-range value is malformed.

**Output:** first line is the number of skyline visible buildings; a building is visible iff its height is strictly greater than every height to its left (the first building is visible, including height zero). Then one line per query: the sum of heights from `l` through `r`, inclusive. All sums fit signed 64-bit. Malformed input: print a diagnostic to stderr, no answer on stdout, exit nonzero.

**Example**
```
Input: 5
3 1 4 4 7
2
0 2
2 4
Output:
3
8
15
```
Starter: `11-range-queries-augmentation/psets/11-05.cpp`; golden cases: `tests/11-05.json`.

<a id="problem-11-06"></a>
## Problem 11-06: Fenwick inversions

**Kind:** SOLVE · **Difficulty:** 4/5  
Count strict inversions after coordinate compression.

Curriculum dependency: `fenwick_tree`.

**Input grammar:** `n` on the first line (`0 <= n <= 1,000,000`), followed by exactly `n` signed 64-bit integers separated by whitespace. EOF must follow the sequence. A malformed or incomplete stream is an error (stderr, nonzero exit, no stdout).

**Output:** one decimal integer: number of index pairs `(i,j)` with `i < j` and `a[i] > a[j]`. Equal values are not inversions. Maximum answer is `n(n-1)/2`, which fits `uint64_t`.

**Example**
```
Input: 5
2 3 2 1 3
Output: 4
```
Starter: `11-range-queries-augmentation/psets/11-06.cpp`; golden cases: `tests/11-06.json`.

<a id="problem-11-07"></a>
## Problem 11-07: rangeq engine

**Kind:** TOOL · **Difficulty:** 5/5  
Provide a deterministic range-sum query CLI with point assignment and range addition.

Curriculum dependencies: `segment_tree`, `string`.

**Invocation:** no options are supported; any argument is invalid. Standard input:
```
n q
a0 ... a(n-1)
q command lines
```
`n <= 200,000`, `q <= 200,000`; values and deltas are signed 64-bit, and all results must fit signed 64-bit. Commands are `SUM l r` (sum `[l,r)`), `SET i x`, and `ADD l r delta`; indices are zero-based. `n=0` permits only an empty initial-value line and no commands referring to elements. Empty ranges are valid; SET requires `i<n`. Exactly q commands and no trailing tokens are required.

**Output:** each `SUM` emits one decimal sum line; updates emit nothing. Malformed input, invalid bounds, overflow, or unknown command emits a diagnostic to stderr, no partial stdout, and exits nonzero. No input is valid only when the grammar's `n q` header exists.

**Example**
```
Input:
3 3
4 1 5
SUM 0 3
ADD 1 3 2
SUM 1 3
Output:
10
10
```
Tool: `11-range-queries-augmentation/tools/11-07-rangeq-engine/`; golden cases: `tests/11-07.json`.
