#pragma once

#include "dsa/01-01-raw_buffer.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace dsa {
class pool_allocator {
public:
  pool_allocator(std::size_t block_size, std::size_t block_alignment,
                 std::size_t block_count) {
    if (block_size == 0 || block_count == 0) {
      throw std::invalid_argument(
          "dsa::pool_allocator block_size and block_count must be positive");
    }
    if (block_alignment == 0 || block_alignment > alignof(std::max_align_t) ||
        (block_alignment & (block_alignment - 1)) != 0) {
      throw std::invalid_argument(
          "dsa::pool_allocator block_alignment must be a power of two <= "
          "alignof(std::max_align_t)");
    }
    std::size_t effective_alignment =
        std::max(alignof(FreeNode), block_alignment);
    std::size_t effective_size = std::max(sizeof(FreeNode), block_size);
    std::size_t mask = effective_alignment - 1;
    std::size_t max_size = std::numeric_limits<std::size_t>::max();
    if (effective_size > max_size - mask) {
      throw std::length_error(
          "dsa::pool_allocator aligned stride exceeds maximum size");
    }
    stride_ = (effective_size + mask) & ~mask;
    if (stride_ > max_size / block_count) {
      throw std::length_error(
          "dsa::pool_allocator total pool byte size exceeds maximum size");
    }
    buffer_ = raw_buffer<std::byte>(stride_ * block_count);
    std::byte *base = buffer_.data();
    free_head_ = ::new (base) FreeNode{};
    FreeNode *temp = free_head_;
    for (std::size_t i = 1; i < block_count; ++i) {
      temp->next = ::new (base + stride_ * i) FreeNode{};
      temp = temp->next;
    }
    capacity_ = block_count;
    available_ = block_count;
    block_size_ = block_size;
    block_alignment_ = block_alignment;
  }
  pool_allocator(const pool_allocator &) = delete;
  pool_allocator &operator=(const pool_allocator &) = delete;
  pool_allocator(pool_allocator &&rhs) noexcept
      : buffer_{std::exchange(rhs.buffer_, raw_buffer<std::byte>{})},
        stride_{std::exchange(rhs.stride_, 0)},
        capacity_{std::exchange(rhs.capacity_, 0)},
        available_{std::exchange(rhs.available_, 0)},
        block_size_{std::exchange(rhs.block_size_, 0)},
        block_alignment_{std::exchange(rhs.block_alignment_, 0)},
        free_head_{std::exchange(rhs.free_head_, nullptr)} {}
  pool_allocator &operator=(pool_allocator &&rhs) noexcept {
    if (this != &rhs) {
      buffer_ = std::exchange(rhs.buffer_, raw_buffer<std::byte>{});
      stride_ = std::exchange(rhs.stride_, 0);
      capacity_ = std::exchange(rhs.capacity_, 0);
      available_ = std::exchange(rhs.available_, 0);
      block_size_ = std::exchange(rhs.block_size_, 0);
      block_alignment_ = std::exchange(rhs.block_alignment_, 0);
      free_head_ = std::exchange(rhs.free_head_, nullptr);
    }
    return *this;
  }

  void *allocate() {
    if (free_head_ == nullptr || available_ == 0) {
      throw std::bad_alloc();
    }
    FreeNode *avail_node = free_head_;
    free_head_ = free_head_->next;
    --available_;
    return avail_node;
  }
  void deallocate(void *free_node) {
    if (free_node == nullptr) {
      throw std::invalid_argument(
          "dsa::pool_allocator can't deallocate nullptr");
    }
    const auto addr = reinterpret_cast<std::uintptr_t>(free_node);
    const auto base = reinterpret_cast<std::uintptr_t>(buffer_.data());
    const auto end = base + capacity_ * stride_;
    if (addr < base || addr >= end) {
      throw std::invalid_argument(
          "dsa::pool_allocator pointer out of pool boundaries");
    }
    if ((addr - base) % stride_ != 0) {
      throw std::invalid_argument(
          "dsa::pool_allocator pointer is not aligned to a slot boundary");
    }
    for (FreeNode *curr = free_head_; curr != nullptr; curr = curr->next) {
      if (static_cast<void *>(curr) == free_node) {
        throw std::invalid_argument(
            "dsa::pool_allocator pointer has already been freed");
      }
    }
    FreeNode *node = ::new (free_node) FreeNode{free_head_};
    free_head_ = node;
    ++available_;
  }
  std::size_t capacity() const noexcept { return capacity_; }
  std::size_t available() const noexcept { return available_; }
  std::size_t block_size() const noexcept { return block_size_; }
  std::size_t block_alignment() const noexcept { return block_alignment_; }

private:
  struct FreeNode {
    FreeNode *next;
  };
  raw_buffer<std::byte> buffer_;
  std::size_t stride_ = 0;
  std::size_t capacity_ = 0;
  std::size_t available_ = 0;
  std::size_t block_size_ = 0;
  std::size_t block_alignment_ = 0;
  FreeNode *free_head_ = nullptr;
};
} // namespace dsa
