#pragma once

#include "dsa/02-01-array.hpp"
#include "dsa/02-02-vector.hpp"
#include <cstddef>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>
namespace dsa {
inline constexpr std::size_t dynamic_extent =
    std::numeric_limits<std::size_t>::max();

template <typename T, std::size_t Extent = dynamic_extent> class span {
public:
  using element_type = T;
  using value_type = std::remove_cv_t<T>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using pointer = T *;
  using const_pointer = const T *;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using reverse_iterator = std::reverse_iterator<iterator>;

  static constexpr std::size_t extent = Extent;

  constexpr span() noexcept
    requires(Extent == 0 || Extent == dynamic_extent)
  {}
  constexpr span(const span &) noexcept = default;
  constexpr span &operator=(const span &) noexcept = default;
  constexpr explicit(Extent != dynamic_extent)
      span(pointer ptr, size_type count) noexcept(Extent == dynamic_extent) {
    if constexpr (Extent != dynamic_extent) {
      if (count != Extent) {
        throw std::invalid_argument(
            "dsa::span mismatch between Extent and count");
      }
    }
    data_ = ptr;
    if constexpr (Extent == dynamic_extent) {
      size_ = count;
    }
  }
  constexpr explicit(Extent != dynamic_extent)
      span(pointer first, pointer last) {
    if (last < first) {
      throw std::invalid_argument("dsa::span invalid first and last pointers");
    }
    if constexpr (Extent != dynamic_extent) {
      if (static_cast<size_type>(last - first) != Extent) {
        throw std::invalid_argument(
            "dsa::span mismatch between Extent and count");
      }
    }
    data_ = first;
    if constexpr (Extent == dynamic_extent) {
      size_ = static_cast<size_type>(last - first);
    }
  }

  template <std::size_t N>
    requires(Extent == dynamic_extent || Extent == N)
  constexpr span(std::type_identity_t<element_type> (&arr)[N]) noexcept {
    data_ = arr;
    if constexpr (Extent == dynamic_extent) {
      size_ = N;
    }
  }

  template <typename U, std::size_t N>
    requires((Extent == dynamic_extent || Extent == N) &&
             std::is_convertible_v<U (*)[], element_type (*)[]>)
  constexpr span(dsa::array<U, N> &arr) noexcept {
    data_ = arr.data();
    if constexpr (Extent == dynamic_extent) {
      size_ = N;
    }
  }

  template <typename U, std::size_t N>
    requires((Extent == dynamic_extent || Extent == N) &&
             std::is_convertible_v<const U (*)[], element_type (*)[]>)
  constexpr span(const dsa::array<U, N> &arr) noexcept {
    data_ = arr.data();
    if constexpr (Extent == dynamic_extent) {
      size_ = N;
    }
  }

  // dsa::vector (runtime size)
  template <typename U, typename Allocator>
    requires std::is_convertible_v<U (*)[], element_type (*)[]>
  constexpr explicit(Extent != dynamic_extent)
      span(dsa::vector<U, Allocator> &vec) noexcept(Extent == dynamic_extent) {
    if constexpr (Extent != dynamic_extent) {
      if (vec.size() != Extent) {
        throw std::invalid_argument(
            "dsa::span mismatch between Extent and count");
      }
    }
    data_ = vec.data();
    if constexpr (Extent == dynamic_extent) {
      size_ = vec.size();
    }
  }

  template <typename U, typename Allocator>
    requires std::is_convertible_v<const U (*)[], element_type (*)[]>
  constexpr explicit(Extent != dynamic_extent)
      span(const dsa::vector<U, Allocator> &vec) noexcept(Extent ==
                                                          dynamic_extent) {
    if constexpr (Extent != dynamic_extent) {
      if (vec.size() != Extent) {
        throw std::invalid_argument(
            "dsa::span mismatch between Extent and count");
      }
    }
    data_ = vec.data();
    if constexpr (Extent == dynamic_extent) {
      size_ = vec.size();
    }
  }

  template <typename U, std::size_t OtherExtent>
    requires((Extent == dynamic_extent || OtherExtent == dynamic_extent ||
              Extent == OtherExtent) &&
             std::is_convertible_v<U (*)[], element_type (*)[]>)
  constexpr explicit(Extent != dynamic_extent && OtherExtent == dynamic_extent)
      span(const span<U, OtherExtent> &other) noexcept(Extent ==
                                                       dynamic_extent) {
    if constexpr (Extent != dynamic_extent) {
      if (Extent != other.size()) {
        throw std::invalid_argument(
            "dsa::span mismatch between Extent and count");
      }
    }
    data_ = other.data();
    if constexpr (Extent == dynamic_extent) {
      size_ = other.size();
    }
  }

  [[nodiscard]] constexpr pointer data() const noexcept { return data_; }
  [[nodiscard]] constexpr size_type size() const noexcept {
    if constexpr (Extent == dynamic_extent) {
      return size_;
    } else {
      return Extent;
    }
  }
  [[nodiscard]] constexpr size_type size_bytes() const noexcept {
    return size() * sizeof(T);
  }
  [[nodiscard]] constexpr bool empty() const noexcept { return size() == 0; }

  // 3. Element Access (Note: all const-qualified, returning T& / T*)
  [[nodiscard]] constexpr reference operator[](size_type idx) const {
    return data_[idx];
  }
  [[nodiscard]] constexpr reference at(size_type idx) const {
    if (idx >= size()) {
      throw std::out_of_range("dsa::span index out of range");
    }
    return data_[idx];
  }
  [[nodiscard]] constexpr reference front() const {
    if (empty()) {
      throw std::out_of_range("dsa::span index out of range");
    }
    return data_[0];
  }
  [[nodiscard]] constexpr reference back() const {
    if (empty()) {
      throw std::out_of_range("dsa::span index out of range");
    }
    return data_[size() - 1];
  }

  // 4. Iterators
  [[nodiscard]] constexpr iterator begin() const noexcept { return data_; }
  [[nodiscard]] constexpr iterator end() const noexcept {
    return data_ + size();
  }
  [[nodiscard]] constexpr reverse_iterator rbegin() const noexcept {
    return reverse_iterator(end());
  }
  [[nodiscard]] constexpr reverse_iterator rend() const noexcept {
    return reverse_iterator(begin());
  }

  // 5. Subviews
  template <std::size_t Count>
  [[nodiscard]] constexpr span<element_type, Count> first() const {
    if constexpr (Extent != dynamic_extent) {
      static_assert(Count <= Extent, "dsa::span::first Count out of range");
    } else if (Count > size()) {
      throw std::out_of_range("dsa::span::first count out of range");
    }
    return span<element_type, Count>(data_, Count);
  }

  template <std::size_t Count>
  [[nodiscard]] constexpr span<element_type, Count> last() const {
    if constexpr (Extent != dynamic_extent) {
      static_assert(Count <= Extent, "dsa::span::last Count out of range");
    } else if (Count > size()) {
      throw std::out_of_range("dsa::span::last count out of range");
    }
    return span<element_type, Count>(data_ + (size() - Count), Count);
  }

  template <std::size_t Offset, std::size_t Count = dynamic_extent>
  [[nodiscard]] constexpr auto subspan() const {
    if constexpr (Extent != dynamic_extent) {
      static_assert(Offset <= Extent, "dsa::span::subspan Offset out of range");
      static_assert(Count == dynamic_extent || Count <= Extent - Offset,
                    "dsa::span::subspan Count out of range");
    } else {
      if (Offset > size() ||
          (Count != dynamic_extent && Count > size() - Offset)) {
        throw std::out_of_range("dsa::span subspan offset out of range");
      }
    }

    if constexpr (Count != dynamic_extent) {
      return span<element_type, Count>(data() + Offset, Count);
    } else if constexpr (Extent != dynamic_extent) {
      return span<element_type, Extent - Offset>(data() + Offset,
                                                 Extent - Offset);
    } else {
      return span<element_type, dynamic_extent>(data() + Offset,
                                                size() - Offset);
    }
  }

  [[nodiscard]] constexpr span<element_type, dynamic_extent>
  first(size_type count) const {
    if (count > size()) {
      throw std::out_of_range("dsa::span subspan offset out of range");
    }
    return span<element_type>(data_, count);
  }
  [[nodiscard]] constexpr span<element_type, dynamic_extent>
  last(size_type count) const {
    if (count > size()) {
      throw std::out_of_range("dsa::span subspan offset out of range");
    }
    return span<element_type>(data_ + (size() - count), count);
  }
  [[nodiscard]] constexpr span<element_type, dynamic_extent>
  subspan(size_type offset, size_type count = dynamic_extent) const {
    if (offset > size()) {
      throw std::out_of_range("dsa::span subspan offset out of range");
    }
    if (count != dynamic_extent && count > size() - offset) {
      throw std::out_of_range("dsa::span subspan offset out of range");
    }
    const size_type actual_count =
        (count == dynamic_extent) ? (size() - offset) : count;
    return span<element_type, dynamic_extent>(data() + offset, actual_count);
  }

private:
  struct empty_size {};
  using size_storage =
      std::conditional_t<Extent == dynamic_extent, std::size_t, empty_size>;
  pointer data_ = nullptr;
  [[no_unique_address]] size_storage size_{};
};
template <typename T, std::size_t N> span(T (&)[N]) -> span<T, N>;

template <typename T, std::size_t N> span(dsa::array<T, N> &) -> span<T, N>;

template <typename T, std::size_t N>
span(const dsa::array<T, N> &) -> span<const T, N>;

template <typename T, typename Allocator>
span(dsa::vector<T, Allocator> &) -> span<T>;

template <typename T, typename Allocator>
span(const dsa::vector<T, Allocator> &) -> span<const T>;

template <typename It, typename EndOrSize>
span(It, EndOrSize) -> span<std::remove_reference_t<std::iter_reference_t<It>>>;

} // namespace dsa
