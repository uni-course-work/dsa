#pragma once

#include "dsa/01-01-raw_buffer.hpp"
#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
namespace dsa {
class arena_allocator {
public:
  explicit arena_allocator(std::size_t bytes) : buffer_{bytes} {}
  arena_allocator(const arena_allocator &) = delete;
  arena_allocator &operator=(const arena_allocator &) = delete;
  arena_allocator(arena_allocator &&rhs) noexcept
      : buffer_{std::exchange(rhs.buffer_, raw_buffer<std::byte>{})},
        used_{std::exchange(rhs.used_, 0)} {}
  arena_allocator &operator=(arena_allocator &&rhs) noexcept {
    if (this != &rhs) {
      buffer_ = std::exchange(rhs.buffer_, raw_buffer<std::byte>{});
      used_ = std::exchange(rhs.used_, 0);
    }
    return *this;
  }
  ~arena_allocator() = default;
  void *allocate(std::size_t bytes, std::size_t alignment) {
    // Classic way to check positive integer is a power of two
    if (alignment == 0 || (alignment & (alignment - 1)) != 0 ||
        alignment > alignof(std::max_align_t)) {
      throw std::invalid_argument("dsa::arena_allocator alignment must be a "
                                  "power of two <= alignof(std::max_align_t)");
    }
    if (bytes == 0) {
      return nullptr;
    }
    const std::size_t mask = alignment - 1;
    if (used_ > std::numeric_limits<std::size_t>::max() - mask) {
      throw std::bad_alloc();
    }
    const std::size_t aligned = (used_ + mask) & ~mask;
    if (aligned > capacity() || bytes > capacity() - aligned) {
      throw std::bad_alloc();
    }
    used_ = aligned + bytes;
    return buffer_.data() + aligned;
  }
  void reset() noexcept { used_ = 0; }
  std::size_t capacity() const noexcept { return buffer_.capacity(); }
  std::size_t used() const noexcept { return used_; }

private:
  raw_buffer<std::byte> buffer_;
  std::size_t used_ = 0;
};
} // namespace dsa
