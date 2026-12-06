# 03 — Linked lists

**Theme:** Linear structures

Paths below are relative to `03-linked-lists/`.

## Problem index

- [03-01 Forward list](#problem-03-01) (BUILD): Singly linked sequence and node operations.
- [03-02 Doubly linked list](#problem-03-02) (BUILD): Stable iterators, splice, merge, and sort.
- [03-03 Intrusive list](#problem-03-03) (BUILD): Non-owning list with safe hooks.
- [03-04 Cycle inspector](#problem-03-04) (SOLVE): Describe a linked chain's cycle.
- [03-05 Group reversal](#problem-03-05) (SOLVE): Reverse complete groups.
- [03-06 Polynomial ledger](#problem-03-06) (SOLVE): Add and normalise sparse polynomials.
- [03-07 Josephus scheduler](#problem-03-07) (SOLVE): Circular elimination order.
- [03-08 tail clone](#problem-03-08) (TOOL): Tail-like line and byte modes.

BUILD components are in namespace `dsa`; indices are zero-based. Container allocation failures throw `std::bad_alloc`; unrepresentable sizes throw `std::length_error`. SOLVE inputs are whitespace-delimited decimal integers unless stated otherwise. Malformed input means nonzero exit, a diagnostic on stderr, and no stdout.

## Problem statements

<a id="problem-03-01"></a>
## Problem 03-01: Forward list

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::forward_list<T,Allocator>` in `lib/dsa/03-01-forward_list.hpp`. Provide `before_begin`, `begin/end`, const iterators, `empty`, `size`, `front`, `push_front`, `emplace_front`, `pop_front`, `insert_after`, `emplace_after`, `erase_after`, `clear`, and `reverse`. Iterators are forward iterators; insertion preserves existing iterators and references, erasure invalidates only erased elements. `before_begin` is a valid predecessor but not dereferenceable. `front`/`pop_front` on empty and operations with foreign/end predecessors are precondition violations. Erasing after the last element returns `end()` and changes nothing. Copy is deep; move transfers nodes. Dependencies: `dsa_allocator`. Tests: `tests/03-01.cpp`.

**Example**
```cpp
dsa::forward_list<int> xs;
xs.push_front(2); xs.push_front(1);
xs.insert_after(xs.begin(), 7);
std::cout << xs.front() << ' ' << xs.size(); // 1 3
```

<a id="problem-03-02"></a>
## Problem 03-02: Doubly linked list

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::list<T,Allocator>` in `lib/dsa/03-02-list.hpp` with default, initializer-list, copy, and move construction; bidirectional iterators; `begin/end`, `size`, `empty`, `front/back`, front/back insertion and removal, `insert`, `erase`, `clear`, `reverse`, `splice`, `merge`, and stable `sort(compare)`. Single-element splice transfers the node before the destination position; whole-list splice transfers all source nodes. Self-splice is a no-op if the position is the element or its immediate successor; other valid self-splices reposition the node. Merge requires both lists already sorted by the same strict weak ordering and leaves the source empty; equal elements from the destination precede equal source elements. Sort preserves the relative order of equivalent elements. Iterators/references to transferred nodes remain valid and now refer to the destination; erased elements alone are invalidated. Empty front/back/pop and invalid/foreign positions are precondition violations. Dependencies: `dsa_allocator`. Tests: `tests/03-02.cpp`.

**Example**
```cpp
dsa::list<int> xs{3, 1, 2};
xs.sort();
std::cout << xs.front() << ' ' << xs.back() << ' ' << xs.size(); // 1 3 3
```

<a id="problem-03-03"></a>
## Problem 03-03: Intrusive list

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `template<class T, auto HookMember> class dsa::intrusive_list` in `lib/dsa/03-03-intrusive_list.hpp`, where `HookMember` is a pointer to a `dsa::list_hook` member of `T`. `dsa::list_hook` contains previous/next links and a linked flag. The list stores no `T` objects and never allocates, constructs, or destroys them. Provide `empty`, `size`, `front/back`, bidirectional iterators, `push_front`, `push_back`, `erase`, and `clear`; callers may link a given hook into at most one list at a time. Inserting an already-linked object, erasing a nonmember, or destroying an object while linked violates a documented precondition; `try_push_front/back` returns false and leaves the object/list unchanged for an already-linked hook. `clear` unlinks all hooks without destroying values. List destruction also unlinks all hooks. No copy; move transfers the links and updates sentinel ownership. Tests: `tests/03-03.cpp`.

**Example**
```cpp
struct Item { dsa::list_hook hook; int value; };
Item a{{}, 11};
dsa::intrusive_list<Item, &Item::hook> xs;
xs.push_back(a);
std::cout << xs.front().value << ' ' << xs.size(); // 11 1
```

<a id="problem-03-04"></a>
## Problem 03-04: Cycle inspector

**Kind:** SOLVE · **Difficulty:** 3/5

### Input and output

Input is `n link`, where `0<=n<=200000`; the chain consists of nodes numbered `0..n-1`, each node `i<n-1` points to `i+1`, and the last node points to `link`. `link==-1` means null; otherwise `0<=link<n`. For `n==0`, only `link==-1` is valid. Detect the cycle using constant auxiliary space.

Print `NO\n` if acyclic. Otherwise print `YES entry length\n`, where `entry` is the first node reached in the cycle and `length` is the number of distinct cycle nodes. Input must contain exactly two integers; malformed or extra-token input is an error.

**Example**
```text
input: 5 2
output: YES 2 3
```

**Files:** `psets/03-04.cpp`; golden cases `tests/03-04.json`; dependency: `forward_list`.

<a id="problem-03-05"></a>
## Problem 03-05: Group reversal

**Kind:** SOLVE · **Difficulty:** 4/5

### Input and output

Input: `n k` followed by `n` signed 32-bit integers; `0<=n<=200000`, `1<=k<=n+1` (for `n==0`, any positive `k<=200001`). Reverse each complete group of `k` values, in place conceptually; a final group shorter than `k` remains in original order. Values and duplicates are preserved.

Print the resulting `n` integers in one space-separated line followed by newline; for `n==0`, print a blank line. No leading/trailing spaces. Missing values, out-of-range values, invalid `k`, or extra tokens are errors.

**Example**
```text
input:
7 3
1 2 3 4 5 6 7
output:
3 2 1 6 5 4 7
```

**Files:** `psets/03-05.cpp`; golden cases `tests/03-05.json`; dependency: `forward_list`.

<a id="problem-03-06"></a>
## Problem 03-06: Polynomial ledger

**Kind:** SOLVE · **Difficulty:** 4/5

### Input and output

Input: `n m`, then `n` pairs `coefficient exponent` for polynomial A and `m` pairs for B. `0<=n,m<=200000`; coefficients are signed 64-bit integers; exponents are integers in `[0,10^9]`. Terms may be in any order and exponents may repeat. Add the polynomials, combine equal exponents, and omit zero coefficients. Combined coefficients must fit signed 64-bit or the input is rejected.

Print the number `t` of nonzero terms, newline, then `t` lines `coefficient exponent` in strictly decreasing exponent order. The zero polynomial is `0\n`. Malformed, truncated, out-of-range, overflowed, or extra-token input is an error.

**Example**
```text
input:
3 2
2 3
4 0
-2 3
5 1
-1 0
output:
2
5 1
3 0
```

**Files:** `psets/03-06.cpp`; golden cases `tests/03-06.json`; dependency: `list`.

<a id="problem-03-07"></a>
## Problem 03-07: Josephus scheduler

**Kind:** SOLVE · **Difficulty:** 3/5

### Input and output

Input: `n k`; `1<=n<=200000`, `1<=k<=10^18`. Participants are numbered `1..n`. Counting starts at participant 1; count the current participant as 1, eliminate every kth living participant, and resume counting at the next living participant. Print the `n` eliminated participant IDs in order, with the final survivor last, as one space-separated line and newline. No trailing spaces. Malformed, out-of-range, or extra-token input is an error.

**Example**
```text
input: 5 2
output: 2 4 1 5 3
```

**Files:** `psets/03-07.cpp`; golden cases `tests/03-07.json`; dependency: `list`.

<a id="problem-03-08"></a>
## Problem 03-08: tail clone

**Kind:** TOOL · **Difficulty:** 4/5

### Command contract

Implement executable `tail` in `tools/03-08-tail-clone/`. Supported forms are `tail [-n N | -c N] [FILE]`; default is `-n 10`. `N` is a nonnegative decimal integer at most `10^9`. At most one option and one file are accepted; `-` or no file reads stdin. `-n` writes the last N newline-delimited records, preserving every input byte and line terminator exactly (a final unterminated record is still a line); N=0 writes nothing. `-c` writes the final N bytes verbatim. Empty input and N=0 produce empty output. A file-open/read error, malformed/unknown/repeated option, missing numeric argument, negative/overflowed N, or multiple file operands exits nonzero and diagnoses stderr; stdout must remain empty for argument errors. Input/output are binary-safe; no status text is printed.

**Example**
```text
command: tail -n 2
stdin:   red\nblue\ngreen\n
stdout:  blue\ngreen\n
```

**Files:** `tools/03-08-tail-clone/main.cpp`; golden cases `tests/03-08.json`; dependencies: `ring_buffer`, `string`. This contract supersedes any inferred option behavior; document it in the tool README as well.
