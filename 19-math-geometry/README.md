# 19 — Math and geometry

**Theme:** Algorithms

## Problem index

- [19-01 Segmented sieve](#problem-19-01) (BUILD): Enumerate primes in a bounded inclusive interval.
- [19-02 Modular toolkit](#problem-19-02) (BUILD): Normalised modular arithmetic and inverses.
- [19-03 Matrix exponentiation](#problem-19-03) (BUILD): Binary exponentiation of modular square matrices.
- [19-04 Geometry pair](#problem-19-04) (SOLVE): Canonical convex hull and closest pair.
- [19-05 bigcalc](#problem-19-05) (TOOL): Exact decimal big-integer arithmetic CLI.

## Problem statements

<a id="problem-19-01"></a>
## Problem 19-01: Segmented sieve

**Problem set:** 19 Math and geometry  
**Kind:** BUILD · **Difficulty:** 4/5  
**Public header:** `19-math-geometry/lib/dsa/19-01-segmented_sieve.hpp`.  
**Dependency:** `vector`; tests: `19-math-geometry/tests/19-01.cpp`.

Provide `dsa::segmented_sieve(std::uint64_t low, std::uint64_t high)`, returning all primes in the inclusive interval in increasing order as `std::vector<std::uint64_t>`. The accepted range is `0 ≤ low ≤ high ≤ 10^12` and `high-low ≤ 1,000,000`. Values below 2 are not prime; `[0,1]` returns an empty vector. Invalid or oversized intervals throw `std::invalid_argument`. Use no more than `O(high-low+√high)` storage.

Example:
```cpp
auto primes = dsa::segmented_sieve(8, 13);
// primes == {11, 13}
```

<a id="problem-19-02"></a>
## Problem 19-02: Modular toolkit

**Problem set:** 19 Math and geometry  
**Kind:** BUILD · **Difficulty:** 4/5  
**Public headers:** `19-math-geometry/lib/dsa/19-02-modint.hpp`, `19-math-geometry/lib/dsa/19-02-modular_inverse.hpp`.  
**Dependencies:** none; tests: `19-math-geometry/tests/19-02.cpp`.

Provide `template<std::uint32_t Mod> class dsa::ModInt` and `dsa::modular_inverse`. `Mod` is a compile-time constant in `[2,1,000,000,007]`. Constructing from a signed 64-bit integer normalises into `[0,Mod)`. Support `+`, `-`, `*`, equality, `value()`, and `pow(std::uint64_t)`; every operation returns the same modulus type. Products are evaluated wide enough to avoid overflow. `inverse()` returns the multiplicative inverse and throws `std::domain_error` when the value is not coprime to `Mod`.

`std::optional<std::uint32_t> dsa::modular_inverse(std::int64_t value, std::uint32_t modulus)` returns the least nonnegative inverse when one exists, otherwise `std::nullopt`; modulus outside `[2,1,000,000,007]` throws `std::invalid_argument`. Negative values are normalised before calculation.

Example:
```cpp
dsa::ModInt<7> a(-2);
auto b = a * dsa::ModInt<7>(3);
// a.value() == 5, b.value() == 1, a.inverse().value() == 3
auto inv = dsa::modular_inverse(6, 9);
// inv == std::nullopt
```

<a id="problem-19-03"></a>
## Problem 19-03: Matrix exponentiation

**Problem set:** 19 Math and geometry  
**Kind:** BUILD · **Difficulty:** 4/5  
**Public header:** `19-math-geometry/lib/dsa/19-03-matrix_power.hpp`.  
**Dependencies:** `vector`, `modint`; tests: `19-math-geometry/tests/19-03.cpp`.

Provide `dsa::matrix_power<Mod>(matrix, exponent)` for `std::vector<std::vector<dsa::ModInt<Mod>>>`. The matrix must be nonempty and square with dimension at most 256; otherwise throw `std::invalid_argument`. Exponent is `std::uint64_t`. Return `A^exponent` using the identity matrix for exponent zero. Modular multiplication inherits `ModInt`'s exact reduction, so no intermediate overflow is exposed.

Example:
```cpp
using M = dsa::ModInt<1000000007>;
std::vector<std::vector<M>> fib{{0, 1}, {1, 1}};
auto cube = dsa::matrix_power(fib, 3);
// cube == {{1, 2}, {2, 3}} modulo 1000000007
```

<a id="problem-19-04"></a>
## Problem 19-04: Geometry pair

**Problem set:** 19 Math and geometry  
**Kind:** SOLVE · **Difficulty:** 5/5  
**Files:** `19-math-geometry/psets/19-04.cpp`; cases in `19-math-geometry/tests/19-04.json`.  
**Dependencies:** `intro_sort`, `vector`.

For a set of planar integer points, report the canonical convex hull and the closest pair. Duplicate points count as distinct input points for the pair distance, but are deduplicated for the hull.

**Input:** `n` (`1 ≤ n ≤ 200000`), then `n` pairs `x y` (`-10^9 ≤ x,y ≤ 10^9`). No extra tokens.

**Output:** hull size `h`, then `h` coordinate lines. The hull is counterclockwise, begins at the lexicographically smallest `(x,y)`, and excludes collinear points strictly between hull vertices; for an all-collinear set it consists of the two extremes, or one point if unique. Then output the minimum squared Euclidean distance, followed by the two endpoint coordinates on separate lines. Endpoints are ordered lexicographically. If multiple pairs attain the minimum, choose the lexicographically smallest ordered coordinate pair; identical coordinates are allowed when duplicate input points exist. For `n=1`, print `NONE` instead of distance and endpoints. Squared distances fit signed 64-bit. Invalid input yields `INVALID\n` and exit status 1.

Example:
```text
Input                 Output
3                     2
0 0                   0 0
2 0                   2 0
1 0                   1
                      0 0
                      1 0
```
The hull is the two endpoints; the closest pair is `(0,0)` and `(1,0)`.

<a id="problem-19-05"></a>
## Problem 19-05: bigcalc

**Problem set:** 19 Math and geometry  
**Kind:** TOOL · **Difficulty:** 5/5  
**Tool directory:** `19-math-geometry/tools/19-05-bigcalc/` (`main.cpp`); golden cases: `19-math-geometry/tests/19-05.json`.  
**Dependencies:** `vector`, `string`, `matrix_power`.

The program takes no command-line arguments. Process stdin as zero or more newline-terminated commands, one per line: `ADD a b`, `MUL a b`, or `DIVMOD a b`. Each operand is a signed base-10 integer with optional leading `+`/`-` and 1–10000 digits; leading zeroes are allowed. A blank line, missing operand, unknown operation, invalid digit, or extra field is malformed. Division by zero is malformed. A malformed command writes a diagnostic to stderr, exits nonzero, and produces no stdout (validate all input before emitting results).

Emit exactly one result per input command. `ADD` and `MUL` print the canonical signed decimal result (zero is `0`, never `-0`). `DIVMOD` prints `quotient remainder`; quotient truncates toward zero and remainder has the dividend's sign, with `|remainder| < |divisor|`. No commands produces empty output.

Example:
```text
Input                 Output
ADD -12 7             -5
DIVMOD -17 5          -3 -2
```
