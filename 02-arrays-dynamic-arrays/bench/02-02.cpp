#include "benchmark.hpp"
#include <dsa/02-02-vector.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {
template <typename Vector>
std::uint64_t append_workload(const std::string& label, std::size_t count,
                              std::size_t rounds, bool reserve_first) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      Vector values;
      if (reserve_first) {
        values.reserve(count);
      }
      for (std::size_t i = 0; i < count; ++i) {
        values.push_back(static_cast<int>((i + round) % 10'007));
      }
      for (std::size_t i = 0; i < count; i += 17) {
        checksum += static_cast<std::uint64_t>(values[i]);
      }
    }
  });
  return checksum;
}

struct Operation {
  enum class Kind { push_back, insert, erase } kind;
  std::size_t index;
  int value;
};

std::vector<Operation> make_mixed_operations(std::size_t count,
                                             std::size_t initial_size) {
  dsa_harness::Random random(0x0202A11u);
  std::vector<Operation> operations;
  operations.reserve(count);
  std::size_t size = initial_size;
  for (std::size_t i = 0; i < count; ++i) {
    unsigned choice = random.integer(0u, 2u);
    if (size < 2 || choice == 0) {
      operations.push_back(
          {Operation::Kind::push_back, size, random.integer(-10'000, 10'000)});
      ++size;
    } else if (choice == 1) {
      const auto index = random.index(size + 1);
      operations.push_back(
          {Operation::Kind::insert, index, random.integer(-10'000, 10'000)});
      ++size;
    } else {
      const auto index = random.index(size);
      operations.push_back({Operation::Kind::erase, index, 0});
      --size;
    }
  }
  return operations;
}

template <typename Vector>
std::uint64_t mixed_workload(const std::string& label,
                             const std::vector<Operation>& operations,
                             std::size_t initial_size, std::size_t rounds) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, operations.size() * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      Vector values;
      for (std::size_t i = 0; i < initial_size; ++i) {
        values.push_back(static_cast<int>(i));
      }
      for (const auto& operation : operations) {
        switch (operation.kind) {
        case Operation::Kind::push_back:
          values.push_back(operation.value);
          break;
        case Operation::Kind::insert:
          values.insert(values.begin() + operation.index, operation.value);
          break;
        case Operation::Kind::erase:
          values.erase(values.begin() + operation.index);
          break;
        }
      }
      for (std::size_t i = 0; i < values.size(); ++i) {
        checksum = checksum * 33 +
                   static_cast<std::uint64_t>(values[i]);
      }
    }
  });
  return checksum;
}
} // namespace

int main() {
  using Custom = dsa::vector<int>;
  using Standard = std::vector<int>;
  bool matches = true;

  for (const auto& [count, rounds] :
       {std::pair<std::size_t, std::size_t>{256, 1'000},
        {50'000, 8}}) {
    const std::string size_label = "n=" + std::to_string(count);
    const auto custom = append_workload<Custom>(
        "dsa::vector; growing append " + size_label, count, rounds, false);
    const auto standard = append_workload<Standard>(
        "std::vector; growing append " + size_label, count, rounds, false);
    matches &= dsa_harness::check_equal("growing append " + size_label, custom,
                                        standard);
  }

  const auto operations = make_mixed_operations(2'000, 256);
  const auto custom =
      mixed_workload<Custom>("dsa::vector; mixed insert/erase", operations, 256, 5);
  const auto standard = mixed_workload<Standard>(
      "std::vector; mixed insert/erase", operations, 256, 5);
  matches &= dsa_harness::check_equal("mixed insert/erase replay", custom,
                                      standard);
  return matches ? 0 : 1;
}
