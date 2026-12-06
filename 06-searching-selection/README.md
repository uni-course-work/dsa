# 06 — Searching and selection

**Theme:** Algorithms

## Problem index

| ID | Kind | Public files / dependencies | Contract |
|---|---|---|---|
| 06-01 | BUILD | `lib/dsa/06-01-lower_bound.hpp`, `lib/dsa/06-01-upper_bound.hpp`, `lib/dsa/06-01-equal_range.hpp`; `vector`, `forward_list` | Generic sorted-range bounds |
| 06-02 | SOLVE | `psets/06-02.cpp`; `lower_bound` | Minimum largest contiguous-group sum |
| 06-03 | SOLVE | `psets/06-03.cpp`; `lower_bound` | Exponential search over a finite sorted array |
| 06-04 | BUILD | `lib/dsa/06-04-select.hpp`; `vector` | Deterministic zero-based selection |
| 06-05 | SOLVE | `psets/06-05.cpp`; `vector` | Rotation pivot and first target position |
| 06-06 | TOOL | `tools/06-06-bsearch-utility/`; `lower_bound`, `string` | Sorted integer-file lookup |

Console-task input is one whitespace-tokenized request; specified records may occupy separate lines. Malformed input, trailing tokens, invalid options, or violated preconditions terminate with status 2, write a diagnostic only to stderr, and produce no stdout. Unless a row says otherwise, output is one line per result. Inputs are limited to 200,000 elements and signed values to the bounds stated for that task.

## Specifications

### 06-01 — Bound family (BUILD)

Implement `dsa::lower_bound(first,last,value,comp)`, `upper_bound`, and `equal_range` as templates over at least forward iterators. `comp(a,b)` is a strict weak ordering; the range must be partitioned/sorted under it. Lower bound is the first element for which `comp(element,value)` is false; upper bound is the first for which `comp(value,element)` is true; equal range returns both iterators. Empty ranges are valid. Random-access iterators require O(log n) comparisons and increments; forward iterators require O(log n) comparisons and O(n) increments. No allocation or mutation.

Example:
```cpp
std::vector<int> v{1, 2, 2, 4};
auto [a, b] = dsa::equal_range(v.begin(), v.end(), 2);
std::cout << (a - v.begin()) << ' ' << (b - v.begin());
```
Expected output: `1 3`.

### 06-02 — Binary search on answer (SOLVE)

Input: line 1 `n k`; line 2 has `n` positive integers `a[i]`. `1 <= n <= 200000`, `1 <= k <= n`, `1 <= a[i] <= 10^9`. Partition the sequence into at most `k` nonempty contiguous groups; output the minimum possible largest group sum as a decimal integer. The sum is at most `2*10^14` and is computed in signed 64-bit arithmetic. There is exactly one request.

Example input:
```text
5 3
2 4 7 3 5
```
Output: `8`

### 06-03 — Exponential search (SOLVE)

Input: line 1 `n`; line 2 has `n` nondecreasing signed 64-bit integers; line 3 has key `x`. `0 <= n <= 200000`; values and key are in `[-10^12,10^12]`. Simulate an unbounded indexed accessor over this finite array. Output the zero-based index of the first element equal to `x`, or `-1` if absent. Exponential range growth must not access beyond `n`; duplicates return the first index. For `n=0`, output `-1`.

Example input:
```text
6
-4 0 3 3 3 12
3
```
Output: `2`

### 06-04 — Median of medians (BUILD)

Provide `dsa::select(first,last,k,comp)` for random-access iterators, where `k` is a zero-based offset into `[first,last)`. It rearranges elements in place and returns `first+k`; its value equals the element at that position after a full sort. Every preceding element compares no greater than the selected value and every following element compares no less (equivalent values may occur on either side). Use deterministic median-of-medians pivoting and worst-case O(n) comparisons. Empty ranges and `k >= last-first` throw `std::out_of_range`; element/comparator exceptions propagate. The iterator/value type must be movable and swappable.

Example:
```cpp
std::vector<int> v{9, 1, 7, 3, 5};
int x = *dsa::select(v.begin(), v.end(), 2);
std::cout << x;
```
Expected output: `5`.

### 06-05 — Rotated catalogue (SOLVE)

Input: line 1 `n x`; line 2 has `n` signed 64-bit values. `0 <= n <= 200000`, values and `x` are in `[-10^12,10^12]`. The array is a nondecreasing sequence rotated at any index; duplicates are allowed. Output `pivot index`: pivot is the index immediately after the unique strict descent, or `0` if there is no strict descent (including all-equal input); index is the first physical index equal to `x`, or `-1`. A malformed/non-rotation sequence is invalid input. For `n=0`, output `0 -1`.

Example input:
```text
6 1
4 5 1 1 2 3
```
Output: `2 2`

### 06-06 — bsearch utility (TOOL)

Invocation: `bsearch [--input FILE] KEY`; without `--input`, read stdin. No other options are accepted. Input is one signed 64-bit integer per line, in nondecreasing order; an empty file is an empty array. At most 200,000 lines are accepted. Output the zero-based index of the first line equal to `KEY`, or `-1`. Duplicate keys select the first. Unsorted data, blank/non-integer lines, out-of-range values, unreadable files, or extra arguments are errors (status 2, stderr, no stdout).

Example:
```text
$ printf '1\n2\n2\n7\n' | bsearch 2
1
```
