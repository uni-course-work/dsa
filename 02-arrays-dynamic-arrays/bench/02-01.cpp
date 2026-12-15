#include "benchmark.hpp"
#include <dsa/02-01-array.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>

namespace {
template <typename Array>
std::uint64_t access_workload(const std::string& label, const Array& values,
                              std::size_t rounds, std::size_t stride) {
  const std::size_t operations =
      ((values.size() + stride - 1) / stride) * rounds;
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, operations, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (std::size_t i = 0; i < values.size(); i += stride) {
        checksum = checksum * 31 + static_cast<std::uint64_t>(values[i]);
      }
    }
  });
  return checksum;
}

template <std::size_t N>
bool compare_size() {
  dsa::array<int, N> custom{};
  std::array<int, N> standard{};
  for (std::size_t i = 0; i < N; ++i) {
    custom[i] = standard[i] = static_cast<int>((i * 17) % 10'007);
  }

  bool matches = true;
  auto custom_sum = access_workload(
      "dsa::array; sequential access n=" + std::to_string(N), custom, 200, 1);
  auto standard_sum = access_workload(
      "std::array; sequential access n=" + std::to_string(N), standard, 200,
      1);
  matches &= dsa_harness::check_equal("sequential access n=" + std::to_string(N),
                                      custom_sum, standard_sum);

  custom_sum = access_workload(
      "dsa::array; stride-7 access n=" + std::to_string(N), custom, 1'000, 7);
  standard_sum = access_workload(
      "std::array; stride-7 access n=" + std::to_string(N), standard, 1'000, 7);
  matches &= dsa_harness::check_equal("stride-7 access n=" + std::to_string(N),
                                      custom_sum, standard_sum);
  return matches;
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_size<16>();
  matches &= compare_size<4'096>();
  return matches ? 0 : 1;
}
