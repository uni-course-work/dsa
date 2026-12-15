#include "benchmark.hpp"
#include <dsa/01-05-dsa_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace {
template <typename Allocator>
std::uint64_t vector_workload(const std::string& label, std::size_t count,
                              std::size_t rounds, bool reserve_first) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      std::vector<int, Allocator> values;
      if (reserve_first) {
        values.reserve(count);
      }
      for (std::size_t i = 0; i < count; ++i) {
        values.push_back(static_cast<int>((i + round) % 10'007));
      }
      for (std::size_t i = 0; i < count; i += 13) {
        checksum += static_cast<std::uint64_t>(values[i]);
      }
    }
  });
  return checksum;
}

template <typename Allocator>
std::uint64_t list_workload(const std::string& label, std::size_t count,
                            std::size_t rounds) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      std::list<int, Allocator> values;
      for (std::size_t i = 0; i < count; ++i) {
        values.push_back(static_cast<int>((i + round) % 997));
      }
      for (int value : values) {
        checksum += static_cast<std::uint64_t>(value);
      }
    }
  });
  return checksum;
}
} // namespace

int main() {
  using DsaAlloc = dsa::dsa_allocator<int>;
  using StdAlloc = std::allocator<int>;
  bool matches = true;

  for (const auto& [count, rounds] :
       {std::pair<std::size_t, std::size_t>{256, 1'000},
        {50'000, 8}}) {
    const std::string size_label = "n=" + std::to_string(count);
    auto custom = vector_workload<DsaAlloc>(
        "std::vector<dsa_allocator>; reserved " + size_label, count, rounds,
        true);
    auto standard = vector_workload<StdAlloc>(
        "std::vector<std::allocator>; reserved " + size_label, count, rounds,
        true);
    matches &= dsa_harness::check_equal("reserved vector " + size_label,
                                        custom, standard);

    custom = vector_workload<DsaAlloc>(
        "std::vector<dsa_allocator>; growing " + size_label, count, rounds,
        false);
    standard = vector_workload<StdAlloc>(
        "std::vector<std::allocator>; growing " + size_label, count, rounds,
        false);
    matches &= dsa_harness::check_equal("growing vector " + size_label,
                                        custom, standard);
  }

  const auto custom_list =
      list_workload<DsaAlloc>("std::list<dsa_allocator>; node churn", 4'096, 8);
  const auto standard_list =
      list_workload<StdAlloc>("std::list<std::allocator>; node churn", 4'096, 8);
  matches &= dsa_harness::check_equal("list node churn", custom_list,
                                      standard_list);
  return matches ? 0 : 1;
}
