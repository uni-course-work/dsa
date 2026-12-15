#include "benchmark.hpp"
#include <dsa/02-05-span.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <string>

namespace {
template <typename Span, typename Workload>
std::uint64_t measure(const std::string& label, std::size_t operations,
                      Span view, std::size_t rounds, Workload workload) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, operations * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      checksum += workload(view);
    }
  });
  return checksum;
}

template <typename Span>
std::uint64_t sequential_sum(Span view) {
  std::uint64_t sum = 0;
  for (auto value : view) {
    sum += static_cast<std::uint64_t>(value);
  }
  return sum;
}

template <typename Span>
std::uint64_t strided_sum(Span view) {
  std::uint64_t sum = 0;
  for (std::size_t i = 0; i < view.size(); i += 13) {
    sum += static_cast<std::uint64_t>(view[i]);
  }
  return sum;
}

template <typename Span>
std::uint64_t window_sum(Span view) {
  std::uint64_t sum = 0;
  for (std::size_t offset = 0; offset + 256 <= view.size(); offset += 257) {
    for (int value : view.subspan(offset, 256)) {
      sum += static_cast<std::uint64_t>(value);
    }
  }
  return sum;
}
} // namespace

int main() {
  constexpr std::size_t count = 100'000;
  dsa::vector<int> values;
  values.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    values.push_back(static_cast<int>(i % 10'007));
  }

  dsa::span<int> custom(values);
  std::span<int> standard(values.data(), values.size());
  bool matches = true;

  const auto custom_sequential =
      measure("dsa::span; sequential traversal", count, custom, 50,
              sequential_sum<dsa::span<int>>);
  const auto standard_sequential =
      measure("std::span; sequential traversal", count, standard, 50,
              sequential_sum<std::span<int>>);
  matches &= dsa_harness::check_equal("sequential traversal", custom_sequential,
                                      standard_sequential);

  const auto custom_strided =
      measure("dsa::span; stride-13 indexing", (count + 12) / 13, custom, 200,
              strided_sum<dsa::span<int>>);
  const auto standard_strided =
      measure("std::span; stride-13 indexing", (count + 12) / 13, standard,
              200, strided_sum<std::span<int>>);
  matches &= dsa_harness::check_equal("stride-13 indexing", custom_strided,
                                      standard_strided);

  const auto custom_windows =
      measure("dsa::span; repeated 256-element subspans", count, custom, 50,
              window_sum<dsa::span<int>>);
  const auto standard_windows =
      measure("std::span; repeated 256-element subspans", count, standard, 50,
              window_sum<std::span<int>>);
  matches &= dsa_harness::check_equal("subspan traversal", custom_windows,
                                      standard_windows);
  return matches ? 0 : 1;
}
