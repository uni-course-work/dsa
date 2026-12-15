#include "benchmark.hpp"
#include <dsa/01-01-raw_buffer.hpp>
#include <dsa/01-02-uninitialized_algorithms.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace {
template <typename Construct, typename Destroy>
std::uint64_t measure_range(const std::string& label, std::size_t count,
                            std::size_t rounds, int *destination,
                            Construct construct, Destroy destroy) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      int *end = construct(destination);
      checksum += static_cast<std::uint64_t>(destination[0]);
      checksum += static_cast<std::uint64_t>(destination[count / 2]);
      checksum += static_cast<std::uint64_t>(destination[count - 1]);
      destroy(destination, end);
    }
  });
  return checksum;
}

bool compare_algorithms(std::size_t count, std::size_t rounds) {
  std::vector<int> source(count);
  for (std::size_t i = 0; i < count; ++i) {
    source[i] = static_cast<int>((i * 37) % 10'007);
  }
  dsa::raw_buffer<int> storage(count);

  const auto custom_copy = measure_range(
      "dsa::uninitialized_copy; n=" + std::to_string(count), count, rounds,
      storage.data(),
      [&](int *out) { return dsa::uninitialized_copy(source.begin(), source.end(), out); },
      [](int *first, int *last) { dsa::destroy(first, last); });
  const auto standard_copy = measure_range(
      "std::uninitialized_copy; n=" + std::to_string(count), count, rounds,
      storage.data(),
      [&](int *out) { return std::uninitialized_copy(source.begin(), source.end(), out); },
      [](int *first, int *last) { std::destroy(first, last); });

  const int fill_value = -17;
  const auto custom_fill = measure_range(
      "dsa::uninitialized_fill; n=" + std::to_string(count), count, rounds,
      storage.data(),
      [&](int *out) {
        dsa::uninitialized_fill(out, out + count, fill_value);
        return out + count;
      },
      [](int *first, int *last) { dsa::destroy(first, last); });
  const auto standard_fill = measure_range(
      "std::uninitialized_fill; n=" + std::to_string(count), count, rounds,
      storage.data(),
      [&](int *out) {
        std::uninitialized_fill(out, out + count, fill_value);
        return out + count;
      },
      [](int *first, int *last) { std::destroy(first, last); });

  bool matches = dsa_harness::check_equal(
      "copy checksums; n=" + std::to_string(count), custom_copy, standard_copy);
  matches &= dsa_harness::check_equal(
      "fill checksums; n=" + std::to_string(count), custom_fill, standard_fill);
  return matches;
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_algorithms(64, 2'000);
  matches &= compare_algorithms(4'096, 100);
  return matches ? 0 : 1;
}
