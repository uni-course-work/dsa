#pragma once

#include <cstddef>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace dsa {
template <typename T, std::size_t N> class array {
public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = T &;
  using const_reference = const T &;
  using pointer = T *;
  using const_pointer = const T *;
  using iterator = T *;
  using const_iterator = const T *;
  T elems_[N];

  constexpr reference operator[](size_type pos) noexcept {
    return elems_[pos];
  };
  constexpr const_reference operator[](size_type pos) const noexcept {
    return elems_[pos];
  };

  constexpr reference at(size_type pos) {
    if (pos >= N) {
      throw std::out_of_range("index out of range for array");
    }
    return elems_[pos];
  };
  constexpr const_reference at(size_type pos) const {
    if (pos >= N) {
      throw std::out_of_range("index out of range for array");
    }
    return elems_[pos];
  };

  constexpr reference front() noexcept { return elems_[0]; };
  constexpr const_reference front() const noexcept { return elems_[0]; };

  constexpr reference back() noexcept { return elems_[N - 1]; };
  constexpr const_reference back() const noexcept { return elems_[N - 1]; };

  constexpr pointer data() noexcept { return elems_; };
  constexpr const_pointer data() const noexcept { return elems_; };

  constexpr iterator begin() noexcept { return elems_; };
  constexpr const_iterator begin() const noexcept { return elems_; };
  constexpr iterator end() noexcept { return elems_ + N; };
  constexpr const_iterator end() const noexcept { return elems_ + N; };

  constexpr size_type size() const noexcept { return N; };
  constexpr bool empty() const noexcept { return N == 0; };
};
template <typename T> class array<T, 0> {
public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = T &;
  using const_reference = const T &;
  using pointer = T *;
  using const_pointer = const T *;
  using iterator = T *;
  using const_iterator = const T *;

  constexpr reference operator[](size_type) noexcept {
    return *static_cast<T *>(nullptr);
  }
  constexpr const_reference operator[](size_type) const noexcept {
    return *static_cast<const T *>(nullptr);
  }
  constexpr reference front() noexcept { return *static_cast<T *>(nullptr); }
  constexpr const_reference front() const noexcept {
    return *static_cast<const T *>(nullptr);
  }
  constexpr reference back() noexcept { return *static_cast<T *>(nullptr); }
  constexpr const_reference back() const noexcept {
    return *static_cast<const T *>(nullptr);
  }

  constexpr reference at(size_type) {
    throw std::out_of_range("dsa::array index out of range");
  }
  constexpr const_reference at(size_type) const {
    throw std::out_of_range("dsa::array index out of range");
  };

  constexpr pointer data() noexcept { return nullptr; };
  constexpr const_pointer data() const noexcept { return nullptr; };

  constexpr iterator begin() noexcept { return nullptr; };
  constexpr const_iterator begin() const noexcept { return nullptr; };
  constexpr iterator end() noexcept { return nullptr; };
  constexpr const_iterator end() const noexcept { return nullptr; };

  constexpr size_type size() const noexcept { return 0; };
  constexpr bool empty() const noexcept { return true; };
};
template <std::size_t I, typename T, std::size_t N>
constexpr T &get(array<T, N> &a) noexcept {
  static_assert(I < N, "dsa::array index out of range");
  return a[I];
}

template <std::size_t I, typename T, std::size_t N>
constexpr const T &get(const array<T, N> &a) noexcept {
  static_assert(I < N, "dsa::array index out of range");
  return a[I];
}

template <std::size_t I, typename T, std::size_t N>
constexpr T &&get(array<T, N> &&a) noexcept {
  static_assert(I < N, "dsa::array index out of range");
  return std::move(a[I]);
}

template <std::size_t I, typename T, std::size_t N>
constexpr const T &&get(const array<T, N> &&a) noexcept {
  static_assert(I < N, "dsa::array index out of range");
  return std::move(a[I]);
}
} // namespace dsa

namespace std {
template <typename T, std::size_t N>
struct tuple_size<dsa::array<T, N>> : integral_constant<size_t, N> {};

template <size_t I, typename T, std::size_t N>
struct tuple_element<I, dsa::array<T, N>> {
  static_assert(I < N, "dsa::array index out of range");
  using type = T;
};
} // namespace std