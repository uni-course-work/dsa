#include "test.hpp"
#include <dsa/02-01-array.hpp>

#include <cstddef>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

TEST_CASE("aggregate initialization, size, and element access") {
  dsa::array<int, 3> a{{4, 7, 9}};

  REQUIRE_EQ(a.size(), 3u);
  REQUIRE(!a.empty());
  REQUIRE_EQ(a[0], 4);
  REQUIRE_EQ(a[1], 7);
  REQUIRE_EQ(a[2], 9);
  REQUIRE_EQ(a.front(), 4);
  REQUIRE_EQ(a.back(), 9);
  REQUIRE_EQ(a.data(), &a[0]);

  a[1] = 70;
  REQUIRE_EQ(a.at(1), 70);
}

TEST_CASE("checked at throws out_of_range on invalid index") {
  dsa::array<int, 2> a{{10, 20}};
  const auto &ca = a;

  bool caught_non_const = false;
  bool caught_const = false;

  try {
    (void)a.at(2);
  } catch (const std::out_of_range &) {
    caught_non_const = true;
  }

  try {
    (void)ca.at(5);
  } catch (const std::out_of_range &) {
    caught_const = true;
  }

  REQUIRE(caught_non_const);
  REQUIRE(caught_const);
}

TEST_CASE("iterators traverse elements and match distance") {
  dsa::array<int, 4> a{{1, 2, 3, 4}};
  REQUIRE_EQ(a.end() - a.begin(), 4);

  int sum = 0;
  for (int x : a) {
    sum += x;
  }
  REQUIRE_EQ(sum, 10);

  const auto &ca = a;
  REQUIRE_EQ(ca.end() - ca.begin(), 4);
  REQUIRE_EQ(*ca.begin(), 1);
}

TEST_CASE("zero-sized array is valid, empty, and throws on at") {
  dsa::array<int, 0> empty_arr{};

  REQUIRE_EQ(empty_arr.size(), 0u);
  REQUIRE(empty_arr.empty());
  REQUIRE(empty_arr.begin() == empty_arr.end());
  REQUIRE_EQ(empty_arr.end() - empty_arr.begin(), 0);
  REQUIRE(empty_arr.data() == nullptr);

  bool caught = false;
  try {
    (void)empty_arr.at(0);
  } catch (const std::out_of_range &) {
    caught = true;
  }
  REQUIRE(caught);
}

TEST_CASE("tuple interoperability, std::get, structured bindings, and constexpr") {
  using Arr = dsa::array<int, 3>;
  static_assert(std::is_aggregate_v<Arr>);
  static_assert(std::tuple_size_v<Arr> == 3);
  static_assert(std::is_same_v<std::tuple_element_t<1, Arr>, int>);

  constexpr Arr ca{{4, 7, 9}};
  static_assert(dsa::get<1>(ca) == 7);
  static_assert(ca.end() - ca.begin() == 3);

  Arr a{{4, 7, 9}};
  REQUIRE_EQ(dsa::get<1>(a), 7);
  dsa::get<1>(a) = 42;
  REQUIRE_EQ(a[1], 42);

  auto [x, y, z] = a;
  REQUIRE_EQ(x, 4);
  REQUIRE_EQ(y, 42);
  REQUIRE_EQ(z, 9);

  int moved = dsa::get<2>(std::move(a));
  REQUIRE_EQ(moved, 9);
}

TEST_CASE("stress fixed array traversal and indexed access") {
  constexpr std::size_t count = 4096;
  dsa::array<std::size_t, count> values{};

  std::size_t sum = 0;
  for (std::size_t i = 0; i < count; ++i) {
    values[i] = i;
    sum += values[i];
  }

  REQUIRE_EQ(values.size(), count);
  REQUIRE_EQ(values.data() + count, values.end());
  REQUIRE_EQ(values.front(), 0u);
  REQUIRE_EQ(values.back(), count - 1);
  REQUIRE_EQ(values.at(count / 2), count / 2);
  REQUIRE_EQ(sum, (count - 1) * count / 2);
}
