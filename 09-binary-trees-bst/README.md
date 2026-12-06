# 09 — Binary trees and BST

**Theme:** Trees

## Problem index

| ID | Kind | Public files / dependencies | Contract |
|---|---|---|---|
| 09-01 | BUILD | `lib/dsa/09-01-tree_traversals.hpp`; `stack` | Three traversal orders, recursive/iterative/Morris |
| 09-02 | BUILD | `lib/dsa/09-02-bst.hpp`; `dsa_allocator` | Unique-key BST and bidirectional iterators |
| 09-03 | BUILD | `lib/dsa/09-03-order_statistic_tree.hpp`; `bst` | Rank and zero-based select |
| 09-04 | SOLVE | `psets/09-04.cpp`; `tree_traversals` | LCA queries on a rooted tree |
| 09-05 | SOLVE | `psets/09-05.cpp`; `tree_traversals` | Strict-BST check and edge diameter |
| 09-06 | SOLVE | `psets/09-06.cpp`; `queue`, `string` | Tree encode/decode/traversal reconstruction |
| 09-07 | TOOL | `tools/09-07-tree-printer/`; `tree_traversals`, `string` | Deterministic filesystem tree |

Console input is one request in the line layouts below. Unless otherwise noted, `n <= 200000`, IDs are zero-based, values fit signed 64-bit, and invalid syntax/structure or trailing tokens exits with status 2, writes an error to stderr, and emits no stdout. For valid tasks, empty structures are handled as specified. Generic tree/container sizes are limited by `size_t` and available memory; checked capacity arithmetic throws `std::length_error`.

## Specifications

### 09-01 — Tree traversals (BUILD)

Provide `dsa::binary_node<T>` with `value`, `left`, and `right` owning child pointers, plus `preorder_recursive`, `preorder_iterative`, `preorder_morris`, `inorder_recursive`, `inorder_iterative`, `inorder_morris`, `postorder_recursive`, `postorder_iterative`, and `postorder_morris`. Each accepts a root pointer and returns `std::vector<T>` of visited values; `T` is copy-constructible. Morris traversal temporarily threads links but must restore every link before returning; its root pointer is mutable. Other variants accept a const root pointer. Null root returns an empty vector; a node is visited once. Recursion depth follows tree height; iterative functions use O(height) auxiliary storage, Morris uses O(1) auxiliary storage.

Example:
```cpp
dsa::binary_node<int> root{2};
root.left = std::make_unique<dsa::binary_node<int>>(1);
root.right = std::make_unique<dsa::binary_node<int>>(3);
for (int x : dsa::inorder_iterative(&root)) std::cout << x;
```
Expected output: `123`.

### 09-02 — Binary search tree (BUILD)

Provide `dsa::bst<Key,Compare=std::less<Key>>` storing unique keys. Required API: `insert(key) -> pair<iterator,bool>`, `erase(key) -> 0 or 1`, `find` (iterator or end), `contains -> bool`, `lower_bound`/`upper_bound` (iterator or end), `begin/end`, `size`, `empty`, and `clear`. Iterators are bidirectional in comparator order; const iterators do not permit mutation of keys. Duplicate insertion leaves the tree unchanged. Bounds follow 06-01. Incrementing `end` or decrementing `begin` is outside the iterator contract; decrementing `end` on a nonempty tree reaches the maximum. All ordinary operations are O(height); this BST is not self-balancing. Key/comparator/allocator exceptions propagate.

Example:
```cpp
dsa::bst<int> t;
t.insert(4); t.insert(2); t.insert(7);
std::cout << *t.lower_bound(3) << ' ' << t.size();
```
Expected output: `4 3`.

### 09-03 — Order statistics tree (BUILD)

Provide `dsa::order_statistic_tree<Key,Compare>` as a unique-key ordered tree exposing the 09-02 set operations plus `rank(key)` and `select(k)`. `rank` returns the number of stored keys strictly less than key; `select` returns the iterator at zero-based sorted position `k`, or `end()` when `k >= size()`. Duplicate insertions are ignored. Augment subtree sizes on every mutation; rank/select and standard operations are O(height), which may be linear if the underlying BST is unbalanced. Empty tree gives `rank(key)==0` and `select(0)==end()`.

Example:
```cpp
dsa::order_statistic_tree<int> t;
t.insert(8); t.insert(2); t.insert(5);
std::cout << t.rank(5) << ' ' << *t.select(1);
```
Expected output: `1 5`.

### 09-04 — Lowest common ancestor (SOLVE)

Input line 1: `n q`; next line: `n` parent IDs in node order (the root's parent is `-1`); next `q` lines: `u v`. `1 <= n <= 200000`, `0 <= q <= 200000`. There must be exactly one root and every other parent must be an in-range ID; parent relations must form one connected acyclic rooted tree. Query IDs must be in range. Output the LCA ID for each query, one per line. A node is its own ancestor; a query with identical nodes returns that node.

Example:
```text
5 3
-1 0 0 1 1
3 4
2 4
0 3
```
Output:
```text
1
0
0
```

### 09-05 — Tree inspection (SOLVE)

Input: line 1 `n`; then `n` lines `value left right`, where child IDs are `-1` or in `[0,n)`. The representation must describe exactly one rooted tree: one node has no parent, no node has two parents, and all nodes are reachable without cycles. `n=0` represents the empty tree. Values are signed 64-bit. Output `YES diameter` if the tree is a strict BST (every left-subtree value is smaller and every right-subtree value greater), otherwise `NO diameter`. Diameter is the number of edges on the longest path; empty and one-node trees have diameter 0. Duplicate values make BST validation fail.

Example:
```text
3
2 1 2
1 -1 -1
3 -1 -1
```
Output: `YES 2`

### 09-06 — Tree codec (SOLVE)

One request starts with `ENC`, `DEC`, or `BUILD`.

* `ENC n`, then `n` lines `value left right` describes a tree by node IDs exactly as in 09-05; output its canonical breadth-first serialization.
* `DEC n`, then one line of `n` tokens, decodes a breadth-first serialization and outputs the same tree's canonical serialization. A token is a signed 64-bit integer or `#` for null. The root is first; each non-null token contributes its left then right child slots in queue order. Trailing `#` tokens are omitted canonically. Empty tree is the single token `#`. A serialization with child tokens after all parent slots are exhausted is invalid.
* `BUILD n`, then one line of `n` preorder integers and one line of `n` inorder integers. Values must be unique and both traversals must describe the same tree; output its canonical breadth-first serialization. `n=0` is allowed.

Canonical output is `count token...` on one line; `count` is the number of serialization tokens after trimming trailing null markers (empty tree is `1 #`). `BUILD` with syntactically valid but inconsistent traversals outputs `INVALID`; malformed records/IDs exit status 2. `n <= 200000`, values fit signed 64-bit.

Example:
```text
BUILD 3
2 1 3
1 2 3
```
Output: `5 2 1 3 # #`

### 09-07 — tree printer (TOOL)

Invocation: `tree [ROOT]`; default root is `.`. Traverse directories in unsigned-byte lexicographic name order. Print the root path on the first line and each descendant on its own line, using `├── ` and `└── ` branch markers and `│   ` continuation prefixes. In names, escape backslash as `\\`, newline as `\n`, and tab as `\t`; other bytes are emitted unchanged. Do not follow symbolic links; print symlink names as leaf entries. Hidden entries are included. Empty directories print only their own line. A path that cannot be read, a non-directory root, or invalid arguments is an error (status 2, stderr); no partial stdout is emitted. At most 100,000 entries and depth 256 are supported.

Example (directory contains files `a` and `b`):
```text
$ tree demo
demo
├── a
└── b
```
