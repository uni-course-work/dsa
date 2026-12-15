#include "benchmark.hpp"
#include <dsa/01-01-raw_buffer.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>

namespace {
struct alignas(64) CacheLine {
  std::byte bytes[64];
};

template <typename T>
bool compare_allocations(const char *scenario, std::size_t capacity,
                         std::size_t repetitions) {
  std::uint64_t raw_checksum = 0;
  std::uint64_t standard_checksum = 0;
  const std::size_t bytes = capacity * sizeof(T);

  dsa_harness::benchmark(
      std::string("dsa::raw_buffer; ") + scenario, repetitions, [&] {
        for (std::size_t i = 0; i < repetitions; ++i) {
          dsa::raw_buffer<T> buffer(capacity);
          std::memset(buffer.data(), static_cast<int>(i % 251), bytes);
          raw_checksum +=
              static_cast<unsigned char *>(static_cast<void *>(buffer.data()))[0];
          raw_checksum += buffer.capacity();
        }
      });

  std::allocator<T> allocator;
  dsa_harness::benchmark(
      std::string("std::allocator; ") + scenario, repetitions, [&] {
        for (std::size_t i = 0; i < repetitions; ++i) {
          T *buffer = allocator.allocate(capacity);
          std::memset(buffer, static_cast<int>(i % 251), bytes);
          standard_checksum +=
              static_cast<unsigned char *>(static_cast<void *>(buffer))[0];
          standard_checksum += capacity;
          allocator.deallocate(buffer, capacity);
        }
      });

  return dsa_harness::check_equal(
      std::string("allocation bytes and checksums; ") + scenario,
      raw_checksum, standard_checksum);
}
} // namespace

int main() {
  bool matches = true;
  matches &= compare_allocations<std::byte>("single-byte blocks", 1, 20'000);
  matches &= compare_allocations<std::byte>("256-byte blocks", 256, 2'000);
  matches &= compare_allocations<CacheLine>("64-byte aligned blocks", 4, 5'000);
  return matches ? 0 : 1;
}
