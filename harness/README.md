# Test harness

Tests live alongside the code they exercise:

- Library component tests: `NN-name/tests/ID.cpp` (`TEST_CASE`, `REQUIRE`, `REQUIRE_EQ`).
- SOLVE golden cases: `NN-name/tests/ID.json`.
- TOOL golden cases: `NN-name/tests/ID.json`.

Each JSON case has a descriptive `name`, an `input` string, and an `expected` output string. Output is compared byte-for-byte. Run one problem with `./dsa check ID`; no registered correctness cases report as `EMPTY`.

## Randomized differential tests

`benchmark.hpp` provides a seeded random source and operation replay helpers
for reproducible correctness tests. Use a fixed seed so a failure can be
reproduced.

```cpp
#include "test.hpp"
#include "benchmark.hpp"
#include <algorithm>
#include <dsa/03-02-list.hpp>
#include <list>

struct Operation {
    bool push_back;
    int value;
};

TEST_CASE("list agrees with std::list on random appends") {
    dsa_harness::Random random(12345);
    const auto operations = dsa_harness::make_operations<Operation>(
        1000, random, [](dsa_harness::Random& rng) {
            return Operation{true, rng.integer(-1000, 1000)};
        });

    dsa::List<int> actual;
    std::list<int> expected;
    dsa_harness::replay_and_compare(
        operations, actual, expected,
        [](auto& container, const Operation& op) { container.push_back(op.value); },
        [](const auto& lhs, const auto& rhs) {
            return lhs.size() == rhs.size() && std::equal(lhs.begin(), lhs.end(), rhs.begin());
        });
}
```

Replace `dsa::List<int>` with your container type. The operation and comparison
callbacks must match the API under test. The
comparison callback can check any relevant observable state, including return
values if they are recorded while applying operations.

## Standalone benchmarks

Put one standalone C++ benchmark program per problem in
`NN-name/bench/ID.cpp`. Run an individual file with `./dsa bench ID`, a whole
chapter with `./dsa bench NN`, or every available benchmark with
`./dsa bench all`. `dsa check` runs correctness tests only.

Use `dsa_harness::benchmark` for timing rows. Prepare matching workloads and
fresh containers for each implementation, include several meaningful sizes
or operation mixes, and compare checksums/results outside the timed region.
Benchmarks are exploratory: the runner does not impose performance thresholds.
For example:

```cpp
#include "benchmark.hpp"
#include <dsa/02-02-vector.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    constexpr std::size_t count = 10'000;
    constexpr std::size_t rounds = 5;
    std::uint64_t custom_sum = 0;
    std::uint64_t standard_sum = 0;

    dsa_harness::benchmark("dsa::vector; append", count * rounds, [&] {
        for (std::size_t round = 0; round < rounds; ++round) {
            dsa::vector<int> values;
            for (std::size_t i = 0; i < count; ++i) values.push_back(i);
            for (int value : values) custom_sum += value;
        }
    });
    dsa_harness::benchmark("std::vector; append", count * rounds, [&] {
        for (std::size_t round = 0; round < rounds; ++round) {
            std::vector<int> values;
            for (std::size_t i = 0; i < count; ++i) values.push_back(i);
            for (int value : values) standard_sum += value;
        }
    });

    return dsa_harness::check_equal("append workload", custom_sum, standard_sum)
               ? 0
               : 1;
}
```

Benchmark files emit machine-readable timing rows; `dsa` pairs matching custom
and STL workloads in one table with operation counts, elapsed times, and a
relative speed indicator. Successful equality checks stay quiet; mismatches
fail the benchmark. Results are not a substitute for controlled benchmarking:
compare the same workload, keep unrelated setup out of the timed callable, and
account for compiler, build mode, machine load, and allocator behavior when
interpreting results.
