# 10 — Balanced and ordered structures

**Theme:** Trees

## Problem index

| ID | Kind | Public files / dependencies | Contract |
|---|---|---|---|
| 10-01 | BUILD | `lib/dsa/10-01-avl_tree.hpp`; `bst` | AVL ordered set |
| 10-02 | BUILD | `lib/dsa/10-02-map.hpp`, `lib/dsa/10-02-set.hpp`, `lib/dsa/10-02-multimap.hpp`, `lib/dsa/10-02-multiset.hpp`; `dsa_allocator` | Red-black ordered associative containers |
| 10-03 | BUILD | `lib/dsa/10-03-treap.hpp`, `lib/dsa/10-03-splay_tree.hpp`; `bst` | Randomized and access-adaptive ordered sets |
| 10-04 | BUILD | `lib/dsa/10-04-btree.hpp`; `vector`, `dsa_allocator` | Multiway ordered set |
| 10-05 | BUILD | `lib/dsa/10-05-skip_list.hpp`; `dsa_allocator` | Seeded probabilistic ordered set |
| 10-06 | SOLVE | `psets/10-06.cpp`; `map` | Dynamic integer-interval union |
| 10-07 | SOLVE | `psets/10-07.cpp`; `multiset` | Fixed-window median |
| 10-08 | SOLVE | `psets/10-08.cpp`; `map` | Capacity-limited calendar bookings |
| 10-09 | TOOL | `tools/10-09-ordered-kvstore/`; `map`, `string` | Ordered in-memory key/value CLI |

Generic ordered containers below store unique keys unless expressly called a multi-container. Their default ordering is `std::less<Key>`; ordering is defined by a strict weak ordering `Compare`, and equivalent keys are those for which neither key compares less than the other. Console tasks read the exact line layouts given below. Malformed input or trailing records exits with status 2, writes a diagnostic to stderr, and emits no stdout. Numeric ranges and overflow behavior are specified per task. Component sizes are limited by `size_t` and available memory; checked capacity arithmetic throws `std::length_error`.

## Specifications

### 10-01 — AVL tree (BUILD)

Provide `dsa::avl_tree<Key,Compare>` with set-like operations: `insert` returning `(iterator,bool)`, `erase(key)` returning 0/1, `find`/`lower_bound`/`upper_bound` returning iterator or `end`, `contains -> bool`, bidirectional `begin/end`, `size`, `empty`, and `clear`. Keys are unique; duplicate insertion does not change the tree. Iteration is sorted by `Compare`; `end` decrement on a nonempty tree reaches its maximum. Maintain AVL height metadata and restore balance after insertion/erase; height is O(log n). Bound queries follow 06-01. No exposed mutable key access.

Example:
```cpp
dsa::avl_tree<int> t;
for (int x : {8, 3, 10, 1}) t.insert(x);
std::cout << *t.lower_bound(4) << ' ' << t.size();
```
Expected output: `8 4`.

### 10-02 — Red-black map (BUILD)

Provide `dsa::map<Key,T,Compare>`, `set<Key,Compare>`, `multimap<Key,T,Compare>`, and `multiset<Key,Compare>` with red-black balancing. Required standard-style operations: `size`, `empty`, `clear`, bidirectional iteration, `find`/`lower_bound`/`upper_bound` (iterator or end), `contains -> bool`, `equal_range -> pair<iterator,iterator>`, `erase(key) -> count`, `erase(iterator) -> next iterator`, and `insert`. Maps additionally expose `at` (reference), `operator[]` (insert value-initialized mapped value if absent), and `insert_or_assign`; sets expose key-valued iterators. Unique-map/set insert returns `(iterator,bool)`; multi-map/set insert returns iterator. Unique containers reject duplicate insertion without replacing; multi-containers retain every inserted equivalent key, with equivalent-key iteration order preserving insertion order. Iterators remain valid except for erased elements. All operations are O(log n) worst case, excluding output/range iteration. Allocation/element/comparator exceptions propagate without leaks.

Example:
```cpp
dsa::map<std::string, int> m;
m["kiwi"] = 6;
std::cout << m.at("kiwi") << ' ' << m.size();
```
Expected output: `6 1`.

### 10-03 — Self-adjusting trees (BUILD)

Provide `dsa::treap<Key,Compare>` and `dsa::splay_tree<Key,Compare>` with the unique-key ordered-set interface from 10-01. Treap construction accepts a 64-bit seed (default 0); for each distinct insertion advance the seed by `0x9e3779b97f4a7c15` modulo 2^64 and use `dsa::hash_int(seed)` as priority. Equal priorities are ordered by key as a deterministic tie-break. Copies preserve generator state; insertion restores both BST and heap invariants. A non-const splay-tree `find` splays the found node or, if absent, the last-visited node to root; insert/erase also splay, while const lookup does not mutate. Treap has expected O(log n) operations for independent random priorities; splay operations are amortized O(log n), worst case O(n) individually. Duplicate insertions are no-ops.

Example:
```cpp
dsa::splay_tree<int> t;
t.insert(2); t.insert(1); t.insert(3);
std::cout << *t.find(1) << ' ' << *t.begin();
```
Expected output: `1 1`.

### 10-04 — B-tree (BUILD)

Provide `dsa::btree<Key,Compare>` as a unique-key ordered set with constructor `btree(minimum_degree)` and the 10-01 set operations, plus `validate() const`. `insert` returns `(iterator,bool)`; `erase(key)` returns 0/1; lookup/bounds return iterator or end. Minimum degree `t` must be at least 2; otherwise throw `std::invalid_argument`. Each non-root node contains `t-1` through `2t-1` keys; internal nodes have one more child than key count. Duplicate insertion is ignored. `validate` checks occupancy, child counts, sorted key ranges, and equal leaf depth without mutation. Search, insert, erase, bounds, and iteration are O(log n) tree levels (within-node search may be linear). Node splits/merges must preserve all keys.

Example:
```cpp
dsa::btree<int> t(2);
for (int x : {4, 1, 7, 3}) t.insert(x);
std::cout << *t.lower_bound(2) << ' ' << t.validate();
```
Expected output: `3 1`.

### 10-05 — Skip list (BUILD)

Provide `dsa::skip_list<Key,Compare>` with the unique-key ordered-set interface from 10-01, plus construction with an explicit 64-bit seed. `insert` returns `(iterator,bool)`; `erase(key)` returns 0/1; lookup/bounds return iterator or end. For each distinct insertion, advance the seed by `0x9e3779b97f4a7c15` modulo 2^64 and compute `x=dsa::hash_int(seed)`; level starts at 1 and increases once for each consecutive low-order 1 bit of x, capped at 32. Thus `P(level >= h)=2^{-(h-1)}` under ideal output bits, and the same seed/operation sequence yields the same levels. Duplicate insertions consume no random value. `validate() const` checks sorted links, level membership, and size. Expected O(log n) search/insert/erase with a randomized seed; worst case O(n). Empty bounds and iterator behavior match ordinary ordered sets.

Example:
```cpp
dsa::skip_list<int> s(42);
s.insert(5); s.insert(2); s.insert(8);
std::cout << *s.lower_bound(3) << ' ' << s.validate();
```
Expected output: `5 1`.

### 10-06 — Interval merging (SOLVE)

Input line 1: `n q`; next `n` lines: inclusive integer intervals `left right`; next `q` lines: `ADD left right`, `REMOVE left right`, or `QUERY`. Endpoints are in `[-10^9,10^9]`, `0 <= n,q <= 200000`, and each interval requires `left <= right`. The maintained multiset retains original intervals. ADD adds one occurrence and outputs `OK`; REMOVE removes one exact occurrence and outputs `OK`, or outputs `NO` if absent. After every QUERY, output the number of connected union intervals followed by one `left right` line per union interval. Intervals that overlap or are adjacent on the integer line are merged; all arithmetic is widened before checking adjacency. A query on empty state outputs `0`.

Example:
```text
2 3
1 3
5 7
ADD 4 4
QUERY
REMOVE 1 3
```
Output:
```text
OK
1
1 7
OK
```

### 10-07 — Sliding median (SOLVE)

Input: line 1 `n k`; line 2 has `n` signed 64-bit integers in `[-10^12,10^12]`. Require `1 <= k <= n <= 200000`. Output the median of each contiguous window of length `k`, one per line, in original window order. Odd windows use the middle value; even windows use the arithmetic mean of the two middle values, printed exactly with one decimal digit. Duplicate values are separate elements and expiration removes one occurrence only. Compute sums in a wider type to avoid overflow.

Example:
```text
5 2
1 4 2 3 8
```
Output:
```text
2.5
3.0
2.5
5.5
```

### 10-08 — Calendar booking (SOLVE)

Input line 1: `capacity q`; then `q` lines `start end`, each a booking request. `1 <= capacity <= 1000`, `0 <= q <= 200000`, and endpoints are signed 64-bit values in `[-10^12,10^12]`, with `start < end`. Bookings occupy half-open intervals `[start,end)`. Process requests in input order; accept iff adding the booking never makes concurrent occupancy exceed capacity, otherwise reject without changing the calendar. Output `ACCEPT` or `REJECT` per request. At the same timestamp, endings occur before beginnings. Duplicate requests count separately.

Example:
```text
1 3
1 5
2 4
5 7
```
Output:
```text
ACCEPT
REJECT
ACCEPT
```

### 10-09 — Ordered kvstore (TOOL)

Invocation: `kvstore` with no arguments. Stdin starts with command count `q` (`0 <= q <= 200000`), followed by exactly `q` command lines. Keys and values are nonempty tokens of at most 256 bytes with no whitespace; comparisons use unsigned-byte lexicographic order. Commands:

* `SET key value`: insert or replace; output `OK`.
* `GET key`: output its value or `NOT_FOUND`.
* `DEL key`: erase if present; output `OK` or `NOT_FOUND`.
* `RANGE low high`: output the number of entries with `low <= key < high`, then one `key value` line for each in sorted key order. If `low >= high`, output `0`.

The store is initially empty and lasts for one process only. Duplicate SET replaces the previous value. Invalid commands, empty/oversized tokens, or incorrect command count are errors (status 2, stderr, no stdout).

Example:
```text
5
SET pear green
SET apple red
GET pear
RANGE apple pear
DEL pear
```
Output:
```text
OK
OK
green
1
apple red
OK
```
