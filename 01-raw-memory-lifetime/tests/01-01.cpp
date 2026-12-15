#include "test.hpp"
#include <dsa/01-01-raw_buffer.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace {
int probe_destructor_calls = 0;

struct Probe {
  ~Probe() { ++probe_destructor_calls; }
};
} // namespace

TEST_CASE("zero capacity has no storage") {
  dsa::raw_buffer<int> buffer(0);

  REQUIRE_EQ(buffer.capacity(), 0u);
  REQUIRE(buffer.data() == nullptr);
}

TEST_CASE("capacity and pointer data remain consistent") {
  dsa::raw_buffer<long> buffer(5);

  REQUIRE_EQ(buffer.capacity(), 5u);
  REQUIRE(buffer.data() != nullptr);

  const dsa::raw_buffer<long> &const_buffer = buffer;
  REQUIRE_EQ(const_buffer.capacity(), 5u);
  REQUIRE(const_buffer.data() == buffer.data());
}

TEST_CASE("storage is aligned for the element type") {
  struct alignas(32) Aligned {
    int value;
  };

  dsa::raw_buffer<Aligned> buffer(3);
  const auto address = reinterpret_cast<std::uintptr_t>(buffer.data());

  REQUIRE(address % alignof(Aligned) == 0);
}

TEST_CASE("move construction transfers storage and empties source") {
  dsa::raw_buffer<int> source(4);
  int *const original = source.data();

  dsa::raw_buffer<int> moved(std::move(source));

  REQUIRE(moved.data() == original);
  REQUIRE_EQ(moved.capacity(), 4u);
  REQUIRE(source.data() == nullptr);
  REQUIRE_EQ(source.capacity(), 0u);
}

TEST_CASE("move assignment replaces destination and empties source") {
  dsa::raw_buffer<int> destination(2);
  dsa::raw_buffer<int> source(6);
  int *const original = source.data();

  destination = std::move(source);

  REQUIRE(destination.data() == original);
  REQUIRE_EQ(destination.capacity(), 6u);
  REQUIRE(source.data() == nullptr);
  REQUIRE_EQ(source.capacity(), 0u);
}

TEST_CASE("raw buffer is move-only") {
  using Buffer = dsa::raw_buffer<int>;

  static_assert(!std::is_copy_constructible_v<Buffer>);
  static_assert(!std::is_copy_assignable_v<Buffer>);
  static_assert(std::is_move_constructible_v<Buffer>);
  static_assert(std::is_move_assignable_v<Buffer>);
}

TEST_CASE("byte-size overflow throws length_error") {
  using Oversized = long double;
  const std::size_t capacity =
      std::numeric_limits<std::size_t>::max() / sizeof(Oversized) + 1;

  try {
    dsa::raw_buffer<Oversized> buffer(capacity);
    REQUIRE(false);
  } catch (const std::length_error &) {
    REQUIRE(true);
  }
}

TEST_CASE("impossible allocation throws bad_alloc") {
  try {
    dsa::raw_buffer<unsigned char> buffer(
        std::numeric_limits<std::size_t>::max());
    REQUIRE(false);
  } catch (const std::bad_alloc &) {
    REQUIRE(true);
  }
}

TEST_CASE("destruction does not destroy constructed elements") {
  probe_destructor_calls = 0;
  {
    dsa::raw_buffer<Probe> buffer(1);
    std::construct_at(buffer.data());
  }

  REQUIRE_EQ(probe_destructor_calls, 0);
}

TEST_CASE("stress allocates a large raw byte buffer") {
  constexpr std::size_t bytes = 4 * 1024 * 1024;
  dsa::raw_buffer<std::byte> buffer(bytes);

  REQUIRE_EQ(buffer.capacity(), bytes);
  REQUIRE(buffer.data() != nullptr);
  REQUIRE(reinterpret_cast<std::uintptr_t>(buffer.data()) %
              alignof(std::byte) ==
          0);
}
