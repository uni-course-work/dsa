# Test harness

Tests live alongside the code they exercise:

- Library component tests: `NN-name/tests/ID.cpp` (`TEST_CASE`, `REQUIRE`, `REQUIRE_EQ`).
- SOLVE golden cases: `NN-name/tests/ID.json`.
- TOOL golden cases: `NN-name/tests/ID.json`.

Each JSON case has a descriptive `name`, an `input` string, and an `expected` output string. Output is compared byte-for-byte. Run one problem with `./dsa check ID`; no registered correctness or benchmark cases report as `EMPTY`.

## Randomized comparisons and timings

Include `benchmark.hpp` in a component test when you want reproducible random
operations, a differential check against an STL container, or a quick timing
summary. Use a fixed seed so a failure can be reproduced; print or change the
seed when exploring a different workload.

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

For timings, register a `BENCHMARK_CASE` alongside correctness tests.
`./dsa check ID` runs both kinds of cases; `./dsa bench ID` runs just
benchmarks. Prepare one operation stream and fresh containers before each
measurement so both implementations receive identical work:

```cpp
BENCHMARK_CASE("append workload: custom list vs std::list") {
    dsa_harness::Random random(12345);
    const auto operations = dsa_harness::make_operations<Operation>(
        1000, random, [](dsa_harness::Random& rng) {
            return Operation{true, rng.integer(-1000, 1000)};
        });

    dsa::List<int> actual;
    std::list<int> expected;
    dsa_harness::benchmark("custom list", operations.size(), [&] {
        for (const auto& op : operations) actual.push_back(op.value);
    });
    dsa_harness::benchmark("std::list", operations.size(), [&] {
        for (const auto& op : operations) expected.push_back(op.value);
    });
}
```

`benchmark` reports elapsed milliseconds and nanoseconds per operation. These
quick timings are for local comparisons, not a substitute for a controlled
benchmark: choose a workload that reflects the operation mix you care about,
and keep setup and validation outside the timed callable.
