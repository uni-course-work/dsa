#include "benchmark.hpp"
#include <dsa/02-06-string.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <tuple>

namespace {
template <typename String>
std::uint64_t string_workload(const std::string& label, std::size_t length,
                              std::size_t rounds, bool reserve_first) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, length * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      String value;
      if (reserve_first) {
        value.reserve(length);
      }
      for (std::size_t i = 0; i < length; ++i) {
        value.push_back(static_cast<char>('a' + ((i + round) % 26)));
      }
      value.append(std::string_view("::tail"));
      for (std::size_t i = 0; i < value.size(); i += 7) {
        checksum = checksum * 33 +
                   static_cast<unsigned char>(value[i]);
      }
      checksum += static_cast<unsigned char>(value.data()[value.size()]);
    }
  });
  return checksum;
}

template <typename String>
std::uint64_t append_workload(const std::string& label, std::size_t chunk_count,
                              std::size_t rounds) {
  constexpr std::string_view chunk = "small append chunk/";
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, chunk.size() * chunk_count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      String value;
      for (std::size_t i = 0; i < chunk_count; ++i) {
        value.append(chunk);
      }
      checksum += value.size();
      checksum += static_cast<unsigned char>(value.back());
      checksum += static_cast<unsigned char>(value.data()[value.size()]);
    }
  });
  return checksum;
}
} // namespace

int main() {
  using Custom = dsa::string;
  using Standard = std::string;
  bool matches = true;

  for (const auto& [length, rounds, scenario] :
       {std::tuple<std::size_t, std::size_t, const char *>{15, 20'000,
                                                         "SSO lower boundary"},
        {23, 20'000, "SSO upper boundary"},
        {24, 20'000, "first heap-sized length"},
        {4'096, 100, "long string growth"}}) {
    const std::string suffix =
        std::string(scenario) + "; length=" + std::to_string(length);
    const auto custom_growing =
        string_workload<Custom>("dsa::string; " + suffix, length, rounds, false);
    const auto standard_growing =
        string_workload<Standard>("std::string; " + suffix, length, rounds, false);
    matches &= dsa_harness::check_equal(suffix + " growing checksum",
                                        custom_growing, standard_growing);

    if (length >= 24) {
      const auto custom_reserved = string_workload<Custom>(
          "dsa::string; reserved " + suffix, length, rounds, true);
      const auto standard_reserved = string_workload<Standard>(
          "std::string; reserved " + suffix, length, rounds, true);
      matches &= dsa_harness::check_equal(suffix + " reserved checksum",
                                          custom_reserved, standard_reserved);
    }
  }

  const auto custom_append =
      append_workload<Custom>("dsa::string; repeated chunk append", 256, 200);
  const auto standard_append =
      append_workload<Standard>("std::string; repeated chunk append", 256, 200);
  matches &= dsa_harness::check_equal("repeated chunk append checksum",
                                      custom_append, standard_append);
  return matches ? 0 : 1;
}
