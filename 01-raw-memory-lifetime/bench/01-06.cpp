#include "benchmark.hpp"
#include <dsa/01-06-unique_ptr.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
volatile std::uintptr_t allocation_address_sink = 0;

struct SmallPayload {
  int value;
  explicit SmallPayload(int value) : value(value) {}
};

struct LargePayload {
  int value;
  std::uint64_t data[15]{};
  explicit LargePayload(int value) : value(value) {}
};

template <typename Factory>
std::uint64_t creation_workload(const std::string& label, std::size_t count,
                                std::size_t rounds, Factory factory) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (std::size_t i = 0; i < count; ++i) {
        auto pointer = factory(static_cast<int>(i));
        allocation_address_sink =
            reinterpret_cast<std::uintptr_t>(pointer.get());
        checksum += static_cast<std::uint64_t>(pointer->value);
      }
    }
  });
  return checksum;
}

template <typename Factory>
std::uint64_t transfer_workload(const std::string& label, std::size_t count,
                                std::size_t rounds, std::size_t rotations,
                                Factory factory) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, count * rounds * (rotations + 1), [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      using Pointer = decltype(factory(0));
      std::vector<Pointer> owners;
      owners.reserve(count);
      for (std::size_t i = 0; i < count; ++i) {
        owners.push_back(factory(static_cast<int>(i)));
      }
      for (std::size_t i = 0; i < rotations; ++i) {
        std::rotate(owners.begin(), owners.begin() + 1, owners.end());
      }
      for (const auto& owner : owners) {
        checksum += static_cast<std::uint64_t>(owner->value);
      }
    }
  });
  return checksum;
}
} // namespace

int main() {
  auto custom_small = [](int value) {
    return dsa::make_unique<SmallPayload>(value);
  };
  auto standard_small = [](int value) {
    return std::make_unique<SmallPayload>(value);
  };
  auto custom_large = [](int value) {
    return dsa::make_unique<LargePayload>(value);
  };
  auto standard_large = [](int value) {
    return std::make_unique<LargePayload>(value);
  };
  bool matches = true;

  auto custom = creation_workload("dsa::unique_ptr; small objects", 32'768,
                                  4, custom_small);
  auto standard = creation_workload("std::unique_ptr; small objects", 32'768,
                                    4, standard_small);
  matches &= dsa_harness::check_equal("small object construction/destruction",
                                      custom, standard);

  custom = creation_workload("dsa::unique_ptr; large objects", 8'192, 8,
                            custom_large);
  standard = creation_workload("std::unique_ptr; large objects", 8'192, 8,
                               standard_large);
  matches &= dsa_harness::check_equal("large object construction/destruction",
                                      custom, standard);

  custom = transfer_workload("dsa::unique_ptr; repeated owner rotation", 4'096,
                             8, 8, custom_small);
  standard = transfer_workload("std::unique_ptr; repeated owner rotation",
                               4'096, 8, 8, standard_small);
  matches &= dsa_harness::check_equal("owner transfer sequence", custom,
                                      standard);
  return matches ? 0 : 1;
}
