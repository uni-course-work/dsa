# 12 — Strings and tries

**Theme:** Algorithms

## Problem index

- [12-01 Trie family](#problem-12-01) (BUILD)
- [12-02 Prefix matching](#problem-12-02) (BUILD)
- [12-03 Rolling hash](#problem-12-03) (BUILD)
- [12-04 Aho-Corasick](#problem-12-04) (BUILD)
- [12-05 Suffix array](#problem-12-05) (BUILD)
- [12-06 Dictionary challenges](#problem-12-06) (SOLVE)
- [12-07 grep -F clone](#problem-12-07) (TOOL)

String positions and lengths in this chapter count bytes, not Unicode code points. Comparisons are unsigned-byte lexicographic comparisons. Empty strings are supported unless an operation explicitly disallows them.

## Problem statements

<a id="problem-12-01"></a>
## Problem 12-01: Trie family

**Kind:** BUILD · **Difficulty:** 5/5  
Implement an uncompressed prefix trie and a path-compressed radix dictionary.

**Public files:** `12-strings-tries/lib/dsa/12-01-trie.hpp`, `12-strings-tries/lib/dsa/12-01-radix_tree.hpp`; namespace `dsa`; dependencies `string`, `dsa_allocator`.

**API contract:** Both `Trie` and `RadixTree` expose `insert(std::string_view) -> bool`, `contains(std::string_view) const`, `erase(std::string_view) -> bool`, `size() const`, and `words_with_prefix(std::string_view) const -> std::vector<std::string>`. Insertion returns false for an existing word; erase returns false if absent. Empty word and empty prefix are valid; empty prefix enumerates all keys. Enumeration is byte-lexicographic and duplicate-free. Radix paths must remain compressed after erase. Operations are O(length) plus output size for enumeration. Strings are limited to 1 MiB and each structure to 1,000,000 keys.

**Example:**
```cpp
dsa::Trie t;
t.insert("ant"); t.insert("and");
auto words = t.words_with_prefix("an"); // {"and", "ant"}
```

<a id="problem-12-02"></a>
## Problem 12-02: Prefix matching

**Kind:** BUILD · **Difficulty:** 4/5  
Implement KMP prefix preprocessing/search and Z preprocessing.

**Public files:** `12-strings-tries/lib/dsa/12-02-kmp.hpp`, `12-strings-tries/lib/dsa/12-02-z_function.hpp`; namespace `dsa`; dependencies `vector`, `string`.

**API contract:** Provide `prefix_function(std::string_view) -> std::vector<size_t>`, `kmp_search(text,pattern) -> std::vector<size_t>`, and `z_function(std::string_view) -> std::vector<size_t>`. Prefix and Z arrays have the input byte length; for nonempty input, `z[0] == 0`. Search returns all starting byte offsets in increasing order, including overlaps. Empty pattern matches at every boundary `0..text.size()`; empty text and nonempty pattern yields no matches. Each input is limited to 10,000,000 bytes; algorithms must run in O(n+m) time and O(n) auxiliary memory.

**Example:**
```cpp
auto p = dsa::kmp_search("ababa", "aba"); // {0, 2}
```

<a id="problem-12-03"></a>
## Problem 12-03: Rolling hash

**Kind:** BUILD · **Difficulty:** 4/5  
Provide deterministic double rolling hashes for byte substrings; hash equality is a filter, not proof of string equality.

**Public file:** `12-strings-tries/lib/dsa/12-03-rolling_hash.hpp`; namespace `dsa`; dependencies `vector`, `string`.

**API contract:** `RollingHash(std::string_view)`, `size()`, `hash(first,last) -> HashPair`, and `equal_substrings(a,b,length) -> bool` (the latter performs byte-for-byte verification after matching hashes). `HashPair` contains two `std::uint64_t` fields: `first` uses `(base,modulus)=(911382323,1000000007)` and `second` uses `(972663749,1000000009)`. Ranges are half-open. Empty substrings are valid and have the same hash. Invalid range endpoints throw `std::invalid_argument`. For each input byte, let `b` be its unsigned value and use `b+1` in the polynomial prefix hash. For each pair, define `h[0]=0`, `h[i+1]=(h[i]*base+b+1) mod modulus`, and `hash(l,r)=(h[r]-h[l]*base^(r-l)) mod modulus`, normalized to `[0,modulus)`. `equal_substrings` throws `invalid_argument` if either requested range is out of bounds and must return exact equality despite possible hash collisions. Inputs are at most 10,000,000 bytes; O(n) preprocessing and O(1) hash extraction.

**Example:**
```cpp
dsa::RollingHash h("banana");
bool same = h.equal_substrings(1, 3, 3); // true: "ana" == "ana"
```

<a id="problem-12-04"></a>
## Problem 12-04: Aho-Corasick

**Kind:** BUILD · **Difficulty:** 5/5  
Implement a multi-pattern matcher that reports overlapping matches.

**Public file:** `12-strings-tries/lib/dsa/12-04-aho_corasick.hpp`; namespace `dsa`; dependencies `trie`, `queue`.

**API contract:** `AhoCorasick`, `add_pattern(std::string_view) -> size_t`, `build()`, and `search(text) const -> vector<Match>`, where `Match` contains `pattern_id`, `start`, and `end` (half-open byte offsets). IDs are insertion order, including duplicate patterns as distinct IDs. Empty patterns are rejected with `std::invalid_argument`; adding after `build()` is rejected. Search before build is rejected. Report all overlapping occurrences, sorted by `(end, pattern_id)`; a match at position `end` is included. Pattern count <= 100,000, total pattern bytes <= 1,000,000, text <= 10,000,000 bytes. Build is O(total pattern bytes × alphabet-transition representation); search O(text + matches).

**Example:**
```cpp
dsa::AhoCorasick ac;
ac.add_pattern("ana"); ac.build();
auto m = ac.search("banana"); // two matches, [1,4) and [3,6), pattern_id 0
```

<a id="problem-12-05"></a>
## Problem 12-05: Suffix array

**Kind:** BUILD · **Difficulty:** 5/5  
Construct a suffix array and its adjacent-suffix LCP array.

**Public files:** `12-strings-tries/lib/dsa/12-05-suffix_array.hpp`, `12-strings-tries/lib/dsa/12-05-lcp_array.hpp`; namespace `dsa`; dependencies `vector`, `string`.

**API contract:** `suffix_array(std::string_view) -> vector<size_t>` returns all suffix starting offsets, sorted by unsigned-byte lexicographic order; the empty suffix is not included. `lcp_array(text, sa) -> vector<size_t>` returns `n-1` values, where result `i` is the common-prefix byte length of suffixes `sa[i]` and `sa[i+1]`. It rejects an SA that is not a permutation of `[0,n)`. Empty and one-byte texts produce empty LCP arrays. Text length <= 2,000,000; construction O(n log n) or better.

**Example:**
```cpp
auto sa = dsa::suffix_array("banana"); // {5, 3, 1, 0, 4, 2}
```

<a id="problem-12-06"></a>
## Problem 12-06: Dictionary challenges

**Kind:** SOLVE · **Difficulty:** 5/5  
Handle autocomplete, four-neighbour word search, and longest repeated substring in one command stream.

Curriculum dependencies: `trie`, `suffix_array`.

**Input grammar:** The first token is `q` (`0..10,000`). Each of the next q records is one of:
- `AUTO n prefix`, then `n` lowercase ASCII words (`0 <= n <= 100,000`, word length 1..100, prefix may be `-` for empty). Return dictionary words with that prefix.
- `WORD rows cols`, then `rows` lowercase ASCII grid rows of exactly `cols` bytes, then `n` (`0 <= n <= 100,000`) and n lowercase ASCII candidate words. Dimensions are 1..100; words have length 1..10,000. A word is present when a path of horizontally/vertically adjacent cells spells it without reusing a cell.
- `REPEAT text`, where text is a nonempty lowercase ASCII token of length at most 200,000.
Whitespace separates tokens; EOF must follow the final record. Any malformed/extra input is an error (stderr, nonzero exit, no stdout).

**Output:** one result block per record, in input order. `AUTO` prints the number of distinct matching words, then each matching word on its own line in lexicographic order. `WORD` prints the number of distinct found candidates, then each found word once in lexicographic order. `REPEAT` prints the longest repeated substring, or `-` if none exists; ties choose the lexicographically smallest substring.

**Example**
```
Input:
2
AUTO 4 ap
app apple ape apt
REPEAT banana
Output:
3
ape
app
apple
ana
```
Starter: `12-strings-tries/psets/12-06.cpp`; golden cases: `tests/12-06.json`.

<a id="problem-12-07"></a>
## Problem 12-07: grep -F clone

**Kind:** TOOL · **Difficulty:** 5/5  
Search text lines for multiple literal patterns, reporting all overlapping matches.

Curriculum dependencies: `aho_corasick`, `string`.

**Invocation:** no options. Input is `p t` (`0 <= p <= 10,000`, `0 <= t <= 100,000`), followed by p pattern lines and t text lines. Lines are byte strings and may be empty; the count line is decimal integers separated by one or more spaces. A line beginning with any content is data, not a command. Each pattern is at most 1 MiB, total patterns <= 10 MiB, each text line <= 10 MiB. A final newline after the last line is optional; the declared number of lines governs parsing. Empty pattern matches every byte boundary in every text line.

**Output:** for each text line (one-based `line`), emit each match as `line:start:pattern`, with one-based byte `start`; empty-pattern matches include byte boundaries from 1 through `line_length+1`. Sort matches by `(line,start,pattern_id)`; pattern IDs are one-based input order. Emit no lines if there are no matches. Invalid counts, truncated lines, excessive bounds, or extra bytes after the declared lines produce a stderr diagnostic and nonzero exit; stdout remains empty.

**Example**
```
Input:
2 1
ana
na
banana
Output:
1:2:1
1:3:2
1:4:1
1:5:2
```
Tool directory: `12-strings-tries/tools/12-07-grep--f-clone/`; golden cases: `tests/12-07.json`.
