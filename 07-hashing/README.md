# 07 — Hashing

**Theme:** Algorithms

## Problem index

| ID | Kind | Public files / dependencies | Contract |
|---|---|---|---|
| 07-01 | BUILD | `lib/dsa/07-01-hash_functions.hpp` | Stable integer/string hashes |
| 07-02 | BUILD | `lib/dsa/07-02-unordered_map.hpp`, `lib/dsa/07-02-unordered_set.hpp`; `list`, `hash_functions`, `dsa_allocator` | Separate-chaining containers |
| 07-03 | BUILD | `lib/dsa/07-03-linear_hash_map.hpp`, `lib/dsa/07-03-robin_hood_hash_map.hpp`; `vector`, `hash_functions` | Open-addressed maps |
| 07-04 | BUILD | `lib/dsa/07-04-cuckoo_hash_map.hpp`; `vector`, `hash_functions` | Two-choice cuckoo map |
| 07-05 | BUILD | `lib/dsa/07-05-bloom_filter.hpp`; `vector_bool`, `hash_functions` | Probabilistic membership |
| 07-06 | BUILD | `lib/dsa/07-06-count_min_sketch.hpp`; `vector`, `hash_functions` | Approximate frequencies |
| 07-07 | SOLVE | `psets/07-07.cpp`; `unordered_map`, `list` | Two-sum, anagram groups, LRU |
| 07-08 | TOOL | `tools/07-08-freq-and-dedup/`; `unordered_map`, `unordered_set`, `string` | Line frequency and stable dedup |

Console tasks read exactly the records specified below. Malformed input, trailing records, or invalid arguments exit with status 2, diagnostic on stderr, and no stdout. For 07-07, each request starts with a mode token. String tokens contain lowercase ASCII letters only; line-oriented 07-08 treats each complete line (including an empty line) as an exact byte string, excluding a terminal CR from CRLF. Counts and lengths are bounded as given; integer accumulation uses checked 64-bit arithmetic. BUILD component sizes are limited by `size_t` and available memory; capacity arithmetic overflow throws `std::length_error`, and allocation failures propagate.

## Specifications

### 07-01 — Hash toolkit (BUILD)

Expose `dsa::hash_int(std::uint64_t) -> std::uint64_t` using SplitMix64 finalization with constants `0x9e3779b97f4a7c15`, `0xbf58476d1ce4e5b9`, and `0x94d049bb133111eb` (the standard add/xor-shift/multiply sequence). Expose `dsa::hash_string(std::string_view) -> std::uint64_t` as 64-bit FNV-1a (offset basis `14695981039346656037`, prime `1099511628211`, unsigned bytes). Hash results are deterministic across platforms and process runs. Provide `dsa::hash<T>` callables for integral types (convert modulo 2^64) and `std::string`/`std::string_view`; do not specialize `std::hash`. Empty strings hash to the FNV offset basis.

Example:
```cpp
std::cout << (dsa::hash_string("") == 14695981039346656037ULL);
```
Expected output: `1`.

### 07-02 — Chained hash table (BUILD)

Provide `dsa::unordered_map<Key,T,Hash=dsa::hash<Key>,Equal=std::equal_to<Key>>` and `dsa::unordered_set<Key,Hash=dsa::hash<Key>,Equal=std::equal_to<Key>>` with default-constructible hash/equality policies. Required operations: `size`, `empty`, `clear`, `find`, `contains`, `erase(key)`, `insert`, `begin/end`, `bucket_count`, `load_factor`, `max_load_factor`, and `rehash`; maps additionally provide `at`, `operator[]`, and `insert_or_assign`. `find` returns an iterator (or `end`); `erase(key)` returns 0 or 1; `insert` returns `(iterator,bool)`. Maps store unique keys; inserting an existing key leaves its value unchanged and reports `false`; `insert_or_assign` replaces it. Sets ignore duplicate insertions and have the same insert return shape. Map `operator[]` inserts a value-initialized mapped value when absent; `at` throws `std::out_of_range` if absent. `bucket_count >= 1`, `load_factor = size/bucket_count`, default `max_load_factor=1.0`; provide getter/setter for maximum load factor, which must be finite and positive. Setting a lower maximum load factor immediately rehashes if needed. Growing/rehashing preserves elements and invalidates iterators. Iteration order is unspecified. `rehash(n)` chooses at least `max(n,ceil(size/max_load_factor))`. Element types must meet the usual hash/equality and allocator requirements. Container sizes are bounded only by `size_t` and available memory; allocation failures propagate.

Example:
```cpp
dsa::unordered_map<std::string, int> m;
m["pear"] = 4;
std::cout << m.at("pear") << ' ' << m.size();
```
Expected output: `4 1`.

### 07-03 — Open-addressed table (BUILD)

Provide `dsa::linear_hash_map<Key,T,Hash=dsa::hash<Key>,Equal=std::equal_to<Key>>` and `dsa::robin_hood_hash_map<Key,T,Hash=dsa::hash<Key>,Equal=std::equal_to<Key>>`; both expose the map operations from 07-02 except bucket metrics/iteration unless implemented as a documented extension. `find` returns iterator/end, `insert` returns `(iterator,bool)`, and `erase(key)` returns 0 or 1. Duplicate insertion preserves the original value; `operator[]` value-initializes a missing mapped value. Default maximum load factor is `0.8`; provide getter/setter, and insertion grows before exceeding it. Setting a lower maximum immediately rehashes if needed. `rehash(n)` chooses at least `max(n,ceil(size/max_load_factor))` slots. Erase uses tombstones/back-shifting as appropriate and lookup must continue across deleted slots. Rehash retains all key/value pairs and resets tombstones. Slot states are separate from user values, so every key/value, including zero/default values, is storable. Iteration order is unspecified; all arithmetic for capacity growth must detect `size_t` overflow and throw `std::length_error`.

Example:
```cpp
dsa::linear_hash_map<int, std::string> m;
m.insert({7, "seven"}); m.erase(7); m[7] = "again";
std::cout << m.at(7);
```
Expected output: `again`.

### 07-04 — Cuckoo table (BUILD)

`dsa::cuckoo_hash_map<Key,T,Hash1=dsa::hash<Key>,Hash2=dsa::hash<Key>,Equal=std::equal_to<Key>>` provides `size`, `empty`, `find`, `contains`, `at`, `operator[]`, `insert`, `insert_or_assign`, `erase`, `clear`, and `rehash`. `find` returns iterator/end; `insert`/`insert_or_assign` return `(iterator,bool)`; `erase(key)` returns 0 or 1; `operator[]` value-initializes a missing mapped value; `at` throws `std::out_of_range` if absent. Maintain two arrays of equal capacity C; first candidate is `hash_int(Hash1(key) xor seed1) mod C`, second is `hash_int(Hash2(key) xor seed2) mod C`, initially using seeds 0 and `0x9e3779b97f4a7c15`. Keep occupancy at or below 45% of total slots (2C), growing C as needed. Keys are unique and duplicate insertion leaves the mapped value unchanged. Start with C=8; `rehash(n)` requests at least n total slots and chooses the smallest C that fits the request and current load. A displacement chain is limited to `2*C` kicks; on a cycle, rebuild with doubled C and replace each seed by `hash_int(seed+1)`, retrying up to 16 times. If placement still fails, preserve the original map and throw `std::runtime_error`. Rehash preserves entries; iteration order is unspecified. Capacity arithmetic overflow throws `std::length_error`.

Example:
```cpp
dsa::cuckoo_hash_map<int, int> m;
m.insert({3, 30});
std::cout << m.at(3) << ' ' << m.contains(4);
```
Expected output: `30 0`.

### 07-05 — Bloom filter (BUILD)

Construct `dsa::bloom_filter<Key,Hash=dsa::hash<Key>>(expected_items, false_positive_rate)` where `expected_items > 0` and `0 < false_positive_rate < 1`; invalid parameters throw `std::invalid_argument`. Use `m=ceil(-n*ln(p)/(ln 2)^2)` bits and `k=max(1,round((m/n)*ln 2))` probes (`round` is nearest integer, ties upward). For each key, let `h1=Hash(key)` and `h2=hash_int(h1 xor 0x9e3779b97f4a7c15) | 1`; probe `(h1+i*h2) mod m`, with unsigned arithmetic modulo 2^64 before the modulo by `m`. Expose `void insert(const Key&)`, `bool possibly_contains(const Key&) const`, `bit_count()`, and `hash_count()`. Inserted keys must always test present; absent keys may be false positives, with the configured probability as the design target, not a per-query guarantee. Repeated insertion has no additional effect. Keys are hashed deterministically; the filter is not thread-safe. Size computations are checked; impossible allocation throws normally.

Example:
```cpp
dsa::bloom_filter<std::string> f(100, 0.01);
f.insert("kiwi");
std::cout << f.possibly_contains("kiwi");
```
Expected output: `1`.

### 07-06 — Count-min sketch (BUILD)

Construct `dsa::count_min_sketch<Key,Hash=dsa::hash<Key>>(width, depth)` with positive dimensions and `uint64_t` counters. Expose `void add(const Key&, uint64_t count=1)`, `uint64_t estimate(const Key&) const`, `width()`, and `depth()`. Row `r` uses `hash_int(Hash(key) xor (0x9e3779b97f4a7c15*(r+1))) mod width`, with unsigned arithmetic modulo 2^64. Each update increments exactly one counter per row, and estimate is the minimum of those counters. It never underestimates the accumulated frequency unless a counter saturates; counters saturate at `UINT64_MAX` rather than wrap. For ideal independent row hashes, the standard guarantee is estimate <= true frequency + `e*N/width` with probability at least `1-exp(-depth)`, where N is total update mass. Width/depth product is checked for `size_t` overflow. Hashing is deterministic and independent per row. An update of zero is a no-op.

Example:
```cpp
dsa::count_min_sketch<std::string> s(128, 4);
s.add("red", 3);
std::cout << s.estimate("red");
```
Expected output: `3`.

### 07-07 — Hashing workloads (SOLVE)

`n <= 200000`. `TWO_SUM` values and target lie in `[-10^12,10^12]`; `LRU` keys and values are signed 64-bit integers.

* `TWO_SUM n target` followed by `n` integers. Output `i j` for the lexicographically smallest zero-based pair `i<j` whose values sum to target; otherwise `NONE`. A valid pair is chosen even when values repeat.
* `ANAGRAM n` followed by `n` lowercase ASCII words, each at most 100 characters. Group words by their sorted-character signature. Output one line per group as `count word...`; groups appear in order of their first input member and words retain input order. Empty groups produce no lines.
* `LRU capacity q` followed by `q` commands, each `PUT key value` or `GET key`; `0 <= capacity <= 200000`, `q <= 200000`. `PUT` inserts/replaces and marks most-recent; capacity zero stores nothing. Each `GET` outputs the value and marks it recent, or `MISS`; PUT emits no line. Evict least-recently-used key when necessary.

Examples (each is a complete independent request):
```text
TWO_SUM 5 8
4 4 1 7 3
```
Output: `0 1`

```text
ANAGRAM 4
eat tea tan ate
```
Output:
```text
3 eat tea ate
1 tan
```

```text
LRU 1 4
PUT 2 8
GET 2
PUT 3 9
GET 2
```
Output:
```text
8
MISS
```

### 07-08 — freq and dedup (TOOL)

Invocation: `freq` or `dedup`, with no options. Read up to 200,000 lines, each at most 4,096 bytes. `freq` outputs one `count<TAB>line` record per distinct line in unsigned-byte lexicographic order. `dedup` outputs each distinct line once, in first-occurrence order. Empty lines are valid records. Output strings are written literally except the tab separator in `freq`; a line containing a tab is therefore permitted and remains part of its text. Invalid invocation or oversized input is an error (status 2, stderr, no stdout).

Example:
```text
$ printf 'pear\napple\npear\n' | freq
1	apple
2	pear
```
