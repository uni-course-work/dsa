# 16 — Dynamic programming II

**Theme:** DP

## Problem index

- [16-01 Bitmask DP](#problem-16-01) (SOLVE): Minimum-cost perfect assignment with deterministic reconstruction.
- [16-02 Tree DP](#problem-16-02) (SOLVE): Maximum-weight independent set on a tree.
- [16-03 Digit DP](#problem-16-03) (SOLVE): Count numbers with no equal adjacent decimal digits.
- [16-04 Interval DP](#problem-16-04) (SOLVE): Maximise coins from a specified balloon-burst order.
- [16-05 Convex hull trick](#problem-16-05) (BUILD): Monotone minimum-line structure with checked results.
- [16-06 DP optimisations](#problem-16-06) (SOLVE): Solve partition-D&C and Knuth-optimised interval recurrences.

## Problem statements

<a id="problem-16-01"></a>
## Problem 16-01: Bitmask DP

**Problem set:** 16 Dynamic programming II  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `16-dynamic-programming-ii/psets/16-01.cpp`; cases in `16-dynamic-programming-ii/tests/16-01.json`.  
**Dependency:** `vector`.

Given an `n × n` cost matrix, assign each of `n` workers to one distinct job to minimise total cost. Costs are signed integers; all assignments are feasible.

**Input:** `n` on the first line (`1 ≤ n ≤ 20`), then exactly `n` rows of `n` base-10 integers (`-10^9 ≤ cost ≤ 10^9`). Whitespace separates tokens; trailing whitespace is allowed, but any extra token is invalid.

**Output:** the minimum total cost on line 1; on line 2, `n` one-based job numbers, in worker order. Among minimum-cost assignments output the lexicographically smallest job-number sequence. The absolute total is at most `2·10^10`, so signed 64-bit arithmetic is sufficient.

Malformed input, an out-of-range value, or a violated size bound produces exactly `INVALID\n` on stdout and exit status 1. Empty input is invalid.

Example:
```text
Input                 Output
2                     2
1 2                   1 2
2 1
```

<a id="problem-16-02"></a>
## Problem 16-02: Tree DP

**Problem set:** 16 Dynamic programming II  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `16-dynamic-programming-ii/psets/16-02.cpp`; cases in `16-dynamic-programming-ii/tests/16-02.json`.  
**Dependencies:** `tree_traversals`, `vector`.

Find a maximum-weight independent set of the input tree: select vertices so no edge has both endpoints selected. Root the tree at vertex 1. For equal-value choices at any subtree, prefer excluding that subtree's root; this makes the selected set deterministic.

**Input:** `n` (`1 ≤ n ≤ 200000`), then `n` signed vertex weights (`-10^9 ≤ wᵢ ≤ 10^9`), then exactly `n-1` undirected edges `u v` (`1 ≤ u,v ≤ n`). The edges must form one connected tree. Whitespace separates tokens; trailing tokens are invalid.

**Output:** maximum total weight on line 1; on line 2, the selected-vertex count; on line 3, the selected one-based vertex numbers in increasing order (an empty set is an empty third line). Negative-weight vertices need not be selected. The sum fits signed 64-bit. Invalid input produces `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
3                     7
5 4 2                 2
1 2                   1 3
2 3
```

<a id="problem-16-03"></a>
## Problem 16-03: Digit DP

**Problem set:** 16 Dynamic programming II  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `16-dynamic-programming-ii/psets/16-03.cpp`; cases in `16-dynamic-programming-ii/tests/16-03.json`.  
**Dependencies:** `vector`, `string`.

Count integers in the inclusive decimal interval `[L,R]` whose ordinary decimal representation has no equal adjacent digits. Zero is represented by `"0"` and qualifies. Leading zeroes used by an implementation do not count as digits.

**Input:** one line containing unsigned decimal integers `L R`, with `0 ≤ L ≤ R ≤ 10^18`, and no extra tokens. **Output:** the count as an unsigned decimal integer followed by newline. The result is at most `10^18+1` and fits `uint64_t`. Invalid or empty input produces `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
8 12                  4
```
The qualifying values are 8, 9, 10, 12.

<a id="problem-16-04"></a>
## Problem 16-04: Interval DP

**Problem set:** 16 Dynamic programming II  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `16-dynamic-programming-ii/psets/16-04.cpp`; cases in `16-dynamic-programming-ii/tests/16-04.json`.  
**Dependency:** `vector`.

There are `n` balloons in their original order, with values `a₁…aₙ`. Burst all balloons. When balloon `i` is burst, its score is the product of its value and the values of its nearest still-present neighbors; a missing neighbor has value 1. Return the maximum total score and one burst order. Values are nonnegative, so at least one optimum exists.

**Input:** `n` (`1 ≤ n ≤ 300`), then `n` values (`0 ≤ aᵢ ≤ 1000`). No extra tokens. **Output:** maximum score, then a line of `n` distinct one-based original indices in execution order. On equal optima choose the smallest original index as the last balloon of the interval, recursively applying the same rule to the left and right intervals. The score is at most `3·10^11`, fitting signed 64-bit. Invalid input produces `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
2                     9
2 3                   1 2
```

<a id="problem-16-05"></a>
## Problem 16-05: Convex hull trick

**Problem set:** 16 Dynamic programming II  
**Kind:** BUILD · **Difficulty:** 5/5  
**Public header:** `16-dynamic-programming-ii/lib/dsa/16-05-convex_hull_trick.hpp`.  
**Dependency:** `deque`; tests: `16-dynamic-programming-ii/tests/16-05.cpp`.

Provide `dsa::ConvexHullTrick`, a minimum-line structure for a monotone workload. Lines have signed 64-bit slope and intercept. Inserted slopes must be non-increasing; queried `x` values must be non-decreasing. Equal slopes are allowed and the less-intercepted line is the only one that can affect a minimum. Query returns `min(m*x+b)` across inserted lines. Comparisons and intermediate products must be exact; if the selected result is outside signed 64-bit range, throw `std::overflow_error`.

**Public operations:** default constructor; `void add_line(std::int64_t slope, std::int64_t intercept)`; `std::int64_t query(std::int64_t x)`. Querying an empty structure throws `std::logic_error`. A slope-order or query-order violation throws `std::invalid_argument` and leaves the structure unchanged. The object owns its lines and has ordinary copy/move value semantics.

Example:
```cpp
dsa::ConvexHullTrick hull;
hull.add_line(-1, 5);
hull.add_line(-2, 8);
auto result = hull.query(3); // result == 2
```

<a id="problem-16-06"></a>
## Problem 16-06: DP optimisations

**Problem set:** 16 Dynamic programming II  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `16-dynamic-programming-ii/psets/16-06.cpp`; cases in `16-dynamic-programming-ii/tests/16-06.json`.  
**Dependency:** `vector`.

Implement both specified optimisation patterns. All input is whitespace-separated and must end after the declared data. On a tied transition, choose the smallest split index.

**Mode `D` (divide-and-conquer partition DP):** input is `D n k` followed by `n` positive weights. Limits: `1 ≤ n ≤ 2000`, `1 ≤ k ≤ n`, `1 ≤ wᵢ ≤ 10^6`. Partition the sequence into exactly `k` nonempty contiguous groups; minimise the sum of squared group sums. Output the minimum cost.

**Mode `K` (Knuth interval DP):** input is `K n` followed by `n` positive weights. Limits: `1 ≤ n ≤ 2000`, `1 ≤ wᵢ ≤ 10^6`. Repeatedly merge adjacent piles; merging two neighboring piles costs their combined weight. Output the minimum total merge cost.

Both answers fit signed 64-bit. Any unknown mode, malformed input, out-of-range value, or extra token produces `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
D 3 2                 18
1 2 3
```
The optimal groups are `[1,2]` and `[3]`, costing `3²+3²=18`; alternatively `[1]` and `[2,3]` costs `1²+5²=26`.
