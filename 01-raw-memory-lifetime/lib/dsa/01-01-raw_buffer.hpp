#pragma once

#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace dsa {
template <typename T> class raw_buffer {
public:
  explicit raw_buffer(std::size_t cap) : capacity_{cap} {
    if (cap == 0) {
      memory_ = nullptr;
      return;
    } else if (cap > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
      throw std::length_error("dsa::raw_buffer capcity excceds max limit");
    }
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
      memory_ = ::operator new(sizeof(T) * cap, std::align_val_t(alignof(T)));
    } else {
      memory_ = ::operator new(sizeof(T) * cap);
    }
  }
  raw_buffer() : capacity_{0}, memory_{nullptr} {}
  raw_buffer(const raw_buffer &) = delete;
  raw_buffer &operator=(const raw_buffer &) = delete;
  raw_buffer(raw_buffer &&rhs) noexcept
      : capacity_{std::exchange(rhs.capacity_, 0)},
        memory_{std::exchange(rhs.memory_, nullptr)} {}
  raw_buffer &operator=(raw_buffer &&rhs) noexcept {
    if (this != &rhs) {
      clear();
      memory_ = std::move(rhs.memory_);
      capacity_ = std::move(rhs.capacity_);
      rhs.memory_ = nullptr;
      rhs.capacity_ = 0;
    }
    return *this;
  }
  T *data() noexcept { return static_cast<T *>(memory_); }
  const T *data() const noexcept { return static_cast<const T *>(memory_); }
  std::size_t capacity() const noexcept { return capacity_; }
  ~raw_buffer() { clear(); }

private:
  std::size_t capacity_;
  void *memory_;
  void clear() {
    if (memory_ == nullptr) {
      return;
    }
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
      ::operator delete(memory_, std::align_val_t(alignof(T)));
    } else {
      ::operator delete(memory_);
    }
    memory_ = nullptr;
    capacity_ = 0;
  }
};
} // namespace dsa