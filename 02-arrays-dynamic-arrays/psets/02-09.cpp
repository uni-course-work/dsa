// Window constraints — see README.md for the problem statement.
#include "dsa/02-02-vector.hpp"
#include "input-helpers.cpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>

int main() {
  try {
    std::size_t n = dsa::parse_size_t(dsa::next_token(std::cin));
    std::int64_t limit = dsa::parse_int64_t(dsa::next_token(std::cin));
    if (n > 200'000 || limit < 0 || limit > 1'000'000'000'000'000'000LL) {
      std::cerr << "n or limit out of allowed range\n";
      return 1;
    }
    dsa::vector<std::int64_t> nums;
    nums.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
      std::int64_t val = dsa::parse_int64_t(dsa::next_token(std::cin));
      if (val < 0 || val > 1'000'000'000) {
        std::cerr << "value out of range";
        return 1;
      }
      nums.push_back(val);
    }
    std::string extra;
    if (std::cin >> extra) {
      std::cerr << "trailing tokens\n";
      return 1;
    }
    std::size_t left = 0;
    std::size_t best_len = 0;
    std::int64_t cur_sum = 0;
    std::int64_t best_l = -1;
    std::int64_t best_r = -1;
    for (std::size_t right = 0; right < n; ++right) {
      cur_sum += nums[right];
      while (cur_sum > limit && left <= right) {
        cur_sum -= nums[left];
        ++left;
      }
      std::size_t len = right - left + 1;
      if (len > best_len) {
        best_l = static_cast<std::size_t>(left);
        best_r = static_cast<std::size_t>(right);
        best_len = len;
      }
    }
    std::cout << best_len << " " << best_l << " " << best_r << '\n';
  } catch (std::exception &err) {
    std::cerr << err.what() << '\n';
    return 1;
  }
  return 0;
}
