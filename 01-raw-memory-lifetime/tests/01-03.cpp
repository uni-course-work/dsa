#include "test.hpp"
#include <dsa/01-03-arena_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

TEST_CASE("zero-capacity arena starts empty") {
  dsa::arena_allocator arena(0);

  REQUIRE_EQ(arena.capacity(), 0u);
  REQUIRE_EQ(arena.used(), 0u);
  REQUIRE(arena.allocate(0, alignof(std::max_align_t)) == nullptr);
  REQUIRE_EQ(arena.used(), 0u);
}

TEST_CASE("bump allocation advances used and returns writable storage") {
  dsa::arena_allocator arena(64);
  char *first = static_cast<char *>(arena.allocate(3, alignof(char)));
  char *second = static_cast<char *>(arena.allocate(5, alignof(char)));

  REQUIRE(first != nullptr);
  REQUIRE(second != nullptr);
  REQUIRE(second != first);
  first[0] = 'A';
  second[4] = 'Z';
  REQUIRE(first[0] == 'A');
  REQUIRE(second[4] == 'Z');
  REQUIRE_EQ(arena.used(), 8u);
}

TEST_CASE("zero-byte allocation is null and does not change usage") {
  dsa::arena_allocator arena(16);
  REQUIRE(arena.allocate(1, alignof(char)) != nullptr);
  const std::size_t used = arena.used();

  REQUIRE(arena.allocate(0, alignof(char)) == nullptr);
  REQUIRE_EQ(arena.used(), used);
}

TEST_CASE("allocation honors alignment and reports aligned usage") {
  dsa::arena_allocator arena(64);
  REQUIRE(arena.allocate(1, alignof(char)) != nullptr);

  void *aligned = arena.allocate(1, 8);

  REQUIRE(aligned != nullptr);
  REQUIRE(reinterpret_cast<std::uintptr_t>(aligned) % 8 == 0);
  REQUIRE(arena.used() >= 9u);
}

TEST_CASE("maximum alignment is accepted") {
  dsa::arena_allocator arena(64);
  void *allocation = arena.allocate(1, alignof(std::max_align_t));

  REQUIRE(allocation != nullptr);
  REQUIRE(reinterpret_cast<std::uintptr_t>(allocation) %
              alignof(std::max_align_t) == 0);
}

TEST_CASE("invalid alignments throw invalid_argument") {
  dsa::arena_allocator arena(64);

  const std::size_t over_max = alignof(std::max_align_t) * 2;
  bool caught_zero = false;
  bool caught_non_power = false;
  bool caught_over_max = false;

  try {
    arena.allocate(1, 0);
  } catch (const std::invalid_argument &) {
    caught_zero = true;
  }
  try {
    arena.allocate(1, 3);
  } catch (const std::invalid_argument &) {
    caught_non_power = true;
  }
  try {
    arena.allocate(1, over_max);
  } catch (const std::invalid_argument &) {
    caught_over_max = true;
  }

  REQUIRE(caught_zero);
  REQUIRE(caught_non_power);
  REQUIRE(caught_over_max);
  REQUIRE_EQ(arena.used(), 0u);
}

TEST_CASE("exhaustion throws bad_alloc without changing usage") {
  dsa::arena_allocator arena(4);
  REQUIRE(arena.allocate(3, alignof(char)) != nullptr);
  const std::size_t used = arena.used();

  bool caught = false;
  try {
    arena.allocate(2, alignof(char));
  } catch (const std::bad_alloc &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(arena.used(), used);
}

TEST_CASE("aligned exhaustion throws bad_alloc") {
  dsa::arena_allocator arena(16);
  REQUIRE(arena.allocate(1, alignof(char)) != nullptr);
  const std::size_t used = arena.used();

  bool caught = false;
  try {
    arena.allocate(16, 8);
  } catch (const std::bad_alloc &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(arena.used(), used);
}

TEST_CASE("reset restores zero usage") {
  dsa::arena_allocator arena(32);
  void *prior = arena.allocate(7, alignof(char));

  REQUIRE(prior != nullptr);
  REQUIRE(arena.used() == 7);
  arena.reset();
  REQUIRE_EQ(arena.used(), 0u);

  void *reused = arena.allocate(7, alignof(char));
  REQUIRE(reused == prior);
  REQUIRE_EQ(arena.used(), 7u);
}

TEST_CASE("move construction transfers capacity and usage") {
  dsa::arena_allocator source(24);
  void *pointer = source.allocate(4, alignof(char));
  const std::size_t used = source.used();

  dsa::arena_allocator moved(std::move(source));

  REQUIRE_EQ(moved.capacity(), 24u);
  REQUIRE_EQ(moved.used(), used);
  REQUIRE(moved.allocate(1, alignof(char)) != nullptr);
  REQUIRE(pointer != nullptr);
  REQUIRE_EQ(source.capacity(), 0u);
  REQUIRE_EQ(source.used(), 0u);
}

TEST_CASE("move assignment replaces destination and empties source") {
  dsa::arena_allocator destination(8);
  dsa::arena_allocator source(32);
  void *pointer = source.allocate(6, alignof(char));

  destination = std::move(source);

  REQUIRE_EQ(destination.capacity(), 32u);
  REQUIRE_EQ(destination.used(), 6u);
  REQUIRE(destination.allocate(1, alignof(char)) != nullptr);
  REQUIRE(pointer != nullptr);
  REQUIRE_EQ(source.capacity(), 0u);
  REQUIRE_EQ(source.used(), 0u);
}

TEST_CASE("arena allocator is noncopyable and movable") {
  using Arena = dsa::arena_allocator;

  static_assert(!std::is_copy_constructible_v<Arena>);
  static_assert(!std::is_copy_assignable_v<Arena>);
  static_assert(std::is_move_constructible_v<Arena>);
  static_assert(std::is_move_assignable_v<Arena>);
}

TEST_CASE("stress many aligned arena allocations and reset") {
  constexpr std::size_t count = 10'000;
  constexpr std::size_t allocation_size = 16;
  dsa::arena_allocator arena(count * allocation_size);
  std::vector<void *> allocations;
  allocations.reserve(count);

  for (std::size_t i = 0; i < count; ++i) {
    void *allocation = arena.allocate(allocation_size, 16);
    REQUIRE(allocation != nullptr);
    REQUIRE(reinterpret_cast<std::uintptr_t>(allocation) % 16 == 0);
    allocations.push_back(allocation);
  }

  REQUIRE_EQ(arena.used(), count * allocation_size);
  REQUIRE(reinterpret_cast<std::uintptr_t>(allocations.back()) -
              reinterpret_cast<std::uintptr_t>(allocations.front()) ==
          (count - 1) * allocation_size);

  arena.reset();
  REQUIRE_EQ(arena.used(), 0u);
  REQUIRE(arena.allocate(allocation_size, 16) == allocations.front());
}
