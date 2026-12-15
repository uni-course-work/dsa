#include "benchmark.hpp"
#include <dsa/02-04-ring_buffer.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Operation {
  unsigned kind;
  int value;
};

std::vector<Operation> make_operations(std::size_t count,
                                       std::uint32_t seed) {
  dsa_harness::Random random(seed);
  return dsa_harness::make_operations<Operation>(
      count, random, [](dsa_harness::Random& rng) {
        return Operation{rng.integer(0u, 3u), rng.integer(-10'000, 10'000)};
      });
}

std::uint64_t hash_values(const dsa::ring_buffer<int>& queue) {
  std::uint64_t checksum = queue.size();
  for (std::size_t i = 0; i < queue.size(); ++i) {
    checksum = checksum * 33 + static_cast<std::uint64_t>(queue.at(i));
  }
  return checksum;
}

std::uint64_t hash_values(const std::deque<int>& queue) {
  std::uint64_t checksum = queue.size();
  for (int value : queue) {
    checksum = checksum * 33 + static_cast<std::uint64_t>(value);
  }
  return checksum;
}

std::uint64_t run_ring(std::size_t capacity,
                       const std::vector<Operation>& operations) {
  dsa::ring_buffer<int> queue(capacity);
  for (const auto& operation : operations) {
    const bool has_space = queue.size() < capacity;
    const bool has_items = !queue.empty();
    switch (operation.kind) {
    case 0:
      if (queue.try_push_back(operation.value) != has_space) {
        throw std::runtime_error("ring_buffer push_back result mismatch");
      }
      break;
    case 1:
      if (queue.try_push_front(operation.value) != has_space) {
        throw std::runtime_error("ring_buffer push_front result mismatch");
      }
      break;
    case 2:
      if (queue.pop_front() != has_items) {
        throw std::runtime_error("ring_buffer pop_front result mismatch");
      }
      break;
    default:
      if (queue.pop_back() != has_items) {
        throw std::runtime_error("ring_buffer pop_back result mismatch");
      }
      break;
    }
  }
  return hash_values(queue);
}

std::uint64_t run_deque(std::size_t capacity,
                        const std::vector<Operation>& operations) {
  std::deque<int> queue;
  for (const auto& operation : operations) {
    const bool has_space = queue.size() < capacity;
    const bool has_items = !queue.empty();
    switch (operation.kind) {
    case 0:
      if (has_space) queue.push_back(operation.value);
      break;
    case 1:
      if (has_space) queue.push_front(operation.value);
      break;
    case 2:
      if (has_items) queue.pop_front();
      break;
    default:
      if (has_items) queue.pop_back();
      break;
    }
  }
  return hash_values(queue);
}

bool compare_workload(const std::string& scenario, std::size_t capacity,
                      const std::vector<Operation>& operations,
                      std::size_t rounds) {
  std::uint64_t custom_checksum = 0;
  std::uint64_t standard_checksum = 0;
  dsa_harness::benchmark("dsa::ring_buffer; " + scenario,
                         operations.size() * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      custom_checksum += run_ring(capacity, operations);
    }
  });
  dsa_harness::benchmark("std::deque; " + scenario,
                         operations.size() * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      standard_checksum += run_deque(capacity, operations);
    }
  });
  return dsa_harness::check_equal(scenario + " final queue checksums",
                                  custom_checksum, standard_checksum);
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_workload("capacity=1 edge traffic", 1,
                              make_operations(2'000, 0x0204u), 20);
  matches &= compare_workload("capacity=256 mixed-end traffic", 256,
                              make_operations(50'000, 0xD00Du), 5);
  return matches ? 0 : 1;
}
