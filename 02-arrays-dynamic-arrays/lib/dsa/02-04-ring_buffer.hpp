#pragma once

#include "dsa/01-02-uninitialized_algorithms.hpp"
#include "dsa/01-05-dsa_allocator.hpp"
#include <cassert>
#include <stdexcept>
#include <utility>

namespace dsa {
template <typename T, typename Allocator = dsa_allocator<T>> class ring_buffer {
public:
  using value_type = T;
  using allocator_type = Allocator;
  using size_type = typename std::allocator_traits<Allocator>::size_type;
  using difference_type =
      typename std::allocator_traits<Allocator>::difference_type;
  using reference = value_type &;
  using const_reference = const value_type &;
  using pointer = typename std::allocator_traits<Allocator>::pointer;
  using const_pointer =
      typename std::allocator_traits<Allocator>::const_pointer;
  using alloc_traits = std::allocator_traits<Allocator>;
  static constexpr auto POCCA =
      alloc_traits::propagate_on_container_copy_assignment::value;
  static constexpr auto POCMA =
      alloc_traits::propagate_on_container_move_assignment::value;
  static constexpr auto POCS = alloc_traits::propagate_on_container_swap::value;
  static constexpr auto IAE = alloc_traits::is_always_equal::value;

  explicit ring_buffer(size_type capacity, const Allocator &alloc = Allocator())
      : capacity_{capacity}, alloc_{alloc} {
    if (capacity_ > alloc_traits::max_size(alloc_)) {
      throw std::length_error(
          "dsa::ring_buffer requested capacity exceeds max_size");
    }
    if (capacity == 0) {
      return;
    }
    data_ = alloc_traits::allocate(alloc_, capacity_);
  }
  ring_buffer(const ring_buffer &other)
      : size_{other.size_}, capacity_{other.capacity_},
        alloc_{
            alloc_traits::select_on_container_copy_construction(other.alloc_)} {
    allocation_guard guard(alloc_, capacity_);
    for (; guard.constructed < other.size_; ++guard.constructed) {
      dsa::construct_at(guard.ptr + guard.constructed,
                        other.data_[other.physical_idx(guard.constructed)]);
    }
    data_ = guard.release();
  }
  ring_buffer(const ring_buffer &other, const Allocator &alloc)
      : size_{other.size_}, capacity_{other.capacity_}, alloc_{alloc} {
    allocation_guard guard(alloc_, capacity_);
    for (; guard.constructed < other.size_; ++guard.constructed) {
      dsa::construct_at(guard.ptr + guard.constructed,
                        other.data_[other.physical_idx(guard.constructed)]);
    }
    data_ = guard.release();
  }
  ring_buffer(ring_buffer &&other) noexcept
      : data_{std::exchange(other.data_, nullptr)},
        head_{std::exchange(other.head_, 0)},
        size_{std::exchange(other.size_, 0)},
        capacity_{std::exchange(other.capacity_, 0)},
        alloc_{std::move(other.alloc_)} {};
  ring_buffer(ring_buffer &&other, const Allocator &alloc) : alloc_{alloc} {
    if (alloc == other.alloc_) {
      data_ = std::exchange(other.data_, nullptr);
      head_ = std::exchange(other.head_, 0);
      size_ = std::exchange(other.size_, 0);
      capacity_ = std::exchange(other.capacity_, 0);
    } else {
      allocation_guard guard(alloc_, other.capacity_);
      for (; guard.constructed < other.size_; ++guard.constructed) {
        dsa::construct_at(
            guard.ptr + guard.constructed,
            std::move(other.data_[other.physical_idx(guard.constructed)]));
      }
      data_ = guard.release();
      size_ = other.size_;
      capacity_ = other.capacity_;
    }
    other.clear();
  }
  ~ring_buffer() noexcept {
    clear();
    if (data_) {
      alloc_traits::deallocate(alloc_, data_, capacity_);
    }
  }

  ring_buffer &operator=(const ring_buffer &other) {
    if (this != &other) {
      if constexpr (POCCA) {
        if (alloc_ != other.alloc_) {
          clear();
          if (data_) {
            alloc_traits::deallocate(alloc_, data_, capacity_);
          }
          size_ = capacity_ = 0;
          data_ = nullptr;
          head_ = 0;
        }
        alloc_ = other.alloc_;
      }
      if (capacity_ == other.capacity_) {
        clear();
        for (size_type i = 0; i < other.size_; ++i) {
          dsa::construct_at(data_ + i, other.data_[other.physical_idx(i)]);
        }
        head_ = 0;
        size_ = other.size_;
      } else {
        allocation_guard guard(alloc_, other.capacity_);
        for (; guard.constructed < other.size_; ++guard.constructed) {
          dsa::construct_at(guard.ptr + guard.constructed,
                            other.data_[other.physical_idx(guard.constructed)]);
        }
        clear();
        if (data_) {
          alloc_traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = guard.release();
        head_ = 0;
        size_ = other.size_;
        capacity_ = other.capacity_;
      }
    }
    return *this;
  }
  ring_buffer &operator=(ring_buffer &&other) noexcept(POCMA || IAE) {
    if (this != &other) {
      if constexpr (POCMA) {
        clear();
        if (data_) {
          alloc_traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = std::exchange(other.data_, nullptr);
        head_ = std::exchange(other.head_, 0);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
        alloc_ = std::move(other.alloc_);
      } else if (alloc_ == other.alloc_) {
        clear();
        if (data_) {
          alloc_traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = std::exchange(other.data_, nullptr);
        head_ = std::exchange(other.head_, 0);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
      } else {
        allocation_guard guard(alloc_, other.capacity_);
        for (; guard.constructed < other.size_; ++guard.constructed) {
          dsa::construct_at(
              guard.ptr + guard.constructed,
              std::move(other.data_[other.physical_idx(guard.constructed)]));
        }
        clear();
        if (data_) {
          alloc_traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = guard.release();
        head_ = 0;
        size_ = other.size_;
        capacity_ = other.capacity_;
      }
      other.clear();
    }
    return *this;
  }

  allocator_type get_allocator() const noexcept { return alloc_; }

  [[nodiscard]] size_type capacity() const noexcept { return capacity_; }
  [[nodiscard]] size_type size() const noexcept { return size_; }
  [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
  [[nodiscard]] bool full() const noexcept { return size_ == capacity_; }

  reference front() noexcept {
    assert(!empty());
    return data_[head_];
  }
  const_reference front() const noexcept {
    assert(!empty());
    return data_[head_];
  }
  reference back() noexcept {
    assert(!empty());
    return data_[physical_idx(size_ - 1)];
  }
  const_reference back() const noexcept {
    assert(!empty());
    return data_[physical_idx(size_ - 1)];
  }
  reference at(size_type i) {
    if (i >= size_) {
      throw std::out_of_range("dsa::ring_buffer index out of range");
    }
    return data_[physical_idx(i)];
  }
  const_reference at(size_type i) const {
    if (i >= size_) {
      throw std::out_of_range("dsa::ring_buffer index out of range");
    }
    return data_[physical_idx(i)];
  }

  bool try_push_back(const T &value) { return try_emplace_back(value); }
  bool try_push_back(T &&value) { return try_emplace_back(std::move(value)); }
  template <typename... Args> bool try_emplace_back(Args &&...args) {
    if (full()) {
      return false;
    }
    dsa::construct_at(data_ + physical_idx(size_), std::forward<Args>(args)...);
    ++size_;
    return true;
  }
  bool try_push_front(const T &value) { return try_emplace_front(value); }
  bool try_push_front(T &&value) { return try_emplace_front(std::move(value)); }
  template <typename... Args> bool try_emplace_front(Args &&...args) {
    if (full()) {
      return false;
    }
    size_type new_idx = (head_ == 0 ? capacity_ - 1 : head_ - 1);
    dsa::construct_at(data_ + new_idx, std::forward<Args>(args)...);
    head_ = new_idx;
    ++size_;
    return true;
  }
  bool pop_front() noexcept {
    if (empty()) {
      return false;
    }
    dsa::destroy_at(data_ + head_);
    head_ = (head_ + 1) % capacity_;
    --size_;
    return true;
  }
  bool pop_back() noexcept {
    if (empty()) {
      return false;
    }
    dsa::destroy_at(data_ + physical_idx(size_ - 1));
    --size_;
    return true;
  }

  void clear() noexcept {
    for (size_type i = 0; i < size_; ++i) {
      dsa::destroy_at(data_ + physical_idx(i));
    }
    head_ = 0;
    size_ = 0;
  }
  void swap(ring_buffer &other) noexcept(POCS || IAE) {
    using std::swap;
    swap(data_, other.data_);
    swap(head_, other.head_);
    swap(size_, other.size_);
    swap(capacity_, other.capacity_);
    if constexpr (POCS) {
      swap(alloc_, other.alloc_);
    }
  }

private:
  pointer data_ = nullptr;
  size_type head_ = 0;
  size_type size_ = 0;
  size_type capacity_ = 0;
  [[no_unique_address]] Allocator alloc_{};

  size_type physical_idx(const size_type logical_idx) const noexcept {
    return (head_ + logical_idx) % capacity_;
  }
  struct allocation_guard {
    Allocator &alloc;
    pointer ptr = nullptr;
    size_type cap = 0;
    size_type constructed = 0;

    allocation_guard(Allocator &a, size_type cap) : alloc{a}, cap{cap} {
      if (cap > alloc_traits::max_size(alloc)) {
        throw std::length_error(
            "dsa::vector: requested capacity exceeds max_size");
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
};
template <typename T, typename Allocator>
void swap(ring_buffer<T, Allocator> &lhs,
          ring_buffer<T, Allocator> &rhs) noexcept(noexcept(lhs.swap(rhs))) {
  lhs.swap(rhs);
}

template <typename T, typename Allocator>
bool operator==(const ring_buffer<T, Allocator> &lhs,
                const ring_buffer<T, Allocator> &rhs) {
  if (lhs.size() != rhs.size()) {
    return false;
  }
  for (typename ring_buffer<T, Allocator>::size_type i = 0; i < lhs.size(); ++i) {
    if (lhs.at(i) != rhs.at(i)) {
      return false;
    }
  }
  return true;
}
} // namespace dsa
