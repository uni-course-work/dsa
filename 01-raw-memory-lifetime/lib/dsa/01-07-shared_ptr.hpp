#pragma once

#include "dsa/01-06-unique_ptr.hpp"
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
namespace dsa {
template <typename T> class weak_ptr;

namespace detail {
struct control_block {
  std::size_t strong_count = 1;
  std::size_t weak_count = 1;
};
} // namespace detail
template <typename T> class shared_ptr {
public:
  using element_type = T;
  constexpr shared_ptr() noexcept = default;
  constexpr shared_ptr(std::nullptr_t) noexcept : ptr_{}, ctrl_{} {}
  explicit shared_ptr(T *ptr) {
    if (ptr != nullptr) {
      unique_ptr<T> guard(ptr);
      ctrl_ = new detail::control_block{};
      ptr_ = guard.release();
    }
  }
  shared_ptr(const shared_ptr &out) {
    if (out.ctrl_ != nullptr) {
      if (out.ctrl_->strong_count == std::numeric_limits<std::size_t>::max()) {
        throw std::overflow_error("shared pointers count overflowed size_t");
      }
      ptr_ = out.ptr_;
      ctrl_ = out.ctrl_;
      ++ctrl_->strong_count;
    }
  }
  shared_ptr(shared_ptr &&out) noexcept
      : ptr_{std::exchange(out.ptr_, nullptr)},
        ctrl_{std::exchange(out.ctrl_, nullptr)} {}

  ~shared_ptr() { reset(); }
  shared_ptr &operator=(const shared_ptr &out) {
    if (out.ctrl_ != nullptr) {
      if (out.ctrl_->strong_count == std::numeric_limits<std::size_t>::max()) {
        throw std::overflow_error("shared pointers count overflowed size_t");
      }
    }
    shared_ptr(out).swap(*this);
    return *this;
  }
  shared_ptr &operator=(shared_ptr &&out) noexcept {
    shared_ptr(std::move(out)).swap(*this);
    return *this;
  }
  shared_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  T *get() const noexcept { return ptr_; }
  T &operator*() const noexcept { return *ptr_; };
  T *operator->() const noexcept { return ptr_; }
  std::size_t use_count() const noexcept {
    return ctrl_ ? ctrl_->strong_count : 0;
  }
  explicit operator bool() const noexcept { return ptr_ != nullptr; }

  void reset() noexcept {
    T *old_ptr = std::exchange(ptr_, nullptr);
    detail::control_block *old_ctrl = std::exchange(ctrl_, nullptr);
    if (old_ptr != nullptr) {
      if (--old_ctrl->strong_count == 0) {
        delete old_ptr;
        if (--old_ctrl->weak_count == 0) {
          delete old_ctrl;
        }
      }
    }
  }
  void reset(T *ptr) { shared_ptr(ptr).swap(*this); }
  void swap(shared_ptr &out) noexcept {
    using std::swap;
    swap(ptr_, out.ptr_);
    swap(ctrl_, out.ctrl_);
  };

private:
  friend class weak_ptr<T>;
  template <typename U, typename... Args>
  friend shared_ptr<U> make_shared(Args &&...args);
  shared_ptr(T *ptr, detail::control_block *ctrl) {
    ptr_ = ptr;
    ctrl_ = ctrl;
  }
  T *ptr_ = nullptr;
  detail::control_block *ctrl_{};
};

template <typename T, typename... Args>
shared_ptr<T> make_shared(Args &&...args) {
  return shared_ptr<T>(make_unique<T>(std::forward<Args>(args)...).release());
}
template <typename T> void swap(shared_ptr<T> &lhs, shared_ptr<T> &rhs) noexcept {
  lhs.swap(rhs);
}
} // namespace dsa
