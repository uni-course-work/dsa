#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dsa_harness {

// A small seeded random source. Keeping the seed in a test makes a failing
// randomized workload reproducible.
class Random {
public:
    explicit Random(std::uint32_t seed = 0xD5A2024u) : engine_(seed) {}

    template <class Integer>
    Integer integer(Integer low, Integer high) {
        return std::uniform_int_distribution<Integer>(low, high)(engine_);
    }

    // Returns an index in [0, size). Throws for an empty range.
    std::size_t index(std::size_t size) {
        if (size == 0) throw std::invalid_argument("cannot choose an index in an empty range");
        return integer<std::size_t>(0, size - 1);
    }

    template <class Iterator>
    void shuffle(Iterator first, Iterator last) {
        std::shuffle(first, last, engine_);
    }

private:
    std::mt19937 engine_;
};

// Build one operation stream and replay the exact same operations against two
// containers. `apply(container, operation)` performs one operation, while
// `equivalent(actual, expected)` checks their observable state.
template <class Operations, class Actual, class Expected, class Apply, class Equivalent>
void replay_and_compare(const Operations& operations, Actual& actual, Expected& expected,
                        Apply apply, Equivalent equivalent) {
    std::size_t step = 0;
    for (const auto& operation : operations) {
        apply(actual, operation);
        apply(expected, operation);
        if (!equivalent(actual, expected)) {
            std::ostringstream message;
            message << "containers differ after randomized operation " << step;
            throw std::runtime_error(message.str());
        }
        ++step;
    }
}

template <class Operation, class Factory>
std::vector<Operation> make_operations(std::size_t count, Random& random, Factory make_one) {
    std::vector<Operation> operations;
    operations.reserve(count);
    for (std::size_t i = 0; i < count; ++i) operations.push_back(make_one(random));
    return operations;
}

struct Timing {
    std::size_t operations;
    std::chrono::steady_clock::duration elapsed;

    double nanoseconds_per_operation() const {
        if (operations == 0) return 0.0;
        return std::chrono::duration<double, std::nano>(elapsed).count() /
               static_cast<double>(operations);
    }
};

// Times a callable and prints a compact result row. Keep data generation and
// container setup outside the callable when measuring only the operations.
template <class Function>
Timing benchmark(const std::string& label, std::size_t operation_count, Function&& function) {
    const auto start = std::chrono::steady_clock::now();
    std::forward<Function>(function)();
    const auto elapsed = std::chrono::steady_clock::now() - start;

    const Timing result{operation_count, elapsed};
    const auto milliseconds = std::chrono::duration<double, std::milli>(elapsed).count();
    std::cout << "BENCH\t" << label << '\t' << operation_count << '\t'
              << std::fixed << std::setprecision(6) << milliseconds << '\t'
              << std::setprecision(1) << result.nanoseconds_per_operation()
              << '\n';
    return result;
}

template <class Actual, class Expected>
bool check_equal(std::string_view label, const Actual& actual,
                 const Expected& expected) {
    if (actual != expected) {
        std::cout << "CHECK_FAIL\t" << label << '\n';
        return false;
    }
    return true;
}

}  // namespace dsa_harness
