# 15 — Dynamic programming I

**Theme:** DP

## Problem index

- [15-01 One-dimensional DP](#problem-15-01) (SOLVE)
- [15-02 Packing DP](#problem-15-02) (SOLVE)
- [15-03 Longest common subsequence](#problem-15-03) (SOLVE)
- [15-04 Longest increasing subsequence](#problem-15-04) (SOLVE)
- [15-05 Edit distance](#problem-15-05) (SOLVE)
- [15-06 Matrix chain](#problem-15-06) (SOLVE)
- [15-07 DP reconstruction](#problem-15-07) (SOLVE)
- [15-08 diff utility](#problem-15-08) (TOOL)

For SOLVE problems, whitespace separates numeric tokens; string tokens are nonempty and contain no whitespace. A declared record count determines the number of records, and EOF is required after the last record. Unless overridden, malformed, incomplete, out-of-range, or extra input must produce a stderr diagnostic, nonzero status, and no stdout. Signed values and computed objective values use signed 64-bit arithmetic; overflow is an error, never wraparound.

## Problem statements

<a id="problem-15-01"></a>
## Problem 15-01: One-dimensional DP

**Kind:** SOLVE · **Difficulty:** 3/5  
Solve recurrence, staircase, and maximum-subarray cases as explicitly tagged records.

Curriculum dependency: `vector`.

**Input grammar:** `q` (`0..10,000`), then q records:
- `FIB n`, `0<=n<=92`: compute `F(0)=0`, `F(1)=1`, `F(n)=F(n-1)+F(n-2)`.
- `STAIR n k`, `0<=n<=10^6`, `1<=k<=100`: number of ordered step sequences summing to n using any step length `1..k`, modulo 1,000,000,007. `ways[0]=1`.
- `MAXSUB n`, `1<=n<=1,000,000`, followed by n signed integers (magnitude <=10^12): maximum nonempty contiguous-subarray sum.

**Output:** one line per record. FIB and MAXSUB print the exact decimal result; STAIR prints the residue in `[0,1000000006]`. For equal maximum-subarray sums, choose the shortest interval, then the smallest start index (indices are zero-based); print `sum start end`, where end is exclusive.

**Example**
```
Input:
3
FIB 10
STAIR 4 2
MAXSUB 5
-2 3 -1 3 -5
Output:
55
5
5 1 4
```
Starter: `15-dynamic-programming-i/psets/15-01.cpp`; golden cases: `tests/15-01.json`.

<a id="problem-15-02"></a>
## Problem 15-02: Packing DP

**Kind:** SOLVE · **Difficulty:** 4/5  
Solve 0/1 knapsack and unbounded minimum-coin change, returning deterministic choices.

Curriculum dependency: `vector`.

**Input grammar:** `q` (`0..10,000`), then q records:
- `KNAP n capacity`, `0<=n<=200`, `0<=capacity<=200,000`, followed by n pairs `weight value`. Each weight is 1..200,000 and each value is 0..10^12. Items heavier than capacity may be ignored.
- `COIN n amount`, `1<=n<=1,000`, `0<=amount<=200,000`, followed by n positive denominations (<=200,000), duplicates allowed.

**Output:** `KNAP` prints `value k i1 ... ik` with chosen zero-based item IDs sorted ascending. Maximise value subject to total weight <=capacity; among ties choose lower total weight, then lexicographically smallest sorted ID list. Every item can be used at most once. `COIN` prints `count c1 ... ccount` with denominations sorted ascending, using an unlimited supply and minimising number of coins; among ties choose lexicographically smallest ascending denomination list. If impossible, print `IMPOSSIBLE`. The zero-capacity and zero-amount cases return value/count zero and an empty choice.

**Example**
```
Input:
2
KNAP 3 4
2 3
3 4
2 3
COIN 3 6
1 3 4
Output:
6 2 0 2
2 3 3
```
Starter: `15-dynamic-programming-i/psets/15-02.cpp`; golden cases: `tests/15-02.json`.

<a id="problem-15-03"></a>
## Problem 15-03: Longest common subsequence

**Kind:** SOLVE · **Difficulty:** 4/5  
Return a longest common subsequence with a fixed tie rule.

Curriculum dependencies: `vector`, `string`.

**Input grammar:** `q` (`0..10,000`), then q pairs of lowercase ASCII tokens `a b`. Each length <=2,000 and `|a|*|b|<=4,000,000`.

**Output:** per pair, print `length subsequence`; use `-` for an empty subsequence. Among all maximum-length common subsequences choose the lexicographically smallest byte string. Output length is zero for no common bytes.

**Example**
```
Input:
2
abcbdab bdcaba
abc xyz
Output:
4 bcab
0 -
```
Starter: `15-dynamic-programming-i/psets/15-03.cpp`; golden cases: `tests/15-03.json`.

<a id="problem-15-04"></a>
## Problem 15-04: Longest increasing subsequence

**Kind:** SOLVE · **Difficulty:** 4/5  
Find a strictly increasing subsequence in O(n log n) time and reconstruct one canonical solution.

Curriculum dependencies: `lower_bound`, `vector`.

**Input grammar:** `n` (`0<=n<=1,000,000`), then n signed 64-bit integers.

**Output:** first line `k`; second line contains k zero-based indices; third line contains their values. The chosen subsequence has maximum possible length and strictly increasing values. Among maximum-length choices, choose the lexicographically smallest index sequence. For n=0, print `0` and two empty lines.

**Example**
```
Input:
6
3 1 2 2 4 3
Output:
3
1 2 4
1 2 4
```
Starter: `15-dynamic-programming-i/psets/15-04.cpp`; golden cases: `tests/15-04.json`.

<a id="problem-15-05"></a>
## Problem 15-05: Edit distance

**Kind:** SOLVE · **Difficulty:** 4/5  
Compute weighted edit distance and output a forward executable edit script.

Curriculum dependencies: `vector`, `string`.

**Input grammar:** `q` (`0..10,000`), then q records: `insert_cost delete_cost substitute_cost source target`, where costs are integers 0..10^9, and source/target are lowercase ASCII tokens of length <=2,000 with product of lengths <=4,000,000. Use `-` to represent an empty string.

**Output:** each record emits `cost operation_count`, followed by operation lines in source-to-target order. Operations are `M c` (copy/match source byte), `S old new` (substitute), `D old` (delete), and `I new` (insert). The script must transform source into target and its costs sum to the reported cost. Among optimal scripts, at each DP state prefer `M`, then `S`, then `D`, then `I`; matching is available only for equal bytes. Empty source/target is valid.

**Example**
```
Input:
1
1 1 2 abc adc
Output:
2 3
M a
S b d
M c
```
Starter: `15-dynamic-programming-i/psets/15-05.cpp`; golden cases: `tests/15-05.json`.

<a id="problem-15-06"></a>
## Problem 15-06: Matrix chain

**Kind:** SOLVE · **Difficulty:** 4/5  
Minimise scalar multiplications and return a parenthesisation certificate.

Curriculum dependency: `vector`.

**Input grammar:** `q` (`0..10,000`), then q records: `n d0 d1 ... dn`, where `1<=n<=500`, each dimension is `1..10^6`; matrices are `Ai` of shape `d(i-1) × di`.

**Output:** one line per record: `minimum_cost expression`. Expression uses `A1` through `An` and parentheses, for example `((A1A2)A3)`. If several split plans have minimum cost, choose the plan with the smallest split index at the first differing subproblem (recursive left-before-right). Exact cost must fit `uint64_t`; larger cost is an input/overflow error.

**Example**
```
Input:
1
3 10 30 5 60
Output:
4500 ((A1A2)A3)
```
Starter: `15-dynamic-programming-i/psets/15-06.cpp`; golden cases: `tests/15-06.json`.

<a id="problem-15-07"></a>
## Problem 15-07: DP reconstruction

**Kind:** SOLVE · **Difficulty:** 4/5  
Compute a maximum-weight monotone grid path and reconstruct it using space-aware DP storage.

Curriculum dependency: `vector`.

**Input grammar:** `q` (`0..1,000`), then q records: `rows cols` (`1..2,000` each; product <=4,000,000) followed by rows×cols signed weights (magnitude <=10^9), row-major.

**Rules and output:** A path starts at `(0,0)`, ends at `(rows-1,cols-1)`, and moves only right or down. Maximise the sum of all visited cells. On equal score at a cell, choose the predecessor from above rather than from the left; this rule recursively fixes the certificate. For each record print `score k`, then k coordinates as `row,col` in path order. Use O(min(rows,cols)) score storage plus O(rows×cols) bits for reconstruction decisions; transpose the DP direction internally if useful, but preserve the stated tie rule. Sum must fit signed 64-bit.

**Example**
```
Input:
1
2 3
1 2 3
4 5 6
Output:
16 4
0,0
1,0
1,1
1,2
```
Starter: `15-dynamic-programming-i/psets/15-07.cpp`; golden cases: `tests/15-07.json`.

<a id="problem-15-08"></a>
## Problem 15-08: diff utility

**Kind:** TOOL · **Difficulty:** 5/5  
Produce a shortest insert/delete edit script that transforms one sequence of lines into another.

Curriculum dependencies: `string`, `vector`.

**Invocation:** no options. Input is two nonnegative line counts `n m` (`n,m<=100,000`, `n+m<=200,000`), followed by exactly n source lines and m target lines. Line contents are arbitrary bytes other than newline, including empty lines; a final newline on the final line is optional. No extra bytes/lines are permitted. Each line is <=1 MiB and total input <=20 MiB.

**Output:** first line `EDIT d`, where d is the minimum number of insertions plus deletions. Then emit one operation per consumed/emitted line: `= text` preserves an equal line, `- text` deletes a source line, `+ text` inserts a target line. Empty text is represented by the operation marker followed by one space and end-of-line (`= `, `- `, `+ `). On a tie between shortest scripts, prefer preserving an equal line, then deletion, then insertion at each reconstruction state. The operation stream must reproduce the target exactly. Excessive input, truncated input, malformed counts, trailing data, or any CLI option is an error: stderr diagnostic, nonzero exit, stdout empty.

**Example**
```
Input:
3 3
red
blue
green
red
gold
green
Output:
EDIT 2
= red
- blue
+ gold
= green
```
Tool directory: `15-dynamic-programming-i/tools/15-08-diff-utility/`; golden cases: `tests/15-08.json`.
