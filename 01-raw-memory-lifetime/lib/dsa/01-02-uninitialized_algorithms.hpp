#pragma once

#include <memory>
#include <type_traits>
#include <utility>
namespace dsa {
template <typename T, typename... Args>
T *construct_at(T *memory, Args &&...args) {
  if (!memory) {
    return nullptr;
  }
  return ::new (const_cast<void *>(static_cast<const volatile void *>(memory)))
      T(std::forward<Args>(args)...);
}

template <typename T> constexpr void destroy_at(T *ptr) {
  if (!ptr) {
    return;
  }
  if constexpr (std::is_array_v<T>) {
    for (auto &x : *ptr) {
      destroy_at(std::addressof(x));
    }
  } else {
    ptr->~T();
  }
}
template <typename ForwardIt>
constexpr void destroy(ForwardIt first, ForwardIt last) {
  for (auto itr = first; itr != last; ++itr) {
    dsa::destroy_at(std::addressof(*itr));
  }
}
template <typename inputIt, typename NoThrowForwardIt>
NoThrowForwardIt uninitialized_copy(inputIt first, inputIt last,
                                    NoThrowForwardIt out_first) {
  auto current = out_first;
  try {
    for (auto itr = first; itr != last; ++itr) {
      dsa::construct_at(std::addressof(*current), *itr);
      ++current;
    }
  } catch (...) {
    while (current != out_first) {
      --current;
      dsa::destroy_at(std::addressof(*current));
    }
    throw;
  }
  return current;
}

template <typename inputIt, typename NoThrowForwardIt>
NoThrowForwardIt uninitialized_move(inputIt first, inputIt last,
                                    NoThrowForwardIt out_first) {
  auto current = out_first;
  try {
    for (auto itr = first; itr != last; ++itr) {
      dsa::construct_at(std::addressof(*current), std::move(*itr));
      ++current;
    }
  } catch (...) {
    while (current != out_first) {
      --current;
      dsa::destroy_at(std::addressof(*current));
    }
    throw;
  }
  return current;
}
template <typename NoThrowForwardIt, typename T>
void uninitialized_fill(NoThrowForwardIt first, NoThrowForwardIt last,
                        const T &value) {
  auto current = first;
  try {
    for (auto itr = first; itr != last; ++itr) {
      dsa::construct_at(std::addressof(*current), value);
      ++current;
    }
  } catch (...) {
    while (current != first) {
      --current;
      dsa::destroy_at(std::addressof(*current));
    }
    throw;
  }
}
} // namespace dsa
