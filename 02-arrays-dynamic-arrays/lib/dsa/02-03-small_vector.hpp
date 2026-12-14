#pragma once

#include "dsa/01-02-uninitialized_algorithms.hpp"
#include "dsa/01-05-dsa_allocator.hpp"
#include <algorithm>
#include <cassert>
#include <concepts>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace dsa {

template <typename T, std::size_t InlineCapacity,
          typename Allocator = dsa_allocator<T>>
class small_vector {
public:
  using value_type = T;
  using allocator_type = Allocator;
  using alloc_traits = std::allocator_traits<Allocator>;
  using size_type = typename alloc_traits::size_type;
  using difference_type = typename alloc_traits::difference_type;
  using reference = value_type &;
  using const_reference = const value_type &;
  using pointer = typename alloc_traits::pointer;
  using const_pointer = typename alloc_traits::const_pointer;
  using iterator = pointer;
  using const_iterator = const_pointer;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  static constexpr std::size_t inline_capacity = InlineCapacity;
  static constexpr auto POCCA =
      alloc_traits::propagate_on_container_copy_assignment::value;
  static constexpr auto POCMA =
      alloc_traits::propagate_on_container_move_assignment::value;
  static constexpr auto POCS = alloc_traits::propagate_on_container_swap::value;
  static constexpr auto IAE = alloc_traits::is_always_equal::value;

  small_vector() noexcept(noexcept(Allocator())) = default;
  explicit small_vector(const Allocator &alloc) noexcept : alloc_{alloc} {}
  explicit small_vector(size_type count, const Allocator &alloc = Allocator())
      : size_{count}, capacity_{max_cap(count)}, alloc_{alloc} {
    allocate_and_init();
  };
  small_vector(size_type count, const T &value,
               const Allocator &alloc = Allocator())
      : size_{count}, capacity_{max_cap(count)}, alloc_{alloc} {
    allocate_and_init(value);
  }
  template <std::input_iterator InputIt>
    requires(!std::integral<InputIt>)
  small_vector(InputIt first, InputIt last,
               const Allocator &alloc = Allocator())
      : alloc_{alloc} {
    if constexpr (std::forward_iterator<InputIt>) {
      size_ = static_cast<size_type>(std::distance(first, last));
      capacity_ = max_cap(size_);
      allocate_and_init(first, last);
    } else {
      try {
        while (first != last) {
          emplace_back(*first++);
        }
      } catch (...) {
        destroy_and_deallocate();
        throw;
      }
    }
  }
  small_vector(std::initializer_list<T> init,
               const Allocator &alloc = Allocator())
      : size_{init.size()}, capacity_{max_cap(init.size())}, alloc_{alloc} {
    allocate_and_init(init.begin(), init.end());
  };
  small_vector(const small_vector &rhs)
      : size_{rhs.size_}, capacity_{max_cap(rhs.size_)},
        alloc_{
            alloc_traits::select_on_container_copy_construction(rhs.alloc_)} {
    allocate_and_init(rhs.begin(), rhs.end());
  };
  small_vector(const small_vector &rhs, const Allocator &alloc)
      : size_{rhs.size_}, capacity_{max_cap(rhs.size_)}, alloc_{alloc} {
    allocate_and_init(rhs.begin(), rhs.end());
  };
  small_vector(small_vector &&rhs) noexcept(
      std::is_nothrow_move_constructible_v<value_type>) {
    if (rhs.is_inline()) {
      dsa::uninitialized_move(rhs.begin(), rhs.end(), data_);
      size_ = rhs.size_;
      rhs.clear();
    } else {
      data_ = std::exchange(rhs.data_, nullptr);
      size_ = std::exchange(rhs.size_, 0);
      capacity_ = max_cap(std::exchange(rhs.capacity_, 0));
      alloc_ = std::move(rhs.alloc_);
      rhs.reset_to_inline();
    }
  };
  small_vector(small_vector &&rhs, const Allocator &alloc) : alloc_{alloc} {
    if (rhs.is_inline()) {
      dsa::uninitialized_move(rhs.begin(), rhs.end(), data_);
      size_ = rhs.size_;
      rhs.clear();
    } else if (rhs.alloc_ == alloc) {
      size_ = std::exchange(rhs.size_, 0);
      capacity_ = max_cap(std::exchange(rhs.capacity_, 0));
      data_ = std::exchange(rhs.data_, nullptr);
      rhs.reset_to_inline();
    } else if (rhs.size_ <= inline_capacity) {
      dsa::uninitialized_move(rhs.begin(), rhs.end(), data_);
      size_ = rhs.size_;
      rhs.clear();
    } else {
      size_ = rhs.size_;
      capacity_ = max_cap(rhs.size_);
      if (size_ > 0) {
        allocation_guard guard(alloc_, size_);
        dsa::uninitialized_move(rhs.begin(), rhs.end(), guard.ptr);
        guard.constructed = size_;
        data_ = guard.release();
        size_ = rhs.size_;
        rhs.clear();
      }
    }
  }
  ~small_vector() noexcept { destroy_and_deallocate(); };

  small_vector &operator=(const small_vector &rhs) {
    if (this == &rhs) {
      return *this;
    }
    if constexpr (POCCA) {
      if (alloc_ != rhs.alloc_) {
        destroy_and_deallocate();
        reset_to_inline();
      }
      alloc_ = rhs.alloc_;
    }
    if (capacity_ >= rhs.size_) {
      clear();
      if (rhs.size_ > 0) {
        dsa::uninitialized_copy(rhs.begin(), rhs.end(), data_);
        size_ = rhs.size_;
      }
    } else {
      allocation_guard guard(alloc_, rhs.size_);
      dsa::uninitialized_copy(rhs.begin(), rhs.end(), guard.ptr);
      guard.constructed = rhs.size_;
      destroy_and_deallocate();
      data_ = guard.release();
      size_ = capacity_ = rhs.size_;
    }
    return *this;
  }
  small_vector &operator=(small_vector &&rhs) noexcept(
      (POCMA || IAE) && std::is_nothrow_move_constructible_v<value_type>) {
    if (this == &rhs) {
      return *this;
    }
    if (!rhs.is_inline() && (POCMA || alloc_ == rhs.alloc_)) {
      destroy_and_deallocate();
      if (POCMA) {
        alloc_ = std::move(rhs.alloc_);
      }
      data_ = std::exchange(rhs.data_, nullptr);
      size_ = std::exchange(rhs.size_, 0);
      capacity_ = std::exchange(rhs.capacity_, 0);
      rhs.reset_to_inline();
    } else {
      if (POCMA && alloc_ != rhs.alloc_) {
        destroy_and_deallocate();
        reset_to_inline();
        alloc_ = std::move(rhs.alloc_);
      } else {
        clear();
      }
      if (capacity_ < rhs.size_) {
        reserve(rhs.size_);
      }
      if (rhs.size_ > 0) {
        dsa::uninitialized_move(rhs.begin(), rhs.end(), data_);
        size_ = rhs.size_;
      }
      rhs.clear();
    }
    return *this;
  }
  small_vector &operator=(std::initializer_list<T> ilist) {
    clear();
    if (capacity_ < ilist.size()) {
      reserve(ilist.size());
    }
    if (ilist.size() > 0) {
      dsa::uninitialized_copy(ilist.begin(), ilist.end(), data_);
    }
    size_ = ilist.size();
    return *this;
  }

  allocator_type get_allocator() const noexcept { return alloc_; };
  reference operator[](size_type pos) noexcept { return data_[pos]; }
  const_reference operator[](size_type pos) const noexcept {
    return data_[pos];
  };
  reference at(size_type pos) {
    check_index(pos);
    return data_[pos];
  };
  const_reference at(size_type pos) const {
    check_index(pos);
    return data_[pos];
  };
  reference front() noexcept { return data_[0]; }
  const_reference front() const noexcept { return data_[0]; }
  reference back() noexcept { return data_[size_ - 1]; }
  const_reference back() const noexcept { return data_[size_ - 1]; }
  T *data() noexcept { return data_; }
  const T *data() const noexcept { return data_; }

  iterator begin() noexcept { return data_; }
  const_iterator begin() const noexcept { return data_; }
  const_iterator cbegin() const noexcept { return data_; }
  iterator end() noexcept { return data_ + size_; }
  const_iterator end() const noexcept { return data_ + size_; }
  const_iterator cend() const noexcept { return data_ + size_; }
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

  [[nodiscard]] bool empty() const noexcept { return size_ == 0; };
  size_type size() const noexcept { return size_; };
  size_type max_size() const noexcept {
    return alloc_traits::max_size(alloc_);
  };
  size_type capacity() const noexcept { return capacity_; };
  void reserve(size_type new_cap) {
    if (new_cap <= capacity_) {
      return;
    }
    allocation_guard guard(alloc_, new_cap);
    if (size_ > 0) {
      uninitialized_relocate(data_, data_ + size_, guard.ptr);
      guard.constructed = size_;
    }
    destroy_and_deallocate();
    data_ = std::move(guard.release());
    capacity_ = new_cap;
  };

  void clear() noexcept {
    dsa::destroy(data_, data_ + size_);
    size_ = 0;
  }
  template <typename... Args> reference emplace_back(Args &&...args) {
    return *iterator_insert(cend(), std::forward<Args>(args)...);
  }
  void push_back(const T &value) { iterator_insert(cend(), value); }
  void push_back(T &&value) { iterator_insert(cend(), std::move(value)); }

  void pop_back() noexcept {
    assert(!empty());
    --size_;
    dsa::destroy_at(data_ + size_); // destory size_ - 1 and decrement size_
  }
  iterator insert(const_iterator pos, const T &value) {
    return iterator_insert(pos, value);
  }
  iterator insert(const_iterator pos, T &&value) {
    return iterator_insert(pos, std::move(value));
  }
  template <typename... Args>
  iterator emplace(const_iterator pos, Args &&...args) {
    return iterator_insert(pos, std::forward<Args>(args)...);
  }
  iterator erase(const_iterator pos) {
    check_iterator_pos(pos);
    size_type idx = static_cast<size_type>(pos - begin());
    check_index(idx);
    std::move(data_ + idx + 1, data_ + size_, data_ + idx);
    dsa::destroy_at(data_ + size_ - 1);
    --size_;
    return begin() + idx;
  }

  void swap(small_vector &rhs) noexcept(
      (POCS || IAE) && std::is_nothrow_swappable_v<value_type> &&
      std::is_nothrow_move_constructible_v<value_type>) {
    using std::swap;
    if (this == &rhs) {
      return;
    }
    if (!is_inline() && !rhs.is_inline()) {
      swap(data_, rhs.data_);
      swap(size_, rhs.size_);
      swap(capacity_, rhs.capacity_);
    } else if (is_inline() && rhs.is_inline()) {
      if (size_ < rhs.size_) {
        return rhs.swap(*this);
      }
      std::swap_ranges(begin(), begin() + rhs.size_, rhs.begin());
      dsa::uninitialized_move(begin() + rhs.size_, end(), rhs.end());
      dsa::destroy(begin() + rhs.size_, end());
      swap(size_, rhs.size_);
    } else if (is_inline() && !rhs.is_inline()) {
      pointer heap_ptr = rhs.data_;
      size_type heap_size = rhs.size_;
      size_type heap_cap = rhs.capacity_;
      rhs.reset_to_inline();
      dsa::uninitialized_move(begin(), end(), rhs.data_);
      rhs.size_ = size_;
      dsa::destroy(begin(), end());
      data_ = heap_ptr;
      size_ = heap_size;
      capacity_ = heap_cap;
    } else if (!is_inline() && rhs.is_inline()) {
      return rhs.swap(*this);
    }
    if constexpr (POCS) {
      swap(alloc_, rhs.alloc_);
    }
  }

private:
  struct empty_storage {};
  template <size_type N> struct aligned_storage {
    alignas(value_type) std::byte buffer[N * sizeof(value_type)];
  };
  using storage_type = std::conditional_t<inline_capacity == 0, empty_storage,
                                          aligned_storage<inline_capacity>>;
  [[no_unique_address]] storage_type storage_{};
  pointer data_{inline_ptr()};
  size_type size_{0};
  size_type capacity_{inline_capacity};
  [[no_unique_address]] Allocator alloc_{};

  const_pointer inline_ptr() const noexcept {
    if constexpr (inline_capacity == 0) {
      return nullptr;
    } else {
      return std::launder(reinterpret_cast<const_pointer>(storage_.buffer));
    }
  }
  pointer inline_ptr() noexcept {
    if constexpr (inline_capacity == 0) {
      return nullptr;
    } else {
      return std::launder(reinterpret_cast<pointer>(storage_.buffer));
    }
  }
  bool is_inline() const noexcept {
    return inline_capacity > 0 && data_ == inline_ptr();
  }
  void reset_to_inline() noexcept {
    data_ = inline_ptr();
    size_ = 0;
    capacity_ = inline_capacity;
  }
  void check_index(size_type pos) const {
    if (pos >= size_) {
      throw std::out_of_range("dsa::small_vector: index out of range");
    }
  }
  void check_iterator_pos(const_iterator &pos) const {
    if (pos < cbegin() || pos > cend()) {
      throw std::out_of_range("dsa::small_vector: iterator out of range");
    }
  }
  void check_capacity(size_type requested) const {
    if (requested > max_size()) {
      throw std::length_error(
          "dsa::small_vector: requested capacity exceeds max_size");
    }
  }
  size_type max_cap(size_type capacity) {
    return std::max<size_type>(inline_capacity, capacity);
  }
  struct allocation_guard {
    Allocator &alloc;
    pointer ptr = nullptr;
    size_type cap = 0;
    size_type constructed = 0;

    allocation_guard(Allocator &a, size_type cap) : alloc{a}, cap{cap} {
      if (cap > alloc_traits::max_size(alloc)) {
        throw std::length_error(
            "dsa::small_vector: requested capacity exceeds max_size");
      }
      if (cap > 0) {
        ptr = alloc_traits::allocate(alloc, cap);
      }
    }
    allocation_guard(const allocation_guard &a) = delete;
    allocation_guard &operator=(const allocation_guard &a) = delete;

    ~allocation_guard() {
      if (ptr) {
        dsa::destroy(ptr, ptr + constructed);
        alloc_traits::deallocate(alloc, ptr, cap);
      }
    }
    pointer release() {
      constructed = 0;
      cap = 0;
      return std::exchange(ptr, nullptr);
    }
  };
  size_type next_capacity(size_type min_required = 8) const noexcept {
    min_required = std::min({min_required, max_size()});
    if (capacity_ == 0) {
      return min_required;
    }
    if (capacity_ > max_size() / 2) {
      return max_size();
    }
    size_type new_cap = capacity_ * 2;
    return new_cap > min_required ? new_cap : min_required;
  };
  static void uninitialized_relocate(pointer first, pointer last,
                                     pointer dest) {
    if constexpr (std::is_nothrow_move_constructible_v<T> ||
                  !std::is_copy_constructible_v<T>) {
      dsa::uninitialized_move(first, last, dest);
    } else {
      dsa::uninitialized_copy(first, last, dest);
    }
  }
  void destroy_and_deallocate() {
    if (data_) {
      dsa::destroy(data_, data_ + size_);
      if (!is_inline()) {
        alloc_traits::deallocate(alloc_, data_, capacity_);
      }
    }
  }
  void allocate_and_init(const_reference value) {
    if (size_ == 0) {
      return;
    }
    if (size_ <= inline_capacity) {
      size_type i = 0;
      try {
        for (; i < size_; ++i) {
          dsa::construct_at(data_ + i, value);
        }
      } catch (...) {
        dsa::destroy(data_, data_ + i);
        size_ = 0;
        throw;
      }
    } else {
      allocation_guard guard(alloc_, size_);
      for (; guard.constructed < size_; ++guard.constructed) {
        dsa::construct_at(guard.ptr + guard.constructed, value);
      }
      data_ = guard.release();
    }
  }
  void allocate_and_init() {
    if (size_ == 0) {
      return;
    }
    if (size_ <= inline_capacity) {
      size_type i = 0;
      try {
        for (; i < size_; ++i) {
          dsa::construct_at(data_ + i);
        }
      } catch (...) {
        dsa::destroy(data_, data_ + i);
        size_ = 0;
        throw;
      }
    } else {
      allocation_guard guard(alloc_, size_);
      for (; guard.constructed < size_; ++guard.constructed) {
        dsa::construct_at(guard.ptr + guard.constructed);
      }
      data_ = guard.release();
    }
  }
  template <typename InputIt>
  void allocate_and_init(InputIt first, InputIt last) {
    if (size_ == 0) {
      return;
    }
    if (size_ <= inline_capacity) {
      try {
        dsa::uninitialized_copy(first, last, data_);
      } catch (...) {
        size_ = 0;
        throw;
      }
    } else {
      allocation_guard guard(alloc_, size_);
      dsa::uninitialized_copy(first, last, guard.ptr);
      guard.constructed = size_;
      data_ = guard.release();
    }
  }
  template <typename... Args>
  iterator iterator_insert(const_iterator pos, Args &&...value) {
    check_iterator_pos(pos);
    size_type idx = static_cast<size_type>(pos - cbegin());
    if (size_ == capacity_) {
      check_capacity(size_ + 1);
      size_type new_cap = next_capacity();
      allocation_guard guard(alloc_, new_cap);
      dsa::construct_at(guard.ptr + idx, std::forward<Args>(value)...);
      try {
        uninitialized_relocate(data_, data_ + idx, guard.ptr);
      } catch (...) {
        dsa::destroy_at(guard.ptr + idx);
        throw;
      }
      guard.constructed = idx + 1;
      uninitialized_relocate(data_ + idx, data_ + size_, guard.ptr + idx + 1);
      guard.constructed = size_ + 1;
      destroy_and_deallocate();
      data_ = guard.release();
      capacity_ = new_cap;
    } else if (idx == size_) {
      dsa::construct_at(data_ + size_, std::forward<Args>(value)...);
    } else {
      T temp(std::forward<Args>(value)...);
      dsa::construct_at(data_ + size_, std::move(*(data_ + size_ - 1)));
      std::move_backward(data_ + idx, data_ + size_ - 1, data_ + size_);
      *(data_ + idx) = std::move(temp);
    }
    ++size_;
    return begin() + idx;
  }
};

template <typename T, std::size_t InlineCapacity, typename Allocator>
void swap(small_vector<T, InlineCapacity, Allocator> &lhs,
          small_vector<T, InlineCapacity, Allocator>
              &rhs) noexcept(noexcept(lhs.swap(rhs))) {
  lhs.swap(rhs);
}

template <typename T, std::size_t InlineCapacity, typename Allocator>
bool operator==(const small_vector<T, InlineCapacity, Allocator> &lhs,
                const small_vector<T, InlineCapacity, Allocator> &rhs) {
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

} // namespace dsa
