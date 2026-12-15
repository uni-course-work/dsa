#include "benchmark.hpp"
#include <dsa/01-03-arena_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <string>
#include <vector>

namespace {
struct Request {
  std::size_t bytes;
  std::size_t alignment;
};

bool compare_arena_workload(const std::string& scenario,
                            const std::vector<Request>& requests,
                            std::size_t rounds) {
  std::size_t capacity = 0;
  for (const auto& request : requests) {
    capacity += request.bytes + request.alignment - 1;
  }

  std::vector<std::byte> backing(capacity);
  dsa::arena_allocator arena(capacity);
  std::pmr::monotonic_buffer_resource standard_arena(
      backing.data(), backing.size(), std::pmr::null_memory_resource());
  std::uint64_t custom_checksum = 0;
  std::uint64_t standard_checksum = 0;

  dsa_harness::benchmark("dsa::arena_allocator; " + scenario,
                         requests.size() * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (const auto& request : requests) {
        auto *memory = static_cast<std::byte *>(
            arena.allocate(request.bytes, request.alignment));
        *memory = static_cast<std::byte>((round + request.bytes) % 251);
        custom_checksum += std::to_integer<unsigned char>(*memory);
      }
      arena.reset();
    }
  });

  dsa_harness::benchmark("std::pmr::monotonic_buffer_resource; " + scenario,
                         requests.size() * rounds, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      for (const auto& request : requests) {
        auto *memory = static_cast<std::byte *>(
            standard_arena.allocate(request.bytes, request.alignment));
        *memory = static_cast<std::byte>((round + request.bytes) % 251);
        standard_checksum += std::to_integer<unsigned char>(*memory);
      }
      standard_arena.release();
    }
  });

  return dsa_harness::check_equal(scenario + " allocation checksums",
                                  custom_checksum, standard_checksum);
}

std::vector<Request> fixed_requests(std::size_t count, std::size_t bytes,
                                    std::size_t alignment) {
  return std::vector<Request>(count, Request{bytes, alignment});
}

std::vector<Request> mixed_requests(std::size_t count) {
  std::vector<Request> requests;
  requests.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    requests.push_back({1 + (i % 47), std::size_t{1} << (i % 5)});
  }
  return requests;
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_arena_workload(
      "small aligned blocks", fixed_requests(512, 16, 16), 100);
  matches &= compare_arena_workload("mixed sizes and alignments",
                                    mixed_requests(2'048), 30);
  return matches ? 0 : 1;
}
