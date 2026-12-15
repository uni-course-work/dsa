#pragma once

#include <exception>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace dsa_test {
struct Case {
    std::string name;
    std::function<void()> run;
};

inline std::vector<Case>& cases() {
    static std::vector<Case> value;
    return value;
}

struct Register {
    Register(std::string name, std::function<void()> run) {
        cases().push_back({std::move(name), std::move(run)});
    }
};

inline int run_all() {
    if (cases().empty()) {
        std::cout << "No tests registered. Add TEST_CASE entries to this file.\n";
        return 0;
    }
    int failures = 0;
    bool color = false;
#if defined(__unix__) || defined(__APPLE__)
    color = ::isatty(STDOUT_FILENO) && std::getenv("NO_COLOR") == nullptr;
#endif
    for (const auto& test : cases()) {
        std::cout << "RUN\t" << test.name << '\n' << std::flush;
        try {
            test.run();
            std::cout << (color ? "\033[32mPASS\033[0m\t" : "PASS\t")
                      << test.name << '\n' << std::flush;
        } catch (const std::exception& error) {
            ++failures;
            std::cout << (color ? "\033[31mFAIL\033[0m\t" : "FAIL\t")
                      << test.name << "\n      " << error.what() << '\n'
                      << std::flush;
        } catch (...) {
            ++failures;
            std::cout << (color ? "\033[31mFAIL\033[0m\t" : "FAIL\t")
                      << test.name << "\n      unknown exception\n"
                      << std::flush;
        }
    }
    std::cout << "SUMMARY\t" << (cases().size() - failures) << " passed, "
              << failures << " failed, " << cases().size() << " total\n"
              << std::flush;
    return failures == 0 ? 0 : 1;
}

inline void require(bool condition, const char* expression, const char* file, int line) {
    if (condition) return;
    std::ostringstream message;
    message << file << ':' << line << ": requirement failed: " << expression;
    throw std::runtime_error(message.str());
}
}  // namespace dsa_test

#define DSA_TEST_JOIN_INNER(a, b) a##b
#define DSA_TEST_JOIN(a, b) DSA_TEST_JOIN_INNER(a, b)
#define TEST_CASE(description)                                                \
    static void DSA_TEST_JOIN(dsa_test_case_, __LINE__)();                    \
    static ::dsa_test::Register DSA_TEST_JOIN(dsa_test_reg_, __LINE__)(       \
        description, DSA_TEST_JOIN(dsa_test_case_, __LINE__));                \
    static void DSA_TEST_JOIN(dsa_test_case_, __LINE__)()
#define REQUIRE(expression) \
    ::dsa_test::require(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
#define REQUIRE_EQ(actual, expected) REQUIRE((actual) == (expected))
int main() { return ::dsa_test::run_all(); }
