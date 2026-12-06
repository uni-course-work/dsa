# 14 — Shortest paths and spanning trees

**Theme:** Graphs

## Problem index

- [14-01 Dijkstra](#problem-14-01) (BUILD)
- [14-02 Bellman-Ford](#problem-14-02) (BUILD)
- [14-03 Grid route algorithms](#problem-14-03) (BUILD)
- [14-04 Floyd-Warshall](#problem-14-04) (BUILD)
- [14-05 Kruskal MST](#problem-14-05) (BUILD)
- [14-06 Prim MST](#problem-14-06) (BUILD)
- [14-07 Road router](#problem-14-07) (TOOL)

Unless specified otherwise, vertices are `0..n-1`; weights and distances are signed 64-bit integers. Edge-list algorithms treat input edges as directed unless stated otherwise. Distance addition must be checked; arithmetic overflow is reported with `std::overflow_error`, never wrapped. Unreachable distance is represented explicitly (`std::optional`), not by an ordinary numeric value.

## Problem statements

<a id="problem-14-01"></a>
## Problem 14-01: Dijkstra

**Kind:** BUILD · **Difficulty:** 5/5  
Compute single-source distances and parent paths on a nonnegative weighted directed graph, using indexed decrease-key.

**Public file:** `14-shortest-paths-spanning-trees/lib/dsa/14-01-dijkstra.hpp`; namespace `dsa`; dependencies `indexed_heap`, `adjacency_list`.

**API contract:** `WeightedEdge {size_t from,to; int64_t weight;}` and `dijkstra(n, span<const WeightedEdge>, source) -> ShortestPathResult`, containing `distance: vector<optional<int64_t>>` and `parent: vector<optional<size_t>>`. Require `1<=n<=2,000,000`, edges <=20,000,000, and edge weights in `[0,10^12]`. Invalid vertices/source or negative weight are rejected. For equal-length paths, choose the lexicographically smallest simple source-to-vertex path; source parent remains empty. This tie rule keeps parent paths acyclic even with zero-weight edges. `path_to(v)` returns source-to-v IDs, or empty if unreachable. Complexity O((V+E)log V) excluding deterministic tie-path comparisons.

**Example:**
```cpp
std::array<dsa::WeightedEdge,2> e{{{0,1,4},{1,2,3}}};
auto r = dsa::dijkstra(3, e, 0);
auto d = r.distance[2]; // 7
```

<a id="problem-14-02"></a>
## Problem 14-02: Bellman-Ford

**Kind:** BUILD · **Difficulty:** 4/5  
Compute source-reachable shortest paths and return a certificate for a reachable negative cycle.

**Public file:** `14-shortest-paths-spanning-trees/lib/dsa/14-02-bellman_ford.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `bellman_ford(n, span<const WeightedEdge>, source) -> BellmanFordResult`, containing optional distances, optional parents, and `negative_cycle: vector<size_t>`. If no source-reachable negative cycle exists, cycle is empty and distances are final. Otherwise return a closed directed cycle (first ID repeated at end), reachable from source, whose edge-weight sum is negative; distances for vertices reachable from any such cycle are unset. Choose the lexicographically smallest cycle after rotation to its smallest ID when multiple certificates exist. Weights are in `[-10^12,10^12]`; `n<=100,000`, edges <=500,000. Unreachable negative cycles do not count. Invalid IDs and overflow are errors. O(VE).

**Example:**
```cpp
std::array<dsa::WeightedEdge,2> e{{{0,1,2},{1,2,-1}}};
auto r = dsa::bellman_ford(3, e, 0);
auto d = r.distance[2]; // 1; negative_cycle is empty
```

<a id="problem-14-03"></a>
## Problem 14-03: Grid route algorithms

**Kind:** BUILD · **Difficulty:** 5/5  
Implement 0-1 BFS and A* for rectangular four-neighbour grids.

**Public files:** `14-shortest-paths-spanning-trees/lib/dsa/14-03-zero_one_bfs.hpp`, `14-03-astar.hpp`; namespace `dsa`; dependencies `deque`, `priority_queue`.

**API contract:** `zero_one_bfs(grid, start, goal)` accepts a rectangular matrix of cell-entry costs 0 or 1. `astar(grid,start,goal)` accepts costs in `[1,10^6]` and uses Manhattan distance multiplied by the minimum cell cost as its admissible heuristic. Both return `{distance: optional<int64_t>, path: vector<Cell>}`. Start-cell cost is excluded; every step pays the destination cell's cost. A blocked cell is represented by `nullopt` and cannot be entered. Start/goal must be in bounds and unblocked; unreachable returns no distance and empty path. A start equal to goal returns distance 0 and the one-cell path. Equal-cost paths choose lexicographically smallest sequence of `(row,column)` cells. Dimensions 1..2,000 by 1..2,000. O(RC log(RC)) or better.

**Example:**
```cpp
std::vector<std::vector<std::optional<int>>> g{{1, 1}, {1, 1}};
auto r = dsa::astar(g, {0,0}, {1,1});
auto d = r.distance; // 2
```

<a id="problem-14-04"></a>
## Problem 14-04: Floyd-Warshall

**Kind:** BUILD · **Difficulty:** 4/5  
Compute all-pairs shortest paths, preserving reachability and negative-cycle information.

**Public file:** `14-shortest-paths-spanning-trees/lib/dsa/14-04-floyd_warshall.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `floyd_warshall(n, span<const WeightedEdge>) -> AllPairsResult` containing `distance[u][v]` as optional signed 64-bit value and `negative_cycle_vertices`, ascending IDs of vertices `k` with `dist[k][k] < 0`. Diagonal starts at zero; parallel edges keep minimum weight; self-loops are handled likewise. Weights are in `[-10^12,10^12]`, `n<=500`; invalid endpoints and overflow are errors. If negative cycles exist, distances for pairs `(i,j)` for which some negative-cycle vertex k is reachable from i and can reach j are unset; other pair distances remain valid. O(n^3) time, O(n^2) memory.

**Example:**
```cpp
std::array<dsa::WeightedEdge,2> e{{{0,1,5},{1,2,2}}};
auto r = dsa::floyd_warshall(3, e);
auto d = r.distance[0][2]; // 7
```

<a id="problem-14-05"></a>
## Problem 14-05: Kruskal MST

**Kind:** BUILD · **Difficulty:** 4/5  
Build a minimum spanning forest of an undirected weighted multigraph.

**Public file:** `14-shortest-paths-spanning-trees/lib/dsa/14-05-kruskal.hpp`; namespace `dsa`; dependencies `disjoint_set`, `intro_sort`.

**API contract:** `kruskal(n, span<const UndirectedEdge>) -> SpanningForest`, containing chosen normalized edges and total weight. Sort edges by `(weight,min(u,v),max(u,v),input_index)`; skip self-loops and edges joining already-connected vertices. Parallel edges are legal. Output chosen edges in that same deterministic order; isolated vertices contribute no edge. `components` reports final component count. `n<=2,000,000`, edges <=20,000,000, weights in `[-10^12,10^12]`; sum must fit `int64_t`. Invalid endpoints and overflow are errors. Complexity O(E log E).

**Example:**
```cpp
std::array<dsa::UndirectedEdge,3> e{{{0,1,4},{1,2,2},{0,2,3}}};
auto f = dsa::kruskal(3, e); // total_weight == 5; chosen edges (1,2,2),(0,2,3)
```

<a id="problem-14-06"></a>
## Problem 14-06: Prim MST

**Kind:** BUILD · **Difficulty:** 4/5  
Build a minimum spanning forest by growing a frontier from every connected component.

**Public file:** `14-shortest-paths-spanning-trees/lib/dsa/14-06-prim.hpp`; namespace `dsa`; dependencies `indexed_heap`, `adjacency_list`.

**API contract:** `prim(n, span<const UndirectedEdge>) -> SpanningForest` with the same result and weight contract as 14-05. Start each still-unvisited component at its smallest vertex. Among frontier choices order by `(weight,min(u,v),max(u,v),parent,child)`; skip self-loops. Parallel edges are legal; disconnected graphs return a forest. Bounds and overflow conventions match 14-05. Complexity O((V+E)log V).

**Example:**
```cpp
std::array<dsa::UndirectedEdge,2> e{{{0,1,2},{2,3,1}}};
auto f = dsa::prim(4, e); // f.components == 2; f.total_weight == 3
```

<a id="problem-14-07"></a>
## Problem 14-07: Road router

**Kind:** TOOL · **Difficulty:** 5/5  
Route between vertices in an undirected road network and print a verifiable path certificate.

Curriculum dependencies: `dijkstra`, `astar`, `string`.

**Invocation:** no options. Input is `n m q` (`1<=n<=200,000`, `m<=1,000,000`, `q<=100,000`), followed by m lines `u v weight`, then q lines `source target`. Vertex IDs are zero-based; weights are integers in `[1,10^12]`; parallel roads are allowed and self-loops ignored. EOF after q queries is required. Distances must fit signed 64-bit.

**Output:** one line per query. Unreachable: `UNREACHABLE`. Otherwise: `DIST d PATH k v0 ... v(k-1)`, a shortest path including source and target. Equal-distance paths choose the lexicographically smallest complete vertex sequence. Malformed input, invalid IDs, unknown options, or overflow produce stderr diagnostic, nonzero exit, and no stdout.

**Example**
```
Input:
4 4 2
0 1 4
1 3 2
0 2 1
2 3 5
0 3
3 3
Output:
DIST 6 PATH 3 0 1 3
DIST 0 PATH 1 3
```
Tool directory: `14-shortest-paths-spanning-trees/tools/14-07-road-router/`; golden cases: `tests/14-07.json`.
