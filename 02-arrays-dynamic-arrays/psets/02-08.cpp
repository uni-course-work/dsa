// Range totals — see 02-08.md for the problem statement.
#include "dsa/02-02-vector.hpp"
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <istream>
#include <stdexcept>
#include <string>

namespace dsa {
std::string next_token(std::istream &in) {
  std::string tok;
  if (!(in >> tok)) {
    throw std::invalid_argument("unexpected end of input");
  }
  return tok;
}
std::size_t parse_size_t(std::string_view tok) {
  if (tok.empty()) {
    throw std::invalid_argument("empty unsigned token");
  }
  std::size_t value = 0;
  auto [ptr, ec] = std::from_chars(tok.data(), tok.data() + tok.size(), value);
  if (ec != std::errc{} || ptr != tok.data() + tok.size()) {
    throw std::invalid_argument("invalid unsigned integer token");
  }
  return value;
}
std::int64_t parse_int64_t(std::string_view tok) {
  if (tok.empty()) {
    throw std::invalid_argument("empty signed token");
  }
  std::int64_t value = 0;
  auto [ptr, ec] = std::from_chars(tok.data(), tok.data() + tok.size(), value);
  if (ec != std::errc{} || ptr != tok.data() + tok.size()) {
    throw std::invalid_argument("invalid signed integer token");
  }
  return value;
}
std::int64_t checked_add(std::int64_t a, std::int64_t b) {
  std::int64_t result = 0;
  if (__builtin_add_overflow(a, b, &result)) {
    throw std::overflow_error("signed 64-bit integer overflow");
  }
  return result;
}
} // namespace dsa
int main() {
  try {
    std::size_t n = dsa::parse_size_t(dsa::next_token(std::cin));
    std::size_t q = dsa::parse_size_t(dsa::next_token(std::cin));
    if (q > 200'000 || n > 200'000 || (n == 0 && q != 0)) {
      std::cerr << "q or n out of allowed range\n";
      return 1;
    }
    dsa::vector<std::int64_t> nums;
    nums.reserve(n);
    dsa::vector<std::int64_t> results;
    results.reserve(q);
    for (std::size_t i = 0; i < n; ++i) {
      std::int64_t val = dsa::parse_int64_t(dsa::next_token(std::cin));
      if (val < -1'000'000'000 || val > 1'000'000'000) {
        std::cerr << "value out of range";
        return 1;
      }
      nums.push_back(val);
    }
    for (std::size_t j = 0; j < q; ++j) {
      std::string command = dsa::next_token(std::cin);
      if (command == "ADD") {
        std::size_t l = dsa::parse_size_t(dsa::next_token(std::cin));
        std::size_t r = dsa::parse_size_t(dsa::next_token(std::cin));
        if (l > r || r >= n) {
          std::cerr << "invalid range l must be <= r\n";
          return 1;
        }
        long long delta = dsa::parse_int64_t(dsa::next_token(std::cin));
        if (delta < -1'000'000'000 || delta > 1'000'000'000) {
          std::cerr << "delta value out of allowed range\n";
          return 1;
        }
        for (std::size_t i = l; i <= r; ++i) {
          nums[i] = dsa::checked_add(nums[i], delta);
        }
      } else if (command == "SUM") {
        std::size_t l = dsa::parse_size_t(dsa::next_token(std::cin));
        std::size_t r = dsa::parse_size_t(dsa::next_token(std::cin));
        if (l > r || r >= n) {
          std::cerr << "invalid range l must be <= r\n";
          return 1;
        }
        long long sum = 0;
        for (std::size_t i = l; i <= r; ++i) {
          sum = (dsa::checked_add(nums[i], sum));
        }
        results.push_back(sum);
      } else {
        std::cerr << "unkown command " << command;
        return 1;
      }
    }
    std::string extra;
    if (std::cin >> extra) {
      std::cerr << "trailing tokens\n";
      return 1;
    }
    for (auto x : results) {
      std::cout << x << '\n';
    }
  } catch (std::exception &err) {
    std::cerr << err.what() << '\n';
    return 1;
  }
}
