# 00 — Orientation

**Theme:** Foundations

This chapter introduces the three ways a problem in this workspace can ask you
to work: inspect a local toolchain (TOOL), implement a small input/output
program (SOLVE), and build a command-line utility that demonstrates C++ value
semantics (TOOL).

## Problem index

- [00-01 Toolchain doctor](#problem-00-01) (TOOL): Probe whether the selected compiler can compile a C++20 program and print a stable one-line report.
- [00-02 First check](#problem-00-02) (SOLVE): Implement `add` and a program that reads two signed integers and prints their sum.
- [00-03 Tracked swap lab](#problem-00-03) (TOOL): Swap two `Tracked` values with `std::swap` and report the resulting values and copy/move operation counts.

## Problem statements

<a id="problem-00-01"></a>
## Problem 00-01: Toolchain doctor

**Kind:** TOOL · **Difficulty:** 1/5

### Goal

Create `toolchain-report`, a command-line check that answers one question:
can the selected local C++ compiler compile and link a minimal program using
the C++20 language mode?

### Usage and behavior

```text
toolchain-report
```

The program takes no arguments and reads no standard input. It uses the
compiler named by the `CXX` environment variable, or `c++` when `CXX` is
unset or empty. It compiles and links a minimal C++20 probe in a temporary
location, then removes the temporary files.

It always prints exactly one line to standard output:

- `C++20: available` when the probe succeeds.
- `C++20: unavailable` when the compiler runs but rejects the probe.

Both probe results exit with status 0; they are valid reports, not program
errors.
The report deliberately omits compiler version and machine-specific paths, so
the output format is reproducible. A missing or unlaunchable compiler is an
operational error: print a diagnostic to standard error and exit nonzero.
Unexpected arguments are also errors; they must not be silently ignored.

For example, on a machine whose selected compiler supports C++20:

```text
$ toolchain-report
C++20: available
```

### Files

- Implement `main.cpp` in `00-orientation/tools/00-01-toolchain-doctor/`.
- Add stdin/stdout golden cases in `00-orientation/tests/00-01.json`.

<a id="problem-00-02"></a>
## Problem 00-02: First check

**Kind:** SOLVE · **Difficulty:** 1/5

### Goal

Write a standalone C++20 program in `00-orientation/psets/00-02.cpp`. Define
this function in that file:

```cpp
std::int64_t add(std::int64_t left, std::int64_t right);
```

The function returns the mathematical sum of its arguments. The input
guarantees that this sum is representable as a signed 64-bit integer.

### Input and output

Input consists of exactly two base-10 signed 64-bit integers, separated by
whitespace. A final newline is optional; no other tokens are allowed.

Print the sum as a base-10 integer followed by one newline. For example:

```text
Input:
19 23

Output:
42
```

For `-8 3`, print `-5`. For `0 0`, print `0`.

If the input does not contain exactly two valid integers, exit nonzero, write
an explanation to standard error, and write no answer to standard output.

### Files

- Starter program: `00-orientation/psets/00-02.cpp`.
- Add stdin/stdout golden cases in `00-orientation/tests/00-02.json`.

<a id="problem-00-03"></a>
## Problem 00-03: Tracked swap lab

**Kind:** TOOL · **Difficulty:** 2/5

### Goal

Create `tracked-playground` in
`00-orientation/tools/00-03-tracked-swap-lab/main.cpp`. It demonstrates the
operations used by `std::swap` on the harness type `dsa_test::Tracked`, whose
copy/move counters are defined in `harness/tracked.hpp`.

### Input and behavior

The program reads exactly two signed 32-bit decimal integers from standard
input, separated by whitespace. This exercise assumes `int` is 32-bit, as on
the target C++20 toolchains. It constructs `first` and `second` from those
values, resets the counters, and calls `std::swap(first, second)` exactly
once. No other `Tracked` copies or moves may occur between resetting the
counters and reading them for the report. Extra tokens or malformed input are
errors: exit nonzero, explain the error on standard error, and print no report.

### Output

Print these six lines, in this order, with decimal values and a final newline:

```text
first=<value after swap>
second=<value after swap>
copy-constructions=<count>
move-constructions=<count>
copy-assignments=<count>
move-assignments=<count>
```

For input `7 42`, the required output is:

```text
first=42
second=7
copy-constructions=0
move-constructions=1
copy-assignments=0
move-assignments=2
```

The counts are sampled immediately after the swap. They exclude the initial
construction of the two values and destruction at program exit.

### Files

- Implement `main.cpp` in `00-orientation/tools/00-03-tracked-swap-lab/`.
- Include `harness/tracked.hpp` and use `dsa_test::Tracked`; do not replace it
  with a locally defined counter type.
- Add stdin/stdout golden cases in `00-orientation/tests/00-03.json`.
