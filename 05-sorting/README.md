# 05 — Sorting

**Theme:** Algorithms

Paths below are relative to `05-sorting/`.

## Problem index

- [05-01 Insertion sort](#problem-05-01) (BUILD): Stable iterator-based insertion sort.
- [05-02 Stable merge sort](#problem-05-02) (BUILD): Stable merge sort with bounded auxiliary storage.
- [05-03 Three-way quicksort](#problem-05-03) (BUILD): Comparator-aware duplicate-safe quicksort.
- [05-04 Introsort](#problem-05-04) (BUILD): Quicksort with worst-case fallback.
- [05-05 Integer sorts](#problem-05-05) (BUILD): Stable counting and radix sorts.
- [05-06 nth element](#problem-05-06) (BUILD): Selection with partition guarantees.
- [05-07 Inversion audit](#problem-05-07) (SOLVE): Exact inversion count.
- [05-08 External merge sort](#problem-05-08) (TOOL): Stable line sort under a memory budget.

BUILD algorithms are in namespace `dsa`, mutate the supplied range, and take a strict-weak-order comparator where applicable (default `std::less<>`). Iterator and value requirements are stated per problem. SOLVE malformed input is rejected with a nonzero exit, stderr diagnostic, and no stdout.

## Problem statements

<a id="problem-05-01"></a>
## Problem 05-01: Insertion sort

**Kind:** BUILD · **Difficulty:** 2/5

### Contract

Implement `dsa::insertion_sort(first,last,compare={})` in `lib/dsa/05-01-insertion_sort.hpp` for forward iterators whose values are move-constructible and move-assignable. It sorts in place, is stable (equivalent elements retain input order), uses O(1) auxiliary storage, and performs O(n²) comparisons/moves worst case. Empty/singleton ranges are unchanged. Comparator exceptions propagate; the range remains a permutation but may be partially reordered. Dependency: `vector`. Tests: `tests/05-01.cpp`.

**Example**
```cpp
std::vector<int> v{3, 1, 2};
dsa::insertion_sort(v.begin(), v.end());
std::cout << v[0] << v[1] << v[2]; // 123
```

<a id="problem-05-02"></a>
## Problem 05-02: Stable merge sort

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::merge_sort(first,last,compare={})` in `lib/dsa/05-02-merge_sort.hpp` for random-access iterators and movable values. Sort in place, stably, in O(n log n) comparisons. Auxiliary storage is at most n value slots (O(n)); it must not allocate an unbounded second range. Empty/singleton ranges are unchanged. Equivalent elements from the left run precede those from the right. Comparator or element exceptions propagate; only the basic exception guarantee is required (all live objects remain destructible, but sorted order and permutation are not promised after an exception). Dependencies: `vector`, `dsa_allocator`. Tests: `tests/05-02.cpp`.

**Example**
```cpp
std::vector<int> v{4, 1, 3, 1};
dsa::merge_sort(v.begin(), v.end());
std::cout << v[0] << ' ' << v[3]; // 1 4
```

<a id="problem-05-03"></a>
## Problem 05-03: Three-way quicksort

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::quick_sort(first,last,compare={},pivot_policy=median_of_three)` in `lib/dsa/05-03-quick_sort.hpp` for random-access iterators and movable values. Include `pivot_policy::{first,middle,last,median_of_three}`. Partition into values less than, equivalent to, and greater than the pivot according to `compare`; duplicates must not cause unbounded recursion. Sort in place, not necessarily stably. Average complexity O(n log n), worst case O(n²); recursion/explicit stack must remain O(log n) through smaller-side recursion. Empty/singleton ranges are unchanged. Comparator exceptions propagate with the range left a permutation. Dependencies: `vector`. Tests: `tests/05-03.cpp`.

**Example**
```cpp
std::vector<int> v{4, 2, 2, 1};
dsa::quick_sort(v.begin(), v.end());
std::cout << v.front() << ' ' << v.back(); // 1 4
```

<a id="problem-05-04"></a>
## Problem 05-04: Introsort

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::intro_sort(first,last,compare={})` in `lib/dsa/05-04-intro_sort.hpp` for random-access iterators and movable values. Use quicksort partitioning, switch to heapsort after a depth budget of `2*floor(log2(n))`, and use insertion sort for partitions of at most 16 elements. Sort in place, not stably; guarantee O(n log n) worst-case comparisons and O(log n) stack. Empty/singleton ranges are unchanged. Comparator exceptions propagate with the range left a permutation. Dependency: `quick_sort` (reuse its partition helper where appropriate). Tests: `tests/05-04.cpp`.

**Example**
```cpp
std::vector<int> v{5, 1, 4, 2, 3};
dsa::intro_sort(v.begin(), v.end());
std::cout << v.front() << ' ' << v.back(); // 1 5
```

<a id="problem-05-05"></a>
## Problem 05-05: Integer sorts

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement stable `dsa::counting_sort(first,last,min_value,max_value)` in `lib/dsa/05-05-counting_sort.hpp` for integral values, and stable `dsa::radix_sort(first,last)` in `lib/dsa/05-05-radix_sort.hpp` for signed 32-bit integers. Counting-sort bounds are inclusive; require `min_value<=max_value`, range width at most 1,000,000, and every element inside the bounds; violations throw `invalid_argument` without changing the range. Empty ranges are valid when the bounds are valid. Counting sort uses O(n+range) auxiliary storage and is stable. Radix sort handles the entire `int32_t` domain, uses stable base-256 LSD passes, and O(n) auxiliary storage. Both are O(n+range) or O(4n) respectively; allocation errors propagate. Dependency: `vector`. Tests: `tests/05-05.cpp`.

**Example**
```cpp
std::vector<int> v{-2, 3, 0, -2};
dsa::counting_sort(v.begin(), v.end(), -2, 3);
std::cout << v[0] << ' ' << v[3]; // -2 3
```

<a id="problem-05-06"></a>
## Problem 05-06: nth element

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::nth_element(first,nth,last,compare={})` in `lib/dsa/05-06-nth_element.hpp` for random-access iterators and movable values. `nth` must be in `[first,last]`; `nth==last` is a no-op, while an out-of-range iterator violates a precondition. Otherwise rearrange the range so the element at `nth` is the same order statistic as a full sort; for each element before it, `!compare(*nth,*it)`, and for each element after it, `!compare(*it,*nth)`. The range remains a permutation; neither side is required to be sorted. Target average O(n), auxiliary O(1) excluding recursion; comparator exceptions propagate with the basic guarantee. Dependency: `quick_sort`. Tests: `tests/05-06.cpp`.

**Example**
```cpp
std::vector<int> v{7, 1, 5, 3, 9};
dsa::nth_element(v.begin(), v.begin() + 2, v.end());
std::cout << v[2]; // 5
```

<a id="problem-05-07"></a>
## Problem 05-07: Inversion audit

**Kind:** SOLVE · **Difficulty:** 4/5

### Input and output

Input is `n` followed by `n` signed 64-bit integers; `0<=n<=200000`. Count pairs `(i,j)` for which `0<=i<j<n` and `ai>aj`. Equal values are not inversions. The exact maximum `n(n-1)/2` fits unsigned 64-bit for the stated limit.

Print one unsigned decimal count and newline (including `0\n` for an empty or already sorted sequence). Malformed, truncated, out-of-range, or extra-token input is an error.

**Example**
```text
input:
5
2 3 8 6 1
output: 5
```

**Files:** `psets/05-07.cpp`; golden cases `tests/05-07.json`; dependency: `merge_sort`.

<a id="problem-05-08"></a>
## Problem 05-08: External merge sort

**Kind:** TOOL · **Difficulty:** 5/5

### Command contract

Implement `external_sort` in `tools/05-08-external-merge-sort/`. Invocation is `external_sort [--memory BYTES] [FILE]`; default memory budget is 8 MiB. `BYTES` is decimal in `[1024,1073741824]`. At most one input file is accepted; `-` or omission reads stdin. Output always goes to stdout. Input is a stream of LF-delimited byte strings; LF terminates a record and is not part of its key. A final unterminated record is included. Empty input has no records; consecutive LFs represent empty records. Sort records in ascending unsigned-byte lexicographic order, stably preserving the order of identical records, and write every output record followed by LF (thus an unterminated input record gains an LF). CR is ordinary record data.

Each record is limited to 16 MiB and must fit within the selected budget including per-record bookkeeping; a larger/unfittable record is rejected. The implementation must keep run-generation/merge working memory within the budget, using temporary storage for runs; temporary data is removed on success and failure. Invalid options, unreadable input, I/O errors, or disk/temp failures exit nonzero and diagnose stderr. Never print diagnostics to stdout. Argument and input validation errors must produce no stdout; output-I/O failure may leave already-written output.

**Example**
```text
command: external_sort --memory 1024
stdin:   pear\napple\npear
stdout:  apple\npear\npear\n
```

**Files:** `tools/05-08-external-merge-sort/main.cpp`; golden cases `tests/05-08.json`; dependency: `merge_sort`.
