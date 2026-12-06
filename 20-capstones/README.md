# 20 — Capstones

**Theme:** Capstones

## Problem index

- [20-01 tinydb](#problem-20-01) (TOOL): In-memory key/value database with ordered range queries.
- [20-02 Thompson regex](#problem-20-02) (TOOL): Full-string matching for a constrained regex grammar.
- [20-03 Mini VCS](#problem-20-03) (TOOL): In-memory content-addressed snapshots and history.
- [20-04 Inverted-index search](#problem-20-04) (TOOL): Deterministically ranked indexed text search.
- [20-05 LZ77 plus Huffman](#problem-20-05) (TOOL): LZ77 tokenisation followed by canonical Huffman coding.

## Problem statements

<a id="problem-20-01"></a>
## Problem 20-01: tinydb

**Problem set:** 20 Capstones  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `20-capstones/tools/20-01-tinydb/` (`main.cpp`); golden cases: `20-capstones/tests/20-01.json`.  
**Dependencies:** `btree`, `string`.

Run an in-memory database for the duration of one process. The program accepts no arguments. Read commands line by line; fields are separated by one or more spaces and values are single non-whitespace tokens. Table names match `[A-Za-z][A-Za-z0-9_]{0,31}`. Keys are signed 64-bit decimal integers with an optional leading sign and no thousands separators; values are strings of 1–256 printable non-space ASCII bytes.

Process at most 1,000,000 command lines; table/row counts are bounded by available memory. Commands and responses:

| Command | Behavior and stdout |
|---|---|
| `CREATE table` | Create an empty table; print `OK`. A duplicate name is an error. |
| `INSERT table key value` | Insert or replace the value at key; print `OK`. |
| `GET table key` | Print the value, or `NOT_FOUND`. |
| `DELETE table key` | Delete the key; print `1` if it existed, otherwise `0`. |
| `RANGE table low high` | Inclusive key range; print result count, then one `key value` line per row in increasing key order. `low > high` gives zero rows. |

Unknown tables, duplicate creation, malformed commands, out-of-range values, or extra fields produce a diagnostic on stderr and nonzero exit; the offending line has no response, while responses for earlier lines remain. An empty input is valid and produces empty output. A final line need not have a newline.

Example:
```text
Input                 Output
CREATE items          OK
INSERT items 7 pear   OK
GET items 7           pear
RANGE items 0 9       1
                      7 pear
```

<a id="problem-20-02"></a>
## Problem 20-02: Thompson regex

**Problem set:** 20 Capstones  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `20-capstones/tools/20-02-thompson-regex/` (`main.cpp`); golden cases: `20-capstones/tests/20-02.json`.  
**Dependencies:** `stack`, `vector`, `string`.

The program accepts no arguments. Each input line contains exactly one pattern, a tab byte, then one text string; process each line independently and emit `MATCH` or `NO MATCH` on its corresponding output line. Pattern and text are byte strings of at most 4096 bytes each and may be empty; text cannot contain a tab or newline.

The pattern grammar is concatenation of literals, `.` (any one byte), and postfix `*` (zero or more of the immediately preceding atom). Backslash quotes the next byte, including `.`, `*`, or backslash. There are no groups, alternation, character classes, anchors, or implicit substring matches: the entire text must match. A `*` without a preceding atom, repeated `*`, or trailing backslash is invalid. The text may contain any byte except line separators and tab. Regex matching is byte-based, not Unicode code-point-based.

On the first malformed line, write a diagnostic to stderr, exit nonzero, and write no response for that line; preceding responses remain. Empty stdin is valid. A final line may omit its newline.

Example:
```text
Input (pattern<TAB>text)     Output
a.*c<TAB>abbbc               MATCH
a.*c<TAB>abbd                NO MATCH
```

<a id="problem-20-03"></a>
## Problem 20-03: Mini VCS

**Problem set:** 20 Capstones  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `20-capstones/tools/20-03-mini-vcs/` (`main.cpp`); golden cases: `20-capstones/tests/20-03.json`.  
**Dependencies:** `unordered_map`, `string`.

Implement a process-local content-addressed snapshot store. The program accepts no arguments. Accept at most 100,000 commands, with paths no longer than 4096 UTF-8 bytes, contents no longer than 1 MiB, and commit messages no longer than 4096 UTF-8 bytes. Input commands are tab-separated lines:

- `INIT`
- `PUT<TAB>path<TAB>content`
- `COMMIT<TAB>message`
- `LOG`
- `SHOW<TAB>commit-id`

Paths are relative UTF-8 byte strings with `/` separators; reject empty paths, absolute paths, empty, `.` or `..` path components, tabs, NUL, and line breaks. Content and commit messages may be empty but may not contain tabs, NUL, or line breaks. `PUT` updates the working tree; repeated paths replace. `INIT` may occur exactly once and must precede all other commands. `COMMIT` snapshots the complete working tree and names its current parent (the preceding commit, if any). Committing an unchanged tree is allowed. Each blob ID and commit ID is the lowercase 64-hex SHA-256 digest of its canonical bytes. Blob digest input is the raw content. Commit digest input is the UTF-8 byte sequence `parent-id-or-empty + "\n" + message + "\n"` followed by each path in bytewise ascending order as `path + "\t" + blob-id + "\n"`.

Responses: `INIT` and `PUT` print `OK`; `COMMIT` prints `COMMIT ` followed by its ID; `LOG` prints commits newest-first as `id<TAB>message` (and prints nothing if there are no commits); `SHOW` prints the snapshot's sorted `path<TAB>blob-id<TAB>content` rows, or no rows for an empty snapshot. `SHOW` for an unknown ID prints `NOT_FOUND`. Input errors produce a diagnostic on stderr and nonzero exit; prior responses remain and the failing line has no response. Empty stdin is valid.

Example:
```text
Input                 Output
INIT                  OK
```

<a id="problem-20-04"></a>
## Problem 20-04: Inverted-index search

**Problem set:** 20 Capstones  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `20-capstones/tools/20-04-inverted-index-search/` (`main.cpp`); golden cases: `20-capstones/tests/20-04.json`.  
**Dependencies:** `trie`, `unordered_map`, `priority_queue`.

The program accepts no arguments. Input consists of `D n`, then `n` document lines `id<TAB>text` with exactly one tab separator, then `Q q`, then `q` query lines. Limits are `0 ≤ n ≤ 100000`, `0 ≤ q ≤ 10000`, each document ID is a unique unsigned 32-bit integer, and each text/query is at most 4096 bytes. A final line may omit its newline. Empty text and query are valid; text cannot contain tab or NUL.

Tokenize ASCII letters and digits into maximal tokens, converting `A`–`Z` to lowercase; all other bytes delimit tokens. For each query, remove duplicate query terms. A document matches if it contains at least one query term. Its integer score is the number of distinct query terms present, regardless of term frequency. Sort results by score descending, then document ID ascending. Do not limit the result count.

For each query print `k` followed by `k` `id:score` fields on one line. An empty-token query produces `0`. Malformed counts, duplicate IDs, missing tab separators, invalid lines, or extra input produce a diagnostic on stderr and nonzero exit; stdout is empty on any input-validation failure.

Example:
```text
Input (TAB marks a tab byte)     Output
D 2
1<TAB>Red apple
2<TAB>red red pear
Q 1
red apple                        2 1:2 2:1
```

<a id="problem-20-05"></a>
## Problem 20-05: LZ77 plus Huffman

**Problem set:** 20 Capstones  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `20-capstones/tools/20-05-lz77-plus-huffman/` (`main.cpp`); golden cases: `20-capstones/tests/20-05.json`.  
**Dependencies:** `huffman_codec`, `rolling_hash`, `vector`.

The program accepts no arguments. It reads exactly two text lines: mode `C` (compress) or `D` (decompress), followed by an even-length hexadecimal byte string. The second line may be empty. Hex digits are case-insensitive; output is uppercase hex with no spaces and one trailing newline. Compression interprets the decoded hex bytes as raw data; decompression interprets them as a frame. Raw/uncompressed data is limited to 1 MiB and a compressed frame to 3 MiB. Invalid mode, malformed hex, invalid frame, or exceeded size limit produces a diagnostic on stderr, nonzero exit, and no stdout.

Compression first tokenizes bytes with LZ77. At each position, choose the longest match of length at least 3 among the preceding 4096 bytes; ties choose the smallest distance. Overlapping matches are allowed. If no match of length at least 3 exists, emit a literal. The token stream encodes a literal as byte `00` then its literal byte; a match as byte `01`, unsigned 16-bit little-endian length, then unsigned 16-bit little-endian distance. Thus each token is self-delimiting.

Huffman-code the token-stream bytes using a deterministic Huffman tree (ties use the least byte in each subtree), then canonical codes ordered by `(code length, unsigned symbol)`. A one-symbol alphabet uses code `0`. The binary frame is: ASCII `LZH1`; unsigned 32-bit little-endian original byte length; unsigned 32-bit little-endian token-stream byte length; unsigned 16-bit little-endian number of Huffman symbols; then one `(symbol byte, code-length byte)` entry per symbol, sorted by symbol; then Huffman payload bits packed most-significant-bit first and zero-padded in the final byte. Empty input has no tokens, zero symbols, and no payload. Decompression validates the magic, table, codes, padding, token stream, match distances/lengths, exact decoded lengths, and absence of trailing bytes.

Example (compress empty input):
```text
Input lines        Output
C
                  4C5A483100000000000000000000
```
The frame is 14 bytes: `LZH1`, zero raw length, zero token length, and zero symbol count. Decompressing the hex frame above returns an empty byte string and therefore an empty second output line.
