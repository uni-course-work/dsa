#pragma once
#include "dsa/01-07-shared_ptr.hpp"
#include <cstddef>
#include <utility>

namespace dsa {

template <typename T> class weak_ptr {
public:
  using element_type = T;

  // 1. Constructors
  constexpr weak_ptr() noexcept = default;
  weak_ptr(const weak_ptr &rhs) noexcept : ptr_{rhs.ptr_}, ctrl_{rhs.ctrl_} {
    if (ctrl_) {
      ++(ctrl_->weak_count);
    }
  }
  weak_ptr(weak_ptr &&rhs) noexcept
      : ptr_{std::exchange(rhs.ptr_, nullptr)},
        ctrl_{std::exchange(rhs.ctrl_, nullptr)} {};
  weak_ptr(const shared_ptr<T> &shared) noexcept
      : ptr_{shared.ptr_}, ctrl_{shared.ctrl_} {
    if (ctrl_) {
      ++(ctrl_->weak_count);
    }
  }

  // 2. Destructor & Assignment
  ~weak_ptr() { reset(); };
  weak_ptr &operator=(const weak_ptr &rhs) noexcept {
    weak_ptr(rhs).swap(*this);
    return *this;
  }
  weak_ptr &operator=(weak_ptr &&rhs) noexcept {
    weak_ptr(std::move(rhs)).swap(*this);
    return *this;
  }

  // 3. Observers & Lock
  std::size_t use_count() const noexcept {
    return ctrl_ ? ctrl_->strong_count : 0;
  };
  bool expired() const noexcept { return use_count() == 0; }
  shared_ptr<T> lock() const noexcept {
    if (expired()) {
      return shared_ptr<T>{};
    }
    ++(ctrl_->strong_count);
    return shared_ptr<T>(ptr_, ctrl_);
  }
  weak_ptr &operator=(const shared_ptr<T> &shared) noexcept {
    weak_ptr(shared).swap(*this);
    return *this;
  }
  void reset() noexcept {
    if (ctrl_ == nullptr) {
      return;
    }
    if (--ctrl_->weak_count == 0) {
      delete ctrl_;
    }
    ptr_ = nullptr;
    ctrl_ = nullptr;
  };
  void swap(weak_ptr &rhs) noexcept {
    using std::swap;
    swap(ptr_, rhs.ptr_);
    swap(ctrl_, rhs.ctrl_);
  }

private:
  friend class shared_ptr<T>;

  T *ptr_ = nullptr;
  detail::control_block *ctrl_ = nullptr;
};
template <typename T> void swap(weak_ptr<T> &lhs, weak_ptr<T> &rhs) noexcept {
  lhs.swap(rhs);
}
} // namespace dsa
