# DSA Lab

A C++20 practice workspace generated from `CURRICULUM.yaml` (144 problems).

The `dsa` CLI uses Rich for formatted terminal output. Install its Python
dependency once with:

```sh
python -m pip install -r requirements.txt
```

## Commands

```sh
./dsa list
./dsa show 02-02
./dsa check 02-02
./dsa bench 01-01
./dsa bench 01
./dsa bench 02-02
./dsa check 01
./dsa check all --keep-going
```

`dsa check ID` compiles only the selected problem and runs correctness tests.
`dsa check NN` does the same for every problem in chapter `NN`; add
`--keep-going` to continue through all problems after a failure.
`dsa check all` selects every problem. BUILD problems use a C++ test
translation unit in `<NN>-<chapter>/tests/ID.cpp`;
SOLVE problems use the solution at
`<NN>-<chapter>/psets/<ID>.cpp` and golden cases in `<NN>-<chapter>/tests/<ID>.json`; TOOL problems
use `<NN>-<chapter>/tools/ID-name/main.cpp` and golden cases in
`<NN>-<chapter>/tests/ID.json`. A successful
compile with no registered cases is reported as `EMPTY`, never as a test pass.
The runner uses `$CXX` (default `c++`) and C++20. Use `--compiler 'clang++'` to
choose another compiler, or `--no-color` to disable terminal colors. Both
correctness tests and standalone benchmarks compile with `-O2`.
Problem lists, statements, and test progress are formatted with Rich; color is
disabled automatically when output is redirected.

`dsa bench ID` compiles and runs the standalone benchmark at
`<NN>-<chapter>/bench/ID.cpp`. Pass a chapter ID (for example `01`) to run
every benchmark file in that chapter, or `all` to run every available
benchmark. Benchmarks are separate from correctness tests and compare the
custom implementation with a standard-library baseline where applicable.
Results are displayed as a table; they are informational, not pass/fail
performance thresholds.

## Problem contracts

Each chapter README is the authoritative specification for its problems. It
defines what to build, the public interfaces or command behavior, relevant
edge-case rules, and a concrete example. For SOLVE and TOOL problems, JSON
golden cases compare standard output byte-for-byte, including the final
newline. For BUILD problems, the example describes observable behavior to
assert in the C++ test file.

## Adding tests

For BUILD problems, include `test.hpp` and the public headers listed in the
statement, then write named cases:

```cpp
#include "test.hpp"
#include <dsa/02-01-array.hpp>

TEST_CASE("empty array has the requested extent") {
    dsa::array<int, 2> values{};
    REQUIRE_EQ(values.size(), 2);
}
```

`REQUIRE` and `REQUIRE_EQ` stop the current case on failure and print its file
and line. The runner prints a colored PASS/FAIL summary in an interactive
terminal. For SOLVE and TOOL problems, add named JSON cases, for example:

```json
{
  "cases": [
    {"name": "empty input", "input": "", "expected": ""}
  ]
}
```

Golden stdout comparison is byte-for-byte, including newlines. Cases may set
`args` (command-line arguments), `env` (environment overrides),
`expected_exit_code` (an integer or `"nonzero"`), and `stderr_nonempty` to test
error paths. Optional `timeout_seconds` sets a per-case timeout.

## Layout

- `<NN>-<chapter>/README.md`: all descriptions and statements for that chapter.
- `<NN>-<chapter>/psets/`: standalone SOLVE starters.
- `<NN>-<chapter>/tests/`: C++ unit tests and all SOLVE/TOOL stdin/stdout golden cases.
- `<NN>-<chapter>/bench/`: standalone C++ comparative benchmarks.
- `<NN>-<chapter>/tools/`: standalone tool starters.
- `<NN>-<chapter>/lib/dsa/`: public headers for that chapter's data structures and algorithms.
- `harness/`: test macros and `Tracked`, a value type that counts copy/move and
  lifetime operations.
- `scripts/bootstrap.py`: regenerates the initial scaffold from the curriculum.

`./dsa check ID` is the acceptance check for an individual problem: it compiles
the relevant starter and runs its registered tests. A problem with no
registered cases is reported as `EMPTY`, not as a pass. The chapter README
contains any problem-specific requirements; this root README describes only
the shared runner and test workflow.

The `dsa` runner and CMake add every chapter's `lib/` directory to the compiler
include path, so a chapter can include a dependency from another chapter with
its public header path, such as `#include <dsa/01-03-arena_allocator.hpp>`.

## Optional CMake setup

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure
```

This builds and registers each native C++ test in the chapter `tests/`
directories. The `dsa` command remains available for checking individual
problems, including SOLVE and TOOL problems with JSON golden cases. CMake
exports `compile_commands.json` for clangd, and the workspace settings point
the clangd extension to the `build/` directory.
