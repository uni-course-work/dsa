#include "test.hpp"
#include <dsa/01-01-raw_buffer.hpp>
#include <dsa/01-02-uninitialized_algorithms.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace {
struct Tracked {
  static inline int alive = 0;
  static inline int copy_attempts = 0;
  static inline int throw_on_copy = 0;
  static inline std::vector<int> destroyed;

  int value;

  Tracked() : value(0) { ++alive; }
  explicit Tracked(int value) : value(value) { ++alive; }

  Tracked(const Tracked &other) : value(other.value) {
    ++copy_attempts;
    if (copy_attempts == throw_on_copy) {
      throw std::runtime_error("copy failed");
    }
    ++alive;
  }

  Tracked(Tracked &&other) : value(other.value) {
    other.value = -other.value;
    ++alive;
  }

  Tracked &operator=(const Tracked &) = delete;
  Tracked &operator=(Tracked &&) = delete;

  ~Tracked() {
    --alive;
    destroyed.push_back(value);
  }

  static void reset_observations() {
    copy_attempts = 0;
    throw_on_copy = 0;
    destroyed.clear();
  }
};

struct ThrowingMove {
  static inline int moves = 0;
  static inline int alive = 0;
  static inline std::vector<int> destroyed;

  int value;

  explicit ThrowingMove(int value) : value(value) { ++alive; }
  ThrowingMove(const ThrowingMove &) = delete;
  ThrowingMove(ThrowingMove &&other) : value(other.value) {
    if (++moves == 3) {
      throw std::runtime_error("move failed");
    }
    other.value = -other.value;
    ++alive;
  }
  ~ThrowingMove() {
    --alive;
    destroyed.push_back(value);
  }
};
} // namespace

TEST_CASE("construct_at forwards constructor arguments and returns the object") {
  alignas(Tracked) std::byte storage[sizeof(Tracked)];
  auto *memory = reinterpret_cast<Tracked *>(storage);

  Tracked *constructed = dsa::construct_at(memory, 42);

  REQUIRE(constructed == memory);
  REQUIRE_EQ(constructed->value, 42);
  dsa::destroy_at(constructed);
}

TEST_CASE("construct_at returns null for a null pointer") {
  REQUIRE(dsa::construct_at(static_cast<Tracked *>(nullptr), 42) == nullptr);
}

TEST_CASE("destroy_at ignores null and recursively destroys array elements") {
  Tracked::reset_observations();
  dsa::destroy_at(static_cast<Tracked *>(nullptr));

  using TrackedArray = Tracked[2];
  alignas(TrackedArray) std::byte storage[sizeof(TrackedArray)];
  auto *first = ::new (static_cast<void *>(storage)) Tracked[2]{};
  first[0].value = 3;
  first[1].value = 4;
  auto *array = reinterpret_cast<TrackedArray *>(first);

  dsa::destroy_at(array);

  REQUIRE_EQ(Tracked::destroyed.size(), 2u);
  REQUIRE_EQ(Tracked::destroyed[0], 3);
  REQUIRE_EQ(Tracked::destroyed[1], 4);
}

TEST_CASE("destroy destroys the range in forward order") {
  Tracked::reset_observations();
  dsa::raw_buffer<Tracked> storage(3);
  auto *first = storage.data();
  dsa::construct_at(first, 1);
  dsa::construct_at(first + 1, 2);
  dsa::construct_at(first + 2, 3);

  dsa::destroy(first, first + 3);

  REQUIRE_EQ(Tracked::destroyed.size(), 3u);
  REQUIRE_EQ(Tracked::destroyed[0], 1);
  REQUIRE_EQ(Tracked::destroyed[1], 2);
  REQUIRE_EQ(Tracked::destroyed[2], 3);
}

TEST_CASE("uninitialized_copy constructs each value and returns the output end") {
  Tracked::reset_observations();
  Tracked source[] = {Tracked(5), Tracked(6), Tracked(7)};
  dsa::raw_buffer<Tracked> storage(3);

  auto *end = dsa::uninitialized_copy(source, source + 3, storage.data());

  REQUIRE(end == storage.data() + 3);
  REQUIRE_EQ(storage.data()[0].value, 5);
  REQUIRE_EQ(storage.data()[1].value, 6);
  REQUIRE_EQ(storage.data()[2].value, 7);
  REQUIRE_EQ(source[0].value, 5);
  REQUIRE_EQ(source[1].value, 6);
  REQUIRE_EQ(source[2].value, 7);
  dsa::destroy(storage.data(), end);
}

TEST_CASE("uninitialized_copy leaves an empty output range untouched") {
  dsa::raw_buffer<Tracked> storage(1);

  auto *end = dsa::uninitialized_copy(
      static_cast<const Tracked *>(nullptr),
      static_cast<const Tracked *>(nullptr), storage.data());

  REQUIRE(end == storage.data());
}

TEST_CASE("uninitialized_move leaves an empty output range untouched") {
  Tracked source(14);
  dsa::raw_buffer<Tracked> storage(1);

  auto *end = dsa::uninitialized_move(&source, &source, storage.data());

  REQUIRE(end == storage.data());
  REQUIRE_EQ(source.value, 14);
}

TEST_CASE("uninitialized_copy rolls back in reverse order when copying throws") {
  Tracked::reset_observations();
  Tracked source[] = {Tracked(1), Tracked(2), Tracked(3)};
  dsa::raw_buffer<Tracked> storage(3);
  const int alive_before = Tracked::alive;
  Tracked::throw_on_copy = 3;
  bool caught = false;

  try {
    dsa::uninitialized_copy(source, source + 3, storage.data());
  } catch (const std::runtime_error &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(Tracked::alive, alive_before);
  REQUIRE_EQ(Tracked::destroyed.size(), 2u);
  REQUIRE_EQ(Tracked::destroyed[0], 2);
  REQUIRE_EQ(Tracked::destroyed[1], 1);
  REQUIRE_EQ(source[0].value, 1);
  REQUIRE_EQ(source[1].value, 2);
  REQUIRE_EQ(source[2].value, 3);
}

TEST_CASE("uninitialized_move moves values and returns the output end") {
  Tracked::reset_observations();
  Tracked source[] = {Tracked(8), Tracked(9)};
  dsa::raw_buffer<Tracked> storage(2);

  auto *end = dsa::uninitialized_move(source, source + 2, storage.data());

  REQUIRE(end == storage.data() + 2);
  REQUIRE_EQ(storage.data()[0].value, 8);
  REQUIRE_EQ(storage.data()[1].value, 9);
  REQUIRE_EQ(source[0].value, -8);
  REQUIRE_EQ(source[1].value, -9);
  dsa::destroy(storage.data(), end);
}

TEST_CASE("uninitialized_move rolls back constructed output when moving throws") {
  ThrowingMove::moves = 0;
  ThrowingMove::destroyed.clear();
  ThrowingMove source[] = {ThrowingMove(1), ThrowingMove(2), ThrowingMove(3)};
  dsa::raw_buffer<ThrowingMove> storage(3);
  const int alive_before = ThrowingMove::alive;
  bool caught = false;

  try {
    dsa::uninitialized_move(source, source + 3, storage.data());
  } catch (const std::runtime_error &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(ThrowingMove::alive, alive_before);
  REQUIRE_EQ(ThrowingMove::destroyed.size(), 2u);
  REQUIRE_EQ(ThrowingMove::destroyed[0], 2);
  REQUIRE_EQ(ThrowingMove::destroyed[1], 1);
  REQUIRE_EQ(source[0].value, -1);
  REQUIRE_EQ(source[1].value, -2);
  REQUIRE_EQ(source[2].value, 3);
}

TEST_CASE("uninitialized_fill constructs non-assignable values") {
  Tracked::reset_observations();
  dsa::raw_buffer<Tracked> storage(3);
  Tracked value(11);

  dsa::uninitialized_fill(storage.data(), storage.data() + 3, value);

  REQUIRE_EQ(storage.data()[0].value, 11);
  REQUIRE_EQ(storage.data()[1].value, 11);
  REQUIRE_EQ(storage.data()[2].value, 11);
  dsa::destroy(storage.data(), storage.data() + 3);
}

TEST_CASE("uninitialized_fill rolls back in reverse order when copying throws") {
  Tracked::reset_observations();
  dsa::raw_buffer<Tracked> storage(3);
  Tracked value(12);
  const int alive_before = Tracked::alive;
  Tracked::throw_on_copy = 3;
  bool caught = false;

  try {
    dsa::uninitialized_fill(storage.data(), storage.data() + 3, value);
  } catch (const std::runtime_error &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(Tracked::alive, alive_before);
  REQUIRE_EQ(Tracked::destroyed.size(), 2u);
  REQUIRE_EQ(Tracked::destroyed[0], 12);
  REQUIRE_EQ(Tracked::destroyed[1], 12);
}

TEST_CASE("uninitialized_fill leaves an empty output range untouched") {
  dsa::raw_buffer<Tracked> storage(1);
  Tracked value(13);
  const int alive_before = Tracked::alive;

  dsa::uninitialized_fill(storage.data(), storage.data(), value);

  REQUIRE_EQ(Tracked::alive, alive_before);
}

TEST_CASE("stress uninitialized_copy and destroy over a large range") {
  constexpr std::size_t count = 20'000;
  Tracked::reset_observations();
  Tracked::destroyed.reserve(count * 2);

  std::vector<Tracked> source(count);
  for (std::size_t i = 0; i < count; ++i) {
    source[i].value = static_cast<int>(i);
  }

  dsa::raw_buffer<Tracked> storage(count);
  const int alive_before_copy = Tracked::alive;
  auto *end = dsa::uninitialized_copy(source.begin(), source.end(),
                                      storage.data());

  REQUIRE(end == storage.data() + count);
  REQUIRE_EQ(Tracked::alive, alive_before_copy + static_cast<int>(count));
  for (std::size_t i = 0; i < count; ++i) {
    REQUIRE_EQ(storage.data()[i].value, static_cast<int>(i));
  }

  dsa::destroy(storage.data(), end);
  REQUIRE_EQ(Tracked::alive, alive_before_copy);
  REQUIRE_EQ(Tracked::destroyed.size(), count);
}
