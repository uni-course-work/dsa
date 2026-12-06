# 13 — Graph foundations

**Theme:** Graphs

## Problem index

- [13-01 Union-find](#problem-13-01) (BUILD)
- [13-02 Graph representations](#problem-13-02) (BUILD)
- [13-03 Iterative traversal](#problem-13-03) (BUILD)
- [13-04 Directed graph order](#problem-13-04) (BUILD)
- [13-05 Connectivity analysis](#problem-13-05) (BUILD)
- [13-06 Graph scenarios](#problem-13-06) (SOLVE)
- [13-07 depgraph resolver](#problem-13-07) (TOOL)

Unless stated otherwise, graph vertices are numbered `0..n-1`; duplicate edges are ignored; neighbors and reported vertex lists are in ascending order. Graph algorithms validate vertex IDs and throw `std::out_of_range` on invalid IDs.

## Problem statements

<a id="problem-13-01"></a>
## Problem 13-01: Union-find

**Kind:** BUILD · **Difficulty:** 4/5  
Implement disjoint sets with union-by-size, path compression, and observable operation counters.

**Public file:** `13-graph-foundations/lib/dsa/13-01-disjoint_set.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `DisjointSet(size_t n)`, `size()`, `find(size_t) -> size_t`, `unite(a,b) -> bool`, `same(a,b) -> bool`, `component_size(v)`, `components()`, and `counters() -> Counters`, where `Counters` has `uint64_t find_calls,parent_traversals,parent_writes,successful_unions`. Every public `find` call (including finds called by `same`, `unite`, and `component_size`) increments `find_calls`; a parent traversal/write is counted each time the corresponding parent pointer is read while climbing / changed by compression; `successful_unions` counts only actual merges. Invalid elements throw `std::out_of_range`. For `n=0`, only `size()` and `components()` are valid. Counters saturate at max rather than wrap. Amortized inverse-Ackermann operations.

**Example:**
```cpp
dsa::DisjointSet s(4);
s.unite(0, 1);
bool joined = s.same(0, 1); // joined == true; components() == 3
```

<a id="problem-13-02"></a>
## Problem 13-02: Graph representations

**Kind:** BUILD · **Difficulty:** 4/5  
Implement mutable adjacency-list/matrix graphs and immutable CSR storage.

**Public files:** `13-graph-foundations/lib/dsa/13-02-adjacency_list.hpp`, `13-02-adjacency_matrix.hpp`, `13-02-csr_graph.hpp`; namespace `dsa`; dependency `vector`.

**API contract:** `dsa::AdjacencyList` and `dsa::AdjacencyMatrix` expose constructors `(size_t vertex_count, bool directed=false)`, `vertex_count()`, `directed()`, `add_edge(u,v)`, `remove_edge(u,v) -> bool`, `has_edge(u,v) const`, `neighbors(u) const -> vector<size_t>`, and `edge_count() const`. `dsa::CsrGraph` is constructed from `(vertex_count, span<const pair<size_t,size_t>>, directed=false)` and exposes only the read-only queries (`vertex_count`, `directed`, `has_edge`, `neighbors`, `edge_count`). Undirected edges appear in both neighbor sets, except a self-loop appears once. Edge count counts logical edges (an undirected edge once). Neighbor results are sorted. Adding an existing edge changes nothing. Removing an absent edge returns false. Dense matrix dimensions are limited to 20,000 vertices; list/CSR to 2,000,000 vertices and 20,000,000 edges.

**Example:**
```cpp
dsa::AdjacencyList g(3);
g.add_edge(0, 2);
auto ns = g.neighbors(0); // {2}
```

<a id="problem-13-03"></a>
## Problem 13-03: Iterative traversal

**Kind:** BUILD · **Difficulty:** 4/5  
Implement BFS and DFS from a chosen source without recursion.

**Public files:** `13-graph-foundations/lib/dsa/13-03-bfs.hpp`, `13-03-dfs.hpp`; namespace `dsa`; dependencies `queue`, `stack`, `adjacency_list`.

**API contract:** `bfs(graph,source) -> Traversal` and `dfs(graph,source) -> Traversal`; `Traversal` contains `vector<size_t> order`, `vector<optional<size_t>> parent`, and `vector<optional<size_t>> distance` (BFS edge distance; DFS discovery depth). Unreachable vertices are omitted from `order`, have no parent and no distance. A source's parent is empty and distance is zero. Both traverse ascending neighbors; DFS is preorder with a neighbor pushed/visited so that output order is ascending. The graph is not modified. Empty graphs reject any source. Complexity O(V+E).

**Example:**
```cpp
dsa::AdjacencyList g(3);
g.add_edge(0, 2); g.add_edge(0, 1);
auto r = dsa::bfs(g, 0); // r.order == {0, 1, 2}
```

<a id="problem-13-04"></a>
## Problem 13-04: Directed graph order

**Kind:** BUILD · **Difficulty:** 5/5  
Implement deterministic topological ordering and strongly connected components.

**Public files:** `13-graph-foundations/lib/dsa/13-04-topological_sort.hpp`, `13-04-strongly_connected_components.hpp`; namespace `dsa`; dependencies `adjacency_list`, `stack`.

**API contract:** `topological_sort(directed_graph) -> optional<vector<size_t>>`; among available zero-indegree vertices always choose the smallest ID. Return empty optional iff a cycle exists (including a self-loop); empty graph returns an empty ordering. `strongly_connected_components(directed_graph) -> vector<vector<size_t>>`; each component is sorted ascending and the outer vector is sorted by each component's smallest vertex. Undirected graphs are invalid arguments. Complexity O(V+E).

**Example:**
```cpp
dsa::AdjacencyList g(3, true);
g.add_edge(0, 2); g.add_edge(1, 2);
auto order = dsa::topological_sort(g); // {0, 1, 2}
```

<a id="problem-13-05"></a>
## Problem 13-05: Connectivity analysis

**Kind:** BUILD · **Difficulty:** 5/5  
Find bridges, articulation vertices, and bipartiteness, including disconnected components.

**Public files:** `13-graph-foundations/lib/dsa/13-05-bridges.hpp`, `13-05-articulation_points.hpp`, `13-05-bipartite_check.hpp`; namespace `dsa`; dependency `adjacency_list`.

**API contract:** `bridges(undirected_graph) -> vector<pair<size_t,size_t>>` returns canonical `(min,max)` edge pairs sorted lexicographically. `articulation_points(...) -> vector<size_t>` returns ascending IDs. `bipartite_check(...) -> BipartiteResult`, with `is_bipartite` and a color vector (`0/1` for every vertex); if not bipartite, color remains a deterministic partial BFS coloring. An empty graph is bipartite. Self-loops make a graph non-bipartite but are not bridges. Parallel edges are not represented (graph representation deduplicates them). Directed graphs are invalid. O(V+E).

**Example:**
```cpp
dsa::AdjacencyList g(3);
g.add_edge(0, 1); g.add_edge(1, 2);
auto cut = dsa::bridges(g); // {{0,1}, {1,2}}
```

<a id="problem-13-06"></a>
## Problem 13-06: Graph scenarios

**Kind:** SOLVE · **Difficulty:** 4/5  
Answer island-count, course-order, and word-ladder queries.

Curriculum dependencies: `bfs`, `dfs`, `topological_sort`.

**Input grammar:** First token `q` (`0..10,000`), followed by q records:
- `ISLAND rows cols`, then `rows` strings of `cols` bytes from `0`/`1`. Dimensions 1..1,000; at most 1,000,000 cells. Count 4-connected components of `1`.
- `COURSE n m`, then m directed pairs `course prerequisite` (`0 <= id < n`; `n <= 200,000`, `m <= 1,000,000`). Return a valid deterministic order or identify a cycle.
- `LADDER n start target`, then n unique lowercase words of equal length (length 1..16; n <= 100,000). `start` and `target` must be in the dictionary. One edge changes exactly one character. Return shortest path; ties choose lexicographically smallest full path.
EOF must follow the final record. Any malformed/extra token is an error (stderr, nonzero exit; no stdout).

**Output:** one line per record. `ISLAND`: component count. `COURSE`: `ORDER v0 ... v(n-1)` or `CYCLE`. `LADDER`: `NO PATH`, or `PATH k word0 ... word(k-1)` including both endpoints. For `start==target`, path contains that single word.

**Example**
```
Input:
3
ISLAND 2 3
110
010
COURSE 3 2
1 0
2 1
LADDER 3 hit cog
hit hot cog
Output:
1
ORDER 0 1 2
NO PATH
```
Starter: `13-graph-foundations/psets/13-06.cpp`; golden cases: `tests/13-06.json`.

<a id="problem-13-07"></a>
## Problem 13-07: depgraph resolver

**Kind:** TOOL · **Difficulty:** 4/5  
Resolve named dependencies to a stable build order and diagnose cycles.

Curriculum dependencies: `topological_sort`, `string`.

**Invocation:** no options. Input: `n m` (`n<=200,000`, `m<=1,000,000`), then n unique identifier lines, then m lines `target prerequisite`. Identifier is 1..128 ASCII characters from letters, digits, `_`, `-`, `.`, and cannot be `-`; names are case-sensitive. Duplicate dependency declarations are ignored. Self-dependency is a cycle. EOF after the final edge is required.

**Output:** on success, print `ORDER` then one identifier per line, using the lexicographically smallest currently-ready identifier at every step. On cycle, print `CYCLE` and then all vertices remaining in the unresolved dependency subgraph, lexicographically sorted (includes vertices blocked downstream of a cycle). A reference to an undeclared name, duplicate declared name, malformed input, or invalid CLI option is an error: stderr diagnostic, nonzero exit, no stdout. Empty graph prints `ORDER`.

**Example**
```
Input:
3 2
app
lib
base
app lib
lib base
Output:
ORDER
base
lib
app
```
Tool directory: `13-graph-foundations/tools/13-07-depgraph-resolver/`; golden cases: `tests/13-07.json`.
