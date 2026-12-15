#include "benchmark.hpp"
#include <dsa/01-04-pool_allocator.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <numeric>
#include <string>
#include <vector>

namespace {
bool compare_pool_workload(const std::string& scenario, std::size_t block_size,
                           std::size_t alignment, std::size_t count,
                           std::size_t rounds,
                           const std::vector<std::size_t>& free_order) {
  dsa::pool_allocator pool(block_size, alignment, count);
  std::pmr::pool_options options;
  options.max_blocks_per_chunk = count;
  options.largest_required_pool_block = block_size;
  std::pmr::unsynchronized_pool_resource standard_pool(options);
  std::vector<void *> custom_slots(count);
  std::vector<void *> standard_slots(count);
  std::uint64_t custom_checksum = 0;
  std::uint64_t standard_checksum = 0;
  const std::size_t operation_count = rounds * count * 2;

  dsa_harness::benchmark("dsa::pool_allocator; " + scenario, operation_count,
                         [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (std::size_t i = 0; i < count; ++i) {
        custom_slots[i] = pool.allocate();
        static_cast<unsigned char *>(custom_slots[i])[0] =
            static_cast<unsigned char>((i + round) % 251);
        custom_checksum +=
            static_cast<unsigned char *>(custom_slots[i])[0];
      }
      for (std::size_t index : free_order) {
        pool.deallocate(custom_slots[index]);
      }
    }
  });

  dsa_harness::benchmark("std::pmr::unsynchronized_pool_resource; " + scenario,
                         operation_count, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (std::size_t i = 0; i < count; ++i) {
        standard_slots[i] = standard_pool.allocate(block_size, alignment);
        static_cast<unsigned char *>(standard_slots[i])[0] =
            static_cast<unsigned char>((i + round) % 251);
        standard_checksum +=
            static_cast<unsigned char *>(standard_slots[i])[0];
      }
      for (std::size_t index : free_order) {
        standard_pool.deallocate(standard_slots[index], block_size, alignment);
      }
    }
  });

  return dsa_harness::check_equal(scenario + " allocation checksums",
                                  custom_checksum, standard_checksum);
}

std::vector<std::size_t> order(std::size_t count, bool reverse,
                               std::uint32_t seed) {
  std::vector<std::size_t> indices(count);
  std::iota(indices.begin(), indices.end(), 0);
  if (reverse) {
    std::reverse(indices.begin(), indices.end());
  } else if (seed != 0) {
    dsa_harness::Random random(seed);
    random.shuffle(indices.begin(), indices.end());
  }
  return indices;
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_pool_workload("small blocks, forward release", 16, 8, 64,
                                   100, order(64, false, 0));
  matches &= compare_pool_workload("large blocks, reverse release", 64, 16,
                                   256, 12, order(256, true, 0));
  matches &= compare_pool_workload("mixed release order", 32, 16, 128, 40,
                                   order(128, false, 0xC0FFEE));
  return matches ? 0 : 1;
}
