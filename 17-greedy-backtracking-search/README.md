# 17 — Greedy, backtracking, search

**Theme:** Algorithms

## Problem index

- [17-01 Interval scheduling](#problem-17-01) (SOLVE): Maximum compatible half-open intervals.
- [17-02 Huffman coding](#problem-17-02) (BUILD): Canonical byte Huffman codec.
- [17-03 Constraint puzzles](#problem-17-03) (SOLVE): N-queens and 9×9 Sudoku.
- [17-04 Meet in the middle](#problem-17-04) (SOLVE): Maximum subset sum not exceeding a target.
- [17-05 Branch and bound](#problem-17-05) (SOLVE): 0/1 knapsack with deterministic reconstruction.
- [17-06 huff compressor](#problem-17-06) (TOOL): Byte-stream Huffman compressor and decompressor.

## Problem statements

<a id="problem-17-01"></a>
## Problem 17-01: Interval scheduling

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** SOLVE · **Difficulty:** 3/5  
**Files:** `17-greedy-backtracking-search/psets/17-01.cpp`; cases in `17-greedy-backtracking-search/tests/17-01.json`.  
**Dependencies:** `intro_sort`, `vector`.

Select a maximum-cardinality compatible subset of the input intervals. Intervals are nonempty and half-open `[start,end)`; an interval ending at `t` is compatible with one starting at `t`.

**Input:** `n` (`0 ≤ n ≤ 200000`), then `n` lines `start end`, where both are signed 64-bit integers and `start < end`. Each line's one-based position is its ID. No extra tokens.

**Output:** selected count, then their IDs in selection order. The deterministic greedy order sorts by `(end, start, ID)` ascending and accepts each interval whose start is at least the previous selected end. Thus ties are settled by that ordering; the output is this greedy solution. Empty input workload (`n=0`) yields `0` and a blank second line. Malformed input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
3                     2
0 2                   1 2
2 4
1 3
```

<a id="problem-17-02"></a>
## Problem 17-02: Huffman coding

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** BUILD · **Difficulty:** 5/5  
**Public header:** `17-greedy-backtracking-search/lib/dsa/17-02-huffman_codec.hpp`.  
**Dependencies:** `priority_queue`, `string`; tests: `17-greedy-backtracking-search/tests/17-02.cpp`.

Provide `dsa::HuffmanCodec`, a canonical Huffman codec over bytes. Build its code table from a training `std::string` treated as an arbitrary byte sequence. Huffman tree ties are resolved by the least byte in each subtree; canonical codes are then ordered by `(code length, unsigned byte value)`. A one-symbol alphabet uses code `0`. Empty training data has an empty alphabet.

**Public operations:** `explicit HuffmanCodec(std::string_view training)`; `std::string encode(std::string_view bytes) const`, returning an ASCII string of `0`/`1`; `std::string decode(std::string_view bits) const`; and `std::size_t code_length(unsigned char symbol) const`. Encoding a byte absent from the training alphabet throws `std::invalid_argument`; decoding a non-bit, an incomplete final code, or a code not in the table also throws `std::invalid_argument`. Empty data encodes and decodes to an empty string. Copy/move operations preserve the full code table.

Example:
```cpp
dsa::HuffmanCodec codec("AB");
auto bits = codec.encode("BA");       // bits == "10"
auto text = codec.decode(bits);       // text == "BA"
```

<a id="problem-17-03"></a>
## Problem 17-03: Constraint puzzles

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `17-greedy-backtracking-search/psets/17-03.cpp`; cases in `17-greedy-backtracking-search/tests/17-03.json`.  
**Dependency:** `vector`.

Solve either N-queens or standard 9×9 Sudoku. N-queens returns one solution, choosing the lexicographically smallest column sequence in row order. Sudoku returns the lexicographically smallest completed grid in row-major order.

**Input `Q`:** `Q n`, where `1 ≤ n ≤ 14`. **Output:** `NONE` if unsatisfiable; otherwise one line with `n` one-based column numbers, one for each row.

**Input `S`:** `S`, then exactly 9 lines of 9 characters each (`1`–`9` or `.` for blank). **Output:** `NONE` if unsatisfiable; otherwise 9 completed rows of 9 digits. A filled but contradictory grid is unsatisfiable, not malformed. Every row, column, and 3×3 box must contain digits 1–9 exactly once.

Any other mode, malformed line, or out-of-range `n` yields `INVALID\n` and exit status 1. Input after the puzzle is invalid.

Example:
```text
Input                 Output
Q 1                   1
```

<a id="problem-17-04"></a>
## Problem 17-04: Meet in the middle

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `17-greedy-backtracking-search/psets/17-04.cpp`; cases in `17-greedy-backtracking-search/tests/17-04.json`.  
**Dependencies:** `vector`, `intro_sort`.

From `n` signed values, choose a subset with sum at most target `T` and as large as possible. The empty subset is allowed, and `T` is nonnegative, so a feasible subset always exists. Among subsets of equal sum, output the lexicographically smallest increasing list of one-based input indices (the empty list sorts before nonempty lists).

**Input:** `n T` (`0 ≤ n ≤ 40`, `0 ≤ T ≤ 10^12`), followed by `n` values `aᵢ` (`|aᵢ| ≤ 10^12`). No extra tokens. **Output:** best sum; then count and the selected indices in increasing order on the next line. Sums fit signed 64-bit. Malformed input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
3 5                   5
2 3 6                 2 1 2
```

<a id="problem-17-05"></a>
## Problem 17-05: Branch and bound

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `17-greedy-backtracking-search/psets/17-05.cpp`; cases in `17-greedy-backtracking-search/tests/17-05.json`.  
**Dependency:** `priority_queue`.

Solve 0/1 knapsack: each item may be selected at most once; maximise total value subject to total weight at most capacity. Item weights are strictly positive and values nonnegative. For equal maximum values, choose the solution with smaller total weight, then the lexicographically smallest increasing list of item IDs.

**Input:** `n capacity` (`0 ≤ n ≤ 60`, `0 ≤ capacity ≤ 10^12`), followed by `n` pairs `weight value` (`1 ≤ weight ≤ 10^9`, `0 ≤ value ≤ 10^9`). No extra tokens.

**Output:** maximum value and total weight on line 1; on line 2, selected count and increasing one-based item IDs. Total value fits signed 64-bit. Invalid input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
3 5                   7 5
2 3                   2 1 2
3 4
4 5
```

<a id="problem-17-06"></a>
## Problem 17-06: huff compressor

**Problem set:** 17 Greedy, backtracking, search  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `17-greedy-backtracking-search/tools/17-06-huff-compressor/` (`main.cpp`); golden cases: `17-greedy-backtracking-search/tests/17-06.json`.  
**Dependency:** `huffman_codec`, `string`.

The program accepts exactly one argument, `-c` (compress) or `-d` (decompress), reads all stdin bytes, and writes binary output to stdout. No newline is added. Invalid arguments or malformed compressed input write a diagnostic to stderr and exit nonzero; stdout is empty on failure. There is no fixed input-size limit beyond available memory and the format's 64-bit original-length field.

Compressed files use this exact frame: four ASCII bytes `HUF1`; unsigned 64-bit little-endian uncompressed byte count; unsigned 16-bit little-endian symbol count; then that many entries `(symbol byte, unsigned 64-bit little-endian frequency)`, sorted by increasing symbol; then canonical Huffman payload bits, packed most-significant-bit first and zero-padded in the last byte. Canonical order is `(code length, unsigned symbol)`; Huffman-tree ties use least symbol in each subtree. A one-symbol alphabet has code `0`. Empty input has count and symbol count zero and no payload. Decompression verifies frequencies, decoded length, zero padding, and absence of trailing bytes.

Example: compressing the two bytes `41 41` (ASCII `AA`) writes the exact frame bytes shown below; spaces separate hexadecimal bytes:
```text
Input bytes             Output bytes
41 41                   48 55 46 31 02 00 00 00 00 00 00 00 01 00
                        41 02 00 00 00 00 00 00 00 00
```
The final `00` is the single zero payload bit padded to one byte. Decompressing this frame returns `41 41`.
