# 04 — Stacks, queues, deques

**Theme:** Linear structures

Paths below are relative to `04-stacks-queues-deques/`.

## Problem index

- [04-01 Block-map deque](#problem-04-01) (BUILD): Random-access double-ended sequence.
- [04-02 Stack and queue adapters](#problem-04-02) (BUILD): Constrained-container adapters.
- [04-03 Queue variants](#problem-04-03) (BUILD): Two-stack and bounded queues.
- [04-04 Bracket verifier](#problem-04-04) (SOLVE): Find the first delimiter error.
- [04-05 Infix to postfix](#problem-04-05) (SOLVE): Tokenise and convert expressions.
- [04-06 Next greater element](#problem-04-06) (SOLVE): Nearest strictly greater value to the right.
- [04-07 Window and histogram](#problem-04-07) (SOLVE): Window maxima and histogram area.
- [04-08 calc REPL](#problem-04-08) (TOOL): Line-oriented integer calculator.

BUILD components are in namespace `dsa`; indices are zero-based. Container sizes are `std::size_t`; unrepresentable capacity throws `std::length_error`, allocation failure throws `std::bad_alloc`. SOLVE malformed input is rejected with a nonzero exit and stderr diagnostic; no stdout is produced.

## Problem statements

<a id="problem-04-01"></a>
## Problem 04-01: Block-map deque

**Kind:** BUILD · **Difficulty:** 5/5

### Contract

Implement `dsa::deque<T,Allocator>` in `lib/dsa/04-01-deque.hpp`, using a growable block map rather than one contiguous allocation. Provide `size`, `empty`, `front/back`, random-access iterators, `operator[]`, checked `at`, `push_front/back`, `emplace_front/back`, `pop_front/back`, `insert`, `erase`, `clear`, and copy/move semantics. Indexed access and iterator arithmetic are O(1); end insertion/removal is amortized O(1); middle insertion/erase may be O(n). `at` throws `out_of_range`; empty front/back/pop and invalid positions are precondition violations. Inserting/erasing at an end invalidates iterators but preserves references to other elements; middle operations may invalidate all iterators/references. Dependencies: `dsa_allocator`. Tests: `tests/04-01.cpp`.

**Example**
```cpp
dsa::deque<int> d;
d.push_back(2); d.push_front(1); d.push_back(3);
std::cout << d[1] << ' ' << d.size(); // 2 3
```

<a id="problem-04-02"></a>
## Problem 04-02: Stack and queue adapters

**Kind:** BUILD · **Difficulty:** 3/5

### Contract

Implement `dsa::stack<T,Container=dsa::deque<T>>` and `dsa::queue<T,Container=dsa::deque<T>>` in `lib/dsa/04-02-stack.hpp` and `04-02-queue.hpp`. Stack requires `back`, `push_back`, and `pop_back`; queue additionally requires `front` and uses `pop_front`. Both expose `empty`, `size`, `top` (stack), `front/back` (queue), `push`, `emplace`, `pop`, and `swap`; queue exposes both ends. Adapters do not expose iterators or arbitrary element access. `pop` returns void; access/pop on empty are precondition violations. Container type is customizable and operations preserve its value/exception behavior. Dependencies: `deque`. Tests: `tests/04-02.cpp`.

**Example**
```cpp
dsa::stack<int> s;
s.push(3); s.push(8);
std::cout << s.top() << ' ' << s.size(); // 8 2
```

<a id="problem-04-03"></a>
## Problem 04-03: Queue variants

**Kind:** BUILD · **Difficulty:** 4/5

### Contract

Implement `dsa::two_stack_queue<T>` and `dsa::circular_queue<T>` in `lib/dsa/04-03-two_stack_queue.hpp` and `04-03-circular_queue.hpp`. Both provide `size`, `empty`, `front`, `back`, `try_pop(T&)`, and `clear`. The unbounded two-stack queue additionally provides `push` and `emplace`; these always append if construction succeeds. The bounded circular queue takes fixed capacity in its constructor and provides `try_push(value)`/`try_emplace(args...)`; these return false and leave the queue unchanged when full, never overwriting an element. `try_pop` returns false and leaves its output unchanged when empty; otherwise removes the front value, writes it to the output, and returns true. Empty `front/back` are precondition violations. The two-stack queue is FIFO with amortized O(1) push/pop. Capacity zero is valid and permanently full. Dependencies: `stack`, `ring_buffer`. Tests: `tests/04-03.cpp`.

**Example**
```cpp
dsa::two_stack_queue<int> q;
q.push(4); q.push(9);
int x = 0; q.try_pop(x);
std::cout << x << ' ' << q.front(); // 4 9
```

<a id="problem-04-04"></a>
## Problem 04-04: Bracket verifier

**Kind:** SOLVE · **Difficulty:** 2/5

### Input and output

Read all stdin as one byte sequence, up to 1,000,000 bytes. Only `()[]{}` are delimiters; all other bytes are ignored, including whitespace and quotes (there is no string/comment syntax). Positions are zero-based byte offsets. For an unexpected closer or mismatched closer, report that closer's position. If the input ends with openers, report the position of the most recently unmatched opener. Otherwise valid.

Print exactly `OK\n`, or `ERROR position UNEXPECTED\n`, `ERROR position MISMATCH\n`, or `ERROR position UNCLOSED\n`, using the corresponding first error rule above. Extra bytes are input, not malformed. Read failure is an error.

**Example**
```text
input:  {[()]}
output: OK
```

**Files:** `psets/04-04.cpp`; golden cases `tests/04-04.json`; dependencies: `stack`, `string`.

<a id="problem-04-05"></a>
## Problem 04-05: Infix to postfix

**Kind:** SOLVE · **Difficulty:** 4/5

### Input and output

Read exactly one expression line, at most 1,000,000 bytes; trailing newline is optional. Tokens are decimal nonnegative integer literals (`0` or no leading zero), identifiers `[A-Za-z_][A-Za-z0-9_]*`, parentheses, binary `+ - * / % ^`, and unary `+ -`; ASCII spaces/tabs may separate tokens but are not required. No implicit multiplication. Precedence (low to high): binary `+ -`, `* / %`, unary `u+ u-`, then `^`; exponentiation is right-associative, other binary operators left-associative. Unary operators are right-associative. Emit each operand/operator token separated by one ASCII space; unary operators are `u+` and `u-`. An empty line, missing operand/operator, adjacent operands, mismatched parentheses, or any other character is invalid.

Print one postfix line and newline. Malformed input exits nonzero, diagnoses stderr, and prints no stdout. No numeric evaluation is performed, so literals have no value bound beyond the line-size limit.

**Example**
```text
input: a + b * (c - 2)
output: a b c 2 - * +
```

**Files:** `psets/04-05.cpp`; golden cases `tests/04-05.json`; dependencies: `stack`, `queue`.

<a id="problem-04-06"></a>
## Problem 04-06: Next greater element

**Kind:** SOLVE · **Difficulty:** 3/5

### Input and output

Input: `n` followed by `n` signed 64-bit integers; `0<=n<=200000`. For each position, find the nearest position strictly to its right whose value is greater. Print the 0-based index of that position, or `-1` if none exists, one space-separated line with newline; `n==0` prints a blank line. Equal values are not greater. Values and duplicates are unrestricted within signed 64-bit; no arithmetic on values is needed.

Malformed, truncated, out-of-range, or extra-token input is an error.

**Example**
```text
input:
5
2 1 2 4 3
output:
3 2 3 -1 -1
```

**Files:** `psets/04-06.cpp`; golden cases `tests/04-06.json`; dependencies: `vector`, `stack`.

<a id="problem-04-07"></a>
## Problem 04-07: Window and histogram

**Kind:** SOLVE · **Difficulty:** 5/5

### Input and output

Input starts with query count `q` (`0<=q<=100000`). Each query is one of:
```
W n k v0 ... v(n-1)
H n h0 ... h(n-1)
```
For `W`, `1<=n<=200000`, `1<=k<=n`, and each signed 64-bit value is unrestricted. Print the maximum of each contiguous window of length `k`, one line of `n-k+1` space-separated values. For `H`, `0<=n<=200000`, heights satisfy `0<=hi<=10^9`; print the largest axis-aligned rectangle area in the histogram (width is a count of adjacent bars), or 0 for no bars. Area uses unsigned 64-bit and is at most `2*10^14`. Each query produces exactly one output line; q=0 yields empty output. Malformed/truncated/out-of-range/extra-token input is an error.

**Example**
```text
input:
2
W 5 3 1 3 -1 -3 5
H 4 2 1 5 6
output:
3 3 5
10
```

**Files:** `psets/04-07.cpp`; golden cases `tests/04-07.json`; dependencies: `deque`, `stack`.

<a id="problem-04-08"></a>
## Problem 04-08: calc REPL

**Kind:** TOOL · **Difficulty:** 4/5

### Command contract

Implement `calc` in `tools/04-08-calc-repl/`. It accepts no command-line options. Read stdin one expression per line until EOF; a line containing only spaces/tabs is ignored, and `:quit` (with optional surrounding spaces/tabs) exits successfully without reading later lines. Each nonempty expression may contain signed decimal integer literals, parentheses, unary `+/-`, and binary `+ - * / %`; no identifiers or exponent operator. Multiplication/division/modulo precede addition/subtraction; binary operators are left-associative and unary signs bind most tightly. Values and every intermediate result must fit signed 64-bit; division truncates toward zero, remainder follows C++ signed remainder, division by zero and `INT64_MIN/-1` are errors.

For each successful expression print its decimal result and newline. On the first malformed expression, overflow, or arithmetic error, stop, return nonzero, write an error with the 1-based line number to stderr, and do not print a result for that line; previously printed results remain. Invalid arguments are diagnosed on stderr with nonzero exit and no stdout. No prompts or banners.

**Example**
```text
stdin: 2 + 3 * 4\n(8 - 2) / 3\n
stdout: 14\n2\n
```

**Files:** `tools/04-08-calc-repl/main.cpp`; golden cases `tests/04-08.json`; dependencies: `stack`, `queue`, `string`.
