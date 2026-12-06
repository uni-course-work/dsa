# 18 — Flow and matching

**Theme:** Graphs

## Problem index

- [18-01 Edmonds-Karp](#problem-18-01) (BUILD): Maximum flow with residual reachability.
- [18-02 Dinic](#problem-18-02) (BUILD): Maximum flow with level graphs.
- [18-03 Hopcroft-Karp](#problem-18-03) (BUILD): Maximum bipartite matching.
- [18-04 Minimum cut certificate](#problem-18-04) (SOLVE): Maximum-flow/minimum-cut certificate.
- [18-05 Assignment problem](#problem-18-05) (SOLVE): Minimum-cost perfect assignment.

## Problem statements

<a id="problem-18-01"></a>
## Problem 18-01: Edmonds-Karp

**Problem set:** 18 Flow and matching  
**Kind:** BUILD · **Difficulty:** 5/5  
**Public header:** `18-flow-matching/lib/dsa/18-01-edmonds_karp.hpp`.  
**Dependencies:** `queue`, `adjacency_list`; tests: `18-flow-matching/tests/18-01.cpp`.

Provide `dsa::EdmondsKarp` for directed integral-capacity networks with vertices numbered `[0,n)`, where `n ≥ 1` (constructing a zero-vertex network throws `std::invalid_argument`). Parallel edges and self-loops are permitted; each input edge is independent. Capacities are nonnegative signed 64-bit integers.

**Public operations:** `explicit EdmondsKarp(std::size_t vertex_count)`; `void add_edge(std::size_t from, std::size_t to, std::int64_t capacity)`; `std::int64_t max_flow(std::size_t source, std::size_t sink)`; `std::vector<bool> min_cut_reachable(std::size_t source) const`. Invalid vertices, negative capacity, or equal source/sink throw `std::invalid_argument` without modifying the network. The flow sum must fit signed 64-bit; otherwise `max_flow` throws `std::overflow_error`. Each `max_flow` recomputes from original capacities, so repeated calls return the same result. `min_cut_reachable` returns vertices reachable from `source` in the residual graph left by the most recent successful `max_flow`, and `source` must equal that call's source; before a successful call or for a different source it throws `std::logic_error`.

Example:
```cpp
dsa::EdmondsKarp flow(3);
flow.add_edge(0, 1, 4);
flow.add_edge(1, 2, 3);
auto value = flow.max_flow(0, 2);               // value == 3
auto side = flow.min_cut_reachable(0);          // side[0] && !side[2]
```

<a id="problem-18-02"></a>
## Problem 18-02: Dinic

**Problem set:** 18 Flow and matching  
**Kind:** BUILD · **Difficulty:** 5/5  
**Public header:** `18-flow-matching/lib/dsa/18-02-dinic.hpp`.  
**Dependencies:** `queue`, `adjacency_list`; tests: `18-flow-matching/tests/18-02.cpp`.

Provide `dsa::Dinic` with the same directed graph, capacity, parallel-edge, self-loop, overflow, and exception rules as [18-01](#problem-18-01), including `vertex_count ≥ 1`. Use level graphs and blocking flows. Its `max_flow` also starts from the original capacities on each call.

**Public operations:** `explicit Dinic(std::size_t vertex_count)`; `void add_edge(std::size_t from, std::size_t to, std::int64_t capacity)`; `std::int64_t max_flow(std::size_t source, std::size_t sink)`; `std::vector<bool> min_cut_reachable(std::size_t source) const`, with the same preconditions and meanings as Edmonds-Karp.

Example:
```cpp
dsa::Dinic flow(2);
flow.add_edge(0, 1, 7);
auto value = flow.max_flow(0, 1); // value == 7
```

<a id="problem-18-03"></a>
## Problem 18-03: Hopcroft-Karp

**Problem set:** 18 Flow and matching  
**Kind:** BUILD · **Difficulty:** 5/5  
**Public header:** `18-flow-matching/lib/dsa/18-03-hopcroft_karp.hpp`.  
**Dependencies:** `queue`, `adjacency_list`; tests: `18-flow-matching/tests/18-03.cpp`.

Provide `dsa::HopcroftKarp` for a bipartite graph whose left and right vertex IDs are independently zero-based. Duplicate edges are ignored. The deterministic maximum matching is obtained by processing left vertices and each adjacency list in increasing right-vertex order.

**Public operations:** `HopcroftKarp(std::size_t left_count, std::size_t right_count)`; `void add_edge(std::size_t left, std::size_t right)`; `std::size_t max_matching()`; `const std::vector<std::pair<std::size_t,std::size_t>>& matching() const`. Invalid endpoints throw `std::out_of_range` and leave the graph unchanged. `max_matching` recomputes from the graph; `matching()` is empty before the first successful call and thereafter contains matched pairs sorted by left ID. Empty partitions yield zero.

Example:
```cpp
dsa::HopcroftKarp matching(2, 2);
matching.add_edge(0, 1);
matching.add_edge(1, 0);
auto size = matching.max_matching(); // size == 2
// matching.matching() == {{0, 1}, {1, 0}}
```

<a id="problem-18-04"></a>
## Problem 18-04: Minimum cut certificate

**Problem set:** 18 Flow and matching  
**Kind:** SOLVE · **Difficulty:** 4/5  
**Files:** `18-flow-matching/psets/18-04.cpp`; cases in `18-flow-matching/tests/18-04.json`.  
**Dependency:** `dinic`.

For a directed capacitated graph, output a maximum-flow value and a minimum-cut certificate. Vertices are one-based in the input/output; edges are numbered by input order. Parallel edges and self-loops are allowed.

**Input:** `n m s t` (`2 ≤ n ≤ 200000`, `0 ≤ m ≤ 500000`, `1 ≤ s,t ≤ n`, `s ≠ t`), then `m` lines `u v c` (`1 ≤ u,v ≤ n`, `0 ≤ c ≤ 10^12`). No extra tokens. The sum of capacities leaving any vertex is at most `10^18`.

**Output:** maximum-flow value; then the count and increasing vertex IDs in the source side of the residual cut; then the count and increasing input edge IDs crossing from that side to its complement. The source side is exactly the set reachable from `s` in the final residual network, so the certificate is canonical even when multiple minimum cuts exist. The crossing-edge capacity sum equals the flow value. Malformed input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
2 1 1 2               5
1 2 5                 1 1
                      1 1
```

<a id="problem-18-05"></a>
## Problem 18-05: Assignment problem

**Problem set:** 18 Flow and matching  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `18-flow-matching/psets/18-05.cpp`; cases in `18-flow-matching/tests/18-05.json`.  
**Dependency:** `vector`.

Given a square cost matrix, assign every worker exactly one distinct job to minimise total cost. All pairs are allowed. Costs may be negative. Among equal-cost assignments, output the lexicographically smallest sequence of job IDs in worker order.

**Input:** `n` (`1 ≤ n ≤ 200`), then `n` rows of `n` signed integers (`|cost| ≤ 10^9`). No extra tokens. **Output:** minimum cost on line 1, and `n` one-based job IDs on line 2. Totals fit signed 64-bit. Invalid input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
2                     2
1 2                   1 2
2 1
```
