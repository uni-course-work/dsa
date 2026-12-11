#pragma once

#include <compare>
#include <cstddef>
#include <type_traits>
#include <utility>
namespace dsa {
template <typename T> struct default_delete {
  constexpr default_delete() noexcept = default;
  void operator()(T *ptr) const noexcept { delete ptr; }
};
template <typename T, typename Deleter = default_delete<T>> class unique_ptr {
public:
  using pointer = T *;
  using element_type = T;
  using deleter_type = Deleter;

  constexpr unique_ptr() noexcept = default;
  constexpr unique_ptr(std::nullptr_t) noexcept : ptr_{} {}
  explicit unique_ptr(T *ptr) noexcept
    requires(std::is_default_constructible_v<Deleter>)
      : ptr_{ptr} {}
  unique_ptr(T *ptr, Deleter deleter) noexcept
      : ptr_{ptr}, deleter_{std::move(deleter)} {}

  ~unique_ptr() {
    if (ptr_ != nullptr) {
      deleter_(ptr_);
    }
  }
  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  unique_ptr(unique_ptr &&out) noexcept
      : ptr_{std::exchange(out.ptr_, nullptr)},
        deleter_{std::move(out.deleter_)} {}
  unique_ptr &operator=(unique_ptr &&out) noexcept {
    if (this != &out) {
      reset(out.release());
      deleter_ = std::move(out.deleter_);
    }
    return *this;
  }
  unique_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  T *get() const noexcept { return ptr_; }
  Deleter &get_deleter() noexcept { return deleter_; }
  const Deleter &get_deleter() const noexcept { return deleter_; }
  explicit operator bool() const noexcept { return ptr_ != nullptr; }

  T &operator*() const noexcept { return *ptr_; }
  T *operator->() const noexcept { return ptr_; }

  T *release() noexcept { return std::exchange(ptr_, nullptr); }
  void reset(T *ptr = nullptr) noexcept {
    T *old = std::exchange(ptr_, ptr);
    if (old != nullptr) {
      deleter_(old);
    }
  }
  void swap(unique_ptr &out) noexcept {
    using std::swap;
    if (this != &out) {
      swap(ptr_, out.ptr_);
      swap(deleter_, out.deleter_);
    }
  }

private:
  T *ptr_ = nullptr;
  [[no_unique_address]] Deleter deleter_{};
};
template <typename T, typename Deleter>
void swap(unique_ptr<T, Deleter> &lhs, unique_ptr<T, Deleter> &rhs) noexcept {
  lhs.swap(rhs);
}
template <typename T, typename... Args>
unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(std::forward<Args>(args)...));
}
template <typename T1, typename D1, typename T2, typename D2>
bool operator==(const unique_ptr<T1, D1> &lhs,
                const unique_ptr<T2, D2> &rhs) noexcept {
  return lhs.get() == rhs.get();
}
template <typename T1, typename D1, typename T2, typename D2>
auto operator<=>(const unique_ptr<T1, D1> &lhs,
                 const unique_ptr<T2, D2> &rhs) noexcept {
  return std::compare_three_way{}(lhs.get(), rhs.get());
}
template <typename T, typename D>
bool operator==(const unique_ptr<T, D> &lhs, std::nullptr_t) noexcept {
  return !lhs;
}
template <typename T, typename D>
std::strong_ordering operator<=>(const unique_ptr<T, D> &lhs,
                                 std::nullptr_t) noexcept {
  return std::compare_three_way{}(
      lhs.get(), static_cast<typename unique_ptr<T, D>::pointer>(nullptr));
}

} // namespace dsa
