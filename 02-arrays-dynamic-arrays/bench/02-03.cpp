#include "benchmark.hpp"
#include <dsa/02-03-small_vector.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <tuple>
#include <vector>

namespace {
template <typename Vector>
std::uint64_t append_workload(const std::string& label, std::size_t count,
                              std::size_t rounds) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      Vector values;
      for (std::size_t i = 0; i < count; ++i) {
        values.push_back(static_cast<int>((i + round) % 10'007));
      }
      for (std::size_t i = 0; i < count; i += 11) {
        checksum += static_cast<std::uint64_t>(values[i]);
      }
    }
  });
  return checksum;
}
} // namespace

int main() {
  using Custom = dsa::small_vector<int, 16>;
  using Standard = std::vector<int>;
  bool matches = true;

  for (const auto& [count, rounds, scenario] :
       {std::tuple<std::size_t, std::size_t, const char *>{8, 50'000,
                                                         "inline resident"},
        {128, 5'000, "spill and grow"},
        {20'000, 20, "large workload"}}) {
    const std::string suffix =
        std::string(scenario) + "; n=" + std::to_string(count);
    const auto custom = append_workload<Custom>(
        "dsa::small_vector; " + suffix, count, rounds);
    const auto standard =
        append_workload<Standard>("std::vector; " + suffix, count, rounds);
    matches &= dsa_harness::check_equal(suffix + " checksum", custom,
                                        standard);
  }
  return matches ? 0 : 1;
}
