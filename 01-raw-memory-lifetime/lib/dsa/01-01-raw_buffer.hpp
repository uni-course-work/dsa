#pragma once

#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace dsa {
template <typename T> class raw_buffer {
public:
  explicit raw_buffer(std::size_t cap) : cap{cap} {
    if (cap == 0) {
      memory = nullptr;
      return;
    } else if (cap > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
      throw std::length_error("Error: Invalid capacity\n");
    }
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
      memory = ::operator new(sizeof(T) * cap, std::align_val_t(alignof(T)));
    } else {
      memory = ::operator new(sizeof(T) * cap);
    }
  }
  raw_buffer() : cap{0}, memory{nullptr} {}
  raw_buffer(const raw_buffer &) = delete;
  raw_buffer &operator=(const raw_buffer &) = delete;
  raw_buffer(raw_buffer &&rhs) noexcept
      : cap{std::exchange(rhs.cap, 0)},
        memory{std::exchange(rhs.memory, nullptr)} {}
  raw_buffer &operator=(raw_buffer &&rhs) noexcept {
    if (this != &rhs) {
      clear();
      memory = std::move(rhs.memory);
      cap = std::move(rhs.cap);
      rhs.memory = nullptr;
      rhs.cap = 0;
    }
    return *this;
  }
  T *data() noexcept { return static_cast<T *>(memory); }
  const T *data() const noexcept { return static_cast<const T *>(memory); }
  std::size_t capacity() const noexcept { return cap; }
  ~raw_buffer() { clear(); }

private:
  std::size_t cap;
  void *memory;
  void clear() {
    if (memory == nullptr) {
      return;
    }
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
      ::operator delete(memory, std::align_val_t(alignof(T)));
    } else {
      ::operator delete(memory);
    }
    memory = nullptr;
    cap = 0;
  }
};
} // namespace dsa