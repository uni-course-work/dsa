#pragma once

#include "dsa/01-05-dsa_allocator.hpp"
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace dsa {

class string {
public:
  using value_type = char;
  using allocator_type = dsa_allocator<char>;
  using alloc_traits = std::allocator_traits<allocator_type>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = value_type &;
  using const_reference = const value_type &;
  using pointer = char *;
  using const_pointer = const char *;
  using iterator = pointer;
  using const_iterator = const_pointer;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  static constexpr auto POCCA =
      alloc_traits::propagate_on_container_copy_assignment::value;
  static constexpr auto POCMA =
      alloc_traits::propagate_on_container_move_assignment::value;
  static constexpr auto POCS = alloc_traits::propagate_on_container_swap::value;
  static constexpr auto IAE = alloc_traits::is_always_equal::value;
  static constexpr size_type long_flag = size_type{1}
                                         << (((sizeof(size_type)) * 8) - 1);
  static constexpr std::size_t buff_capacity = 23;

  string() noexcept { data_.short_str.rem_ = buff_capacity; }
  string(std::nullptr_t) = delete;
  explicit string(const allocator_type &alloc) noexcept : alloc_{alloc} {
    data_.short_str.buff_[0] = '\0';
    data_.short_str.rem_ = buff_capacity;
  }
  string(size_type count, char ch,
         const allocator_type &alloc = allocator_type{})
      : alloc_{alloc} {
    if (count > max_size()) {
      throw std::length_error(
          "dsa::string requested capacity exceeds max_size");
    }
    if (count > buff_capacity) {
      data_.heap.ptr_ = alloc_traits::allocate(alloc_, count + 1);
      data_.heap.ptr_[count] = '\0';
      data_.heap.size_ = count;
      data_.heap.capacity_ = count | long_flag;
    } else {
      data_.short_str.rem_ = static_cast<unsigned char>(buff_capacity - count);
      data_.short_str.buff_[count] = '\0';
    }
    if (count > 0) {
      std::memset(data(), ch, count);
    }
  }
  string(const char *s, const allocator_type &alloc = allocator_type())
      : string(s, std::strlen(s), alloc) {}
  string(const char *s, size_type count,
         const allocator_type &alloc = allocator_type())
      : alloc_{alloc} {
    init_from_range(s, count);
  }
  explicit string(std::string_view sv,
                  const allocator_type &alloc = allocator_type())
      : string(sv.data(), sv.size(), alloc) {}

  string(const string &rhs)
      : string(
            rhs.data(), rhs.size(),
            alloc_traits::select_on_container_copy_construction(rhs.alloc_)) {}
  string(const string &rhs, const allocator_type &alloc)
      : string(rhs.data(), rhs.size(), alloc) {}
  string(string &&rhs) noexcept
      : data_{rhs.data_}, alloc_{std::move(rhs.alloc_)} {
    rhs.reset_to_inline();
  }
  string(string &&rhs, const allocator_type &alloc) : alloc_{alloc} {
    if (rhs.is_long() && rhs.alloc_ == alloc) {
      data_ = rhs.data_;
      rhs.reset_to_inline();
    } else {
      init_from_range(rhs.data(), rhs.size());
      rhs.clear();
    }
  }
  ~string() noexcept {
    if (is_long()) {
      alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
    }
  }

  string &operator=(const string &rhs) {
    if (this == &rhs) {
      return *this;
    }
    if constexpr (POCCA) {
      if (alloc_ != rhs.alloc_) {
        if (is_long()) {
          alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
        }
        reset_to_inline();
      }
      alloc_ = rhs.alloc_;
    }
    assign(rhs.data(), rhs.size());
    return *this;
  }
  string &operator=(string &&rhs) noexcept(POCMA || IAE) {
    if (this == &rhs) {
      return *this;
    }
    if constexpr (POCMA) {
      if (is_long()) {
        alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
      }
      alloc_ = std::move(rhs.alloc_);
      data_ = rhs.data_;
      rhs.reset_to_inline();
    } else if (alloc_ == rhs.alloc_) {
      if (is_long()) {
        alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
      }
      data_ = rhs.data_;
      rhs.reset_to_inline();
    } else {
      assign(rhs.data(), rhs.size());
      rhs.clear();
    }
    return *this;
  }
  string &operator=(const char *s) {
    assign(s, std::strlen(s));
    return *this;
  }
  string &operator=(std::string_view sv) {
    assign(sv.data(), sv.size());
    return *this;
  }

  allocator_type get_allocator() const noexcept { return alloc_; }

  reference operator[](size_type pos) noexcept { return data()[pos]; }
  const_reference operator[](size_type pos) const noexcept {
    return data()[pos];
  }
  reference at(size_type pos) {
    if (pos >= size()) {
      throw std::out_of_range("dsa::string index out of range");
    }
    return data()[pos];
  }
  const_reference at(size_type pos) const {
    if (pos >= size()) {
      throw std::out_of_range("dsa::string index out of range");
    }
    return data()[pos];
  }
  reference front() noexcept {
    assert(!empty());
    return data()[0];
  }
  const_reference front() const noexcept {
    assert(!empty());
    return data()[0];
  }
  reference back() noexcept {
    assert(!empty());
    return data()[size() - 1];
  }
  const_reference back() const noexcept {
    assert(!empty());
    return data()[size() - 1];
  }

  pointer data() noexcept {
    return is_long() ? data_.heap.ptr_ : data_.short_str.buff_;
  }
  const_pointer data() const noexcept {
    return is_long() ? data_.heap.ptr_ : data_.short_str.buff_;
  }
  const_pointer c_str() const noexcept { return data(); }
  operator std::string_view() const noexcept {
    return std::string_view(data(), size());
  }

  iterator begin() noexcept { return data(); }
  const_iterator begin() const noexcept { return data(); }
  const_iterator cbegin() const noexcept { return data(); }
  iterator end() noexcept { return data() + size(); }
  const_iterator end() const noexcept { return data() + size(); }
  const_iterator cend() const noexcept { return data() + size(); }
  reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end());
  }
  const_reverse_iterator crbegin() const noexcept {
    return const_reverse_iterator(cend());
  }
  reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin());
  }
  const_reverse_iterator crend() const noexcept {
    return const_reverse_iterator(cbegin());
  }

  [[nodiscard]] bool empty() const noexcept { return size() == 0; }
  size_type size() const noexcept {
    return is_long() ? data_.heap.size_
                     : static_cast<unsigned char>(buff_capacity -
                                                  data_.short_str.rem_);
  }
  size_type length() const noexcept { return size(); }
  size_type max_size() const noexcept {
    size_type alloc_max = alloc_traits::max_size(alloc_);
    size_type rep_max = std::numeric_limits<size_type>::max() & ~long_flag;
    return std::min(alloc_max ? alloc_max - 1 : size_type(0), rep_max);
  }
  size_type capacity() const noexcept {
    return is_long() ? data_.heap.capacity_ & ~long_flag : buff_capacity;
  }

  void reserve(size_type new_cap) {
    if (new_cap <= capacity()) {
      return;
    }
    if (new_cap > max_size()) {
      throw std::length_error("dsa::string requested capcity exceeds max_size");
    }
    size_type cur_size = size();
    pointer ptr = alloc_traits::allocate(alloc_, new_cap + 1);
    std::memcpy(ptr, data(), cur_size + 1);
    if (is_long()) {
      alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
    }
    data_.heap.ptr_ = ptr;
    data_.heap.size_ = cur_size;
    data_.heap.capacity_ = new_cap | long_flag;
  }
  void clear() noexcept {
    if (is_long()) {
      data_.heap.size_ = 0;
      data_.heap.ptr_[0] = '\0';
    } else {
      data_.short_str.rem_ = buff_capacity;
      data_.short_str.buff_[0] = '\0';
    }
  };

  void push_back(char ch) {
    size_type cur_size = size();
    if (capacity() == cur_size) {
      if (cur_size == max_size()) {
        throw std::length_error(
            "dsa::string requested capacity exceeds max_size");
      }
      size_type new_cap = clamped_capacity();
      reserve(new_cap);
    }
    data()[cur_size] = ch;
    data()[cur_size + 1] = '\0';
    if (is_long()) {
      ++data_.heap.size_;
    } else {
      data_.short_str.rem_ =
          static_cast<unsigned char>(buff_capacity - cur_size - 1);
    }
  }
  string &append(std::string_view sv) {
    if (sv.empty()) {
      return *this;
    }
    size_type cur_size = size();
    if (sv.size() > max_size() - size()) {
      throw std::length_error("dsa::string requested capcity exceeds max_size");
    }
    size_type new_size = cur_size + sv.size();
    if (new_size > capacity()) {
      size_type new_cap = clamped_capacity(new_size);
      pointer ptr = alloc_traits::allocate(alloc_, new_cap + 1);
      ptr[new_size] = '\0';
      if (cur_size > 0) {
        std::memcpy(ptr, data(), cur_size);
      }
      std::memcpy(ptr + cur_size, sv.data(), sv.size());
      if (is_long()) {
        alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
      }
      data_.heap.ptr_ = ptr;
      data_.heap.size_ = new_size;
      data_.heap.capacity_ = new_cap | long_flag;
    } else {
      std::memmove(data() + cur_size, sv.data(), sv.size());
      data()[new_size] = '\0';
      if (is_long()) {
        data_.heap.size_ = new_size;
      } else {
        data_.short_str.rem_ =
            static_cast<unsigned char>(buff_capacity - new_size);
      }
    }
    return *this;
  }
  string &append(const char *s) { return append(std::string_view(s)); }
  string &append(const char *s, size_type count) {
    return append(std::string_view(s, count));
  }
  string &operator+=(std::string_view sv) { return append(sv); }
  string &operator+=(const char *s) { return append(std::string_view(s)); }
  string &operator+=(char ch) { return append(std::string_view(&ch, 1)); }

  void swap(string &rhs) noexcept {
    using std::swap;
    if (POCS) {
      swap(alloc_, rhs.alloc_);
    }
    swap(data_, rhs.data_);
  }

private:
  union sso_data {
    struct {
      char buff_[buff_capacity];
      unsigned char rem_;
    } short_str;
    struct {
      char *ptr_;
      size_type size_;
      size_type capacity_;
    } heap;
  };
  sso_data data_{};
  [[no_unique_address]] allocator_type alloc_{};
  bool is_long() const noexcept {
    return (data_.heap.capacity_ & long_flag) != 0;
  }
  void reset_to_inline() noexcept {
    data_ = sso_data{};
    data_.short_str.rem_ = buff_capacity;
  }
  void init_from_range(const char *s, size_type count) {
    if (count == 0) {
      data_.short_str.rem_ = buff_capacity;
    } else {
      assign(s, count);
    }
  }
  void assign(const char *s, size_type count) {
    if (count > max_size()) {
      throw std::length_error("dsa::string requested amount exceeded max_size");
    }
    if (count <= capacity()) {
      if (count > 0) {
        std::memmove(data(), s, count);
      }
      data()[count] = '\0';
      if (is_long()) {
        data_.heap.size_ = count;
      } else {
        data_.short_str.rem_ =
            static_cast<unsigned char>(buff_capacity - count);
      }
    } else {
      pointer ptr = alloc_traits::allocate(alloc_, count + 1);
      std::memcpy(ptr, s, count);
      if (is_long()) {
        alloc_traits::deallocate(alloc_, data_.heap.ptr_, capacity() + 1);
      }
      data_.heap.ptr_ = ptr;
      data_.heap.ptr_[count] = '\0';
      data_.heap.size_ = count;
      data_.heap.capacity_ = count | long_flag;
    }
  }
  size_type clamped_capacity(size_type min = 1) const noexcept {
    return capacity() > max_size() / 2
               ? max_size()
               : std::max<size_type>(capacity() * 2, min);
  }
};
inline void swap(string &lhs, string &rhs) noexcept { lhs.swap(rhs); }
inline bool operator==(const string &lhs, const string &rhs) noexcept {
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin());
}
inline bool operator==(const string &lhs, std::string_view rhs) noexcept {
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin());
}
inline std::strong_ordering operator<=>(const string &lhs,
                                        const string &rhs) noexcept {
  return std::lexicographical_compare_three_way(
      lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), std::compare_three_way{});
}
inline std::strong_ordering operator<=>(const string &lhs,
                                        std::string_view rhs) noexcept {
  return std::lexicographical_compare_three_way(
      lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), std::compare_three_way{});
}
inline bool operator==(const string &lhs, const char *rhs) noexcept {
  return lhs == std::string_view(rhs);
}
inline std::strong_ordering operator<=>(const string &lhs,
                                        const char *rhs) noexcept {
  return lhs <=> std::string_view(rhs);
}

} // namespace dsa