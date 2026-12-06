# 08 — Heaps and priority queues

**Theme:** Algorithms

## Problem index

| ID | Kind | Public files / dependencies | Contract |
|---|---|---|---|
| 08-01 | BUILD | `lib/dsa/08-01-push_heap.hpp`, `lib/dsa/08-01-pop_heap.hpp`, `lib/dsa/08-01-make_heap.hpp`; `vector` | Random-access binary heap algorithms |
| 08-02 | BUILD | `lib/dsa/08-02-priority_queue.hpp`; heap primitives, `vector` | Heap-backed adapter |
| 08-03 | BUILD | `lib/dsa/08-03-dary_heap.hpp`; `vector` | Configurable-arity heap |
| 08-04 | BUILD | `lib/dsa/08-04-indexed_heap.hpp`; `vector`, `unordered_map` | Stable handles and decrease-key |
| 08-05 | BUILD | `lib/dsa/08-05-pairing_heap.hpp`, `lib/dsa/08-05-leftist_heap.hpp`; `dsa_allocator` | Meldable heaps |
| 08-06 | BUILD | `lib/dsa/08-06-heap_sort.hpp`; heap primitives | In-place heapsort |
| 08-07 | SOLVE | `psets/08-07.cpp`; `priority_queue`, `indexed_heap` | Top-k, running median, merge, scheduler |
| 08-08 | TOOL | `tools/08-08-streaming-topk/`; `priority_queue`, `string` | Bounded-memory streaming top-k |

Console-task input is one whitespace-tokenized request using the line layout specified below. Malformed input, trailing tokens, invalid options, or invalid parameter ranges exit with status 2, diagnostic on stderr, and no stdout. Signed values are bounded by `10^12` except scheduler IDs/priorities, which are signed 64-bit; workload counts are at most 200,000 unless stated otherwise. Component sizes are limited by `size_t` and available memory; checked capacity arithmetic throws `std::length_error`.

## Specifications

### 08-01 — Binary heap algorithms (BUILD)

Provide `void dsa::make_heap(first,last,comp)`, `push_heap`, and `pop_heap` for random-access iterators. `comp` is a strict weak ordering; by default `std::less<>` gives a max-heap. `make_heap` accepts any range; `push_heap` requires `[first,last-1)` already be a heap; `pop_heap` requires a nonempty heap and swaps its root to `last-1`, leaving `[first,last-1)` a heap. Empty/singleton `make_heap` and `push_heap` are no-ops; `pop_heap` on an empty range throws `std::invalid_argument` (singleton is a no-op). Algorithms mutate in place and allocate no memory. Complexity: make at most `3N` comparisons; push/pop O(log N) comparisons. Comparison counts are observed by supplying a counting comparator.

Example:
```cpp
std::vector<int> v{2, 5, 1};
dsa::make_heap(v.begin(), v.end());
std::cout << v.front();
```
Expected output: `5`.

### 08-02 — Priority queue (BUILD)

Provide `dsa::priority_queue<T,Container=std::vector<T>,Compare=std::less<T>>`. Required API: default/range construction, `empty`, `size`, `top` returning `const T&`, `push`, `emplace`, and `pop` returning void. It is a max-priority queue by default; `Compare(a,b)==true` means `a` has lower priority than `b`. `top` and `pop` on empty throw `std::out_of_range`. `pop` removes the highest-priority element; equivalent priorities have unspecified order. Push/emplace are O(log n), top O(1), pop O(log n). Element/comparator exceptions propagate with the underlying container's guarantees.

Example:
```cpp
dsa::priority_queue<int> q;
q.push(4); q.push(9);
std::cout << q.top(); q.pop();
std::cout << ' ' << q.top();
```
Expected output: `9 4`.

### 08-03 — D-ary heap (BUILD)

Provide `dsa::dary_heap<T,Compare=std::less<T>>` with constructor `(arity, comp={})`, `empty`, `size`, `top` returning `const T&`, `push`, `emplace`, `pop` returning void, and `valid_heap() const`. Arity must be at least 2 or construction throws `std::invalid_argument`. Parent/child indices follow a zero-based d-ary heap. Default comparator gives a max-heap; ties need not be stable. Empty `top`/`pop` throw `std::out_of_range`. `valid_heap` checks the invariant without mutation; operations are logarithmic in the heap height, with up to `d` child comparisons per level.

Example:
```cpp
dsa::dary_heap<int> h(3);
h.push(2); h.push(8); h.push(5);
std::cout << h.top() << ' ' << h.valid_heap();
```
Expected output: `8 1`.

### 08-04 — Indexed heap (BUILD)

Provide `dsa::indexed_heap<Id,Priority,Compare=std::greater<Priority>>` as a min-priority queue with unique IDs; `Compare` follows the priority ordering of 08-02, so the default makes the smallest priority the top. Required API: `insert(id,priority) -> handle`, `contains(id) -> bool`, `top() -> const std::pair<Id,Priority>&`, `pop() -> std::pair<Id,Priority>` by value, `decrease_key(handle,new_priority) -> void`, `erase(handle) -> bool`, `size`, and `empty`. A decrease must improve priority under `Compare` (with the default comparator, `new_priority <= old_priority`); worsening updates throw `std::invalid_argument`, while an equal-priority update is a no-op. Duplicate IDs throw `std::invalid_argument`. Handles contain an internal generation and become invalid after erase/pop; invalid or stale handles throw `std::out_of_range`. Empty top/pop throw `std::out_of_range`. The reference returned by top remains valid until the next mutation. Equal priorities are stable by insertion order. Each operation is O(log n), apart from ID lookup's average O(1).

Example:
```cpp
dsa::indexed_heap<int, int> h;
auto a = h.insert(10, 9);
h.insert(20, 7);
h.decrease_key(a, 4);
std::cout << h.top().first;
```
Expected output: `10`.

### 08-05 — Meldable heaps (BUILD)

Provide `dsa::pairing_heap<T,Compare>` and `dsa::leftist_heap<T,Compare>` with `empty`, `size`, `top` returning `const T&`, `push`, `emplace`, `pop` returning void, and `meld(other)` returning void. Comparator semantics match 08-02; default is max-heap. `meld` transfers all nodes and leaves `other` empty; self-meld is a no-op. The caller must ensure both comparator objects induce the same ordering; otherwise meld violates its precondition. Empty top/pop throw `std::out_of_range`. Pairing-heap meld is O(1) amortized; leftist-heap meld O(log n). Element ownership is released through the supplied allocator.

Example:
```cpp
dsa::leftist_heap<int> a, b;
a.push(3); b.push(8); a.meld(b);
std::cout << a.top() << ' ' << b.empty();
```
Expected output: `8 1`.

### 08-06 — Heapsort (BUILD)

Provide `void dsa::heap_sort(first,last,comp)` for random-access iterators. The comparator defines ascending order: with default `std::less<>`, the result is nondecreasing. Sorts in place in O(n log n) time and O(1) auxiliary storage; it is not stable. Empty and singleton ranges are unchanged. Invalid iterator ranges are outside the contract; comparator/element exceptions propagate.

Example:
```cpp
std::vector<int> v{4, 1, 3, 1};
dsa::heap_sort(v.begin(), v.end());
for (int x : v) std::cout << x;
```
Expected output: `1134`.

### 08-07 — Priority workloads (SOLVE)

Each request begins with one mode token:

* `TOPK n k`, then one line of `n` integers (`0 <= k <= n`). Output the `k` largest values in nonincreasing order, one space-separated line; duplicates are retained. For `k=0`, output an empty line.
* `MEDIAN n`, then one line of `n` integers (`1 <= n <= 200000`). Output the median of every prefix on its own line. Odd prefix: middle value; even prefix: arithmetic mean of the two middle values, printed exactly with one decimal digit (`.0` or `.5`). Use widened arithmetic for the mean.
* `MERGE k`, then for each of `k` sorted sequences a line `length values...`; `0 <= k <= 10000`, total elements <= 200000. Output all values merged in nondecreasing order on one line; equal values may be emitted in any order.
* `SCHED n`, then `n` lines `id priority`. IDs are unique signed 64-bit integers; priorities are signed 64-bit. Output IDs in descending priority order; equal-priority jobs keep input order. This represents all jobs being ready at time zero.

Examples (independent requests):
```text
TOPK 6 3
4 9 2 9 1 5
```
Output: `9 9 5`

```text
MEDIAN 4
1 4 2 3
```
Output:
```text
1.0
2.5
2.0
2.5
```

```text
MERGE 3
3 1 4 9
0
2 2 7
```
Output: `1 2 4 7 9`

```text
SCHED 3
11 4
12 9
13 9
```
Output: `12 13 11`

### 08-08 — Streaming topk (TOOL)

Invocation: `topk K`; read one signed 64-bit integer per input line, at most 200,000 lines and `0 <= K <= 200000`. Retain only the K largest values (O(K) auxiliary memory) and output them in nonincreasing order on one line; duplicates count as separate values. `K=0` or empty input produces an empty line. K larger than the number of records returns all records. Blank lines, non-integers, values outside `[-10^12,10^12]`, extra arguments, or oversized streams are errors (status 2, stderr, no stdout).

Example:
```text
$ printf '4\n9\n2\n9\n' | topk 2
9 9
```
