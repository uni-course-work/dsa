#pragma once

#include "dsa/01-03-arena_allocator.hpp"
#include "dsa/01-04-pool_allocator.hpp"
#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>
namespace dsa {
enum class Allocator_Backend { Global, Arena, Pool };

template <typename T> class dsa_allocator {
public:
  using value_type = T;
  dsa_allocator() noexcept = default;
  explicit dsa_allocator(arena_allocator &arena) noexcept {
    backend_ = Allocator_Backend::Arena;
    arena_ = &arena;
  }
  explicit dsa_allocator(pool_allocator &pool) {
    if (sizeof(T) > pool.block_size() || alignof(T) > pool.block_alignment()) {
      throw std::invalid_argument("dsa::dsa_allocator type size or alignment "
                                  "exceeds pool block capabilities");
    }
    pool_ = &pool;
    backend_ = Allocator_Backend::Pool;
  }

  template <typename U>
  dsa_allocator(const dsa_allocator<U> &rhs) noexcept
      : backend_{rhs.backend_}, arena_{rhs.arena_}, pool_{rhs.pool_} {}

  [[nodiscard]] T *allocate(std::size_t n) {
    if (n == 0) {
      return nullptr;
    }
    if (n > max_size()) {
      throw std::length_error(
          "dsa::dsa_allocator requested element count exceeds max_size()");
    }
    if (backend_ == Allocator_Backend::Global) {
      return static_cast<T *>(
          ::operator new(n * sizeof(T), std::align_val_t(alignof(T))));
    }
    if (backend_ == Allocator_Backend::Arena) {
      return static_cast<T *>(arena_->allocate(sizeof(T) * n, alignof(T)));
    }
    if (backend_ == Allocator_Backend::Pool) {
      if (sizeof(T) > pool_->block_size() ||
          alignof(T) > pool_->block_alignment()) {
        throw std::invalid_argument("dsa::dsa_allocator rebound type size or "
                                    "alignment exceeds pool block capabilitie");
      }
      return static_cast<T *>(pool_->allocate());
    }
    return nullptr;
  }
  void deallocate(T *ptr, std::size_t n) noexcept {
    (void)n;
    if (ptr == nullptr) {
      return;
    }
    if (backend_ == Allocator_Backend::Global) {
      ::operator delete(ptr, std::align_val_t(alignof(T)));
    }
    if (backend_ == Allocator_Backend::Pool) {
      pool_->deallocate(ptr);
    }
  }
  std::size_t max_size() const noexcept {
    if (backend_ == Allocator_Backend::Global) {
      return std::numeric_limits<std::size_t>::max() / sizeof(T);
    }
    if (backend_ == Allocator_Backend::Arena) {
      return arena_->capacity() / sizeof(T);
    }
    return 1;
  }
  template <typename U>
  bool operator==(const dsa_allocator<U> &rhs) const noexcept {
    if (backend_ != rhs.backend_) {
      return false;
    }
    if (backend_ == Allocator_Backend::Global) {
      return true;
    }
    if (backend_ == Allocator_Backend::Arena && arena_ == rhs.arena_) {
      return true;
    }
    if (backend_ == Allocator_Backend::Pool && pool_ == rhs.pool_) {
      return true;
    }
    return false;
  }

private:
  template <typename U> friend class dsa_allocator;
  Allocator_Backend backend_ = Allocator_Backend::Global;
  arena_allocator *arena_ = nullptr;
  pool_allocator *pool_ = nullptr;
};
} // namespace dsa
