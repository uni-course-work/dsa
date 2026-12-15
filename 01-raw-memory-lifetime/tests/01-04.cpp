#include "test.hpp"
#include <dsa/01-04-pool_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <algorithm>
#include <vector>

TEST_CASE("constructor initializes capacity and available counts") {
  dsa::pool_allocator pool(sizeof(int), alignof(int), 4);

  REQUIRE_EQ(pool.capacity(), 4u);
  REQUIRE_EQ(pool.available(), 4u);
}

TEST_CASE("constructor rejects invalid dimensions and alignments") {
  const std::size_t over_max = alignof(std::max_align_t) * 2;
  bool caught_zero_size = false;
  bool caught_zero_count = false;
  bool caught_zero_align = false;
  bool caught_non_power_align = false;
  bool caught_over_max_align = false;

  try {
    dsa::pool_allocator pool(0, alignof(int), 4);
  } catch (const std::invalid_argument &) {
    caught_zero_size = true;
  }
  try {
    dsa::pool_allocator pool(sizeof(int), alignof(int), 0);
  } catch (const std::invalid_argument &) {
    caught_zero_count = true;
  }
  try {
    dsa::pool_allocator pool(sizeof(int), 0, 4);
  } catch (const std::invalid_argument &) {
    caught_zero_align = true;
  }
  try {
    dsa::pool_allocator pool(sizeof(int), 3, 4);
  } catch (const std::invalid_argument &) {
    caught_non_power_align = true;
  }
  try {
    dsa::pool_allocator pool(sizeof(int), over_max, 4);
  } catch (const std::invalid_argument &) {
    caught_over_max_align = true;
  }

  REQUIRE(caught_zero_size);
  REQUIRE(caught_zero_count);
  REQUIRE(caught_zero_align);
  REQUIRE(caught_non_power_align);
  REQUIRE(caught_over_max_align);
}

TEST_CASE("constructor throws length_error on size arithmetic overflow") {
  const std::size_t max_sz = std::numeric_limits<std::size_t>::max();
  bool caught_stride_overflow = false;
  bool caught_total_overflow = false;

  try {
    dsa::pool_allocator pool(max_sz, 8, 1);
  } catch (const std::length_error &) {
    caught_stride_overflow = true;
  }
  try {
    dsa::pool_allocator pool(64, 8, max_sz / 32);
  } catch (const std::length_error &) {
    caught_total_overflow = true;
  }

  REQUIRE(caught_stride_overflow);
  REQUIRE(caught_total_overflow);
}

TEST_CASE("allocate returns distinct aligned writable slots") {
  dsa::pool_allocator pool(1, 1, 3);

  auto *first = static_cast<char *>(pool.allocate());
  auto *second = static_cast<char *>(pool.allocate());
  auto *third = static_cast<char *>(pool.allocate());

  REQUIRE(first != nullptr);
  REQUIRE(second != nullptr);
  REQUIRE(third != nullptr);
  REQUIRE(first != second);
  REQUIRE(second != third);
  REQUIRE(first != third);
  REQUIRE_EQ(pool.available(), 0u);

  *first = 'X';
  *second = 'Y';
  *third = 'Z';
  REQUIRE_EQ(*first, 'X');
  REQUIRE_EQ(*second, 'Y');
  REQUIRE_EQ(*third, 'Z');
}

TEST_CASE("slots honor requested alignment up to max_align_t") {
  const std::size_t align = alignof(std::max_align_t);
  dsa::pool_allocator pool(3, align, 4);

  for (std::size_t i = 0; i < 4; ++i) {
    void *slot = pool.allocate();
    REQUIRE(slot != nullptr);
    REQUIRE_EQ(reinterpret_cast<std::uintptr_t>(slot) % align, 0u);
  }
}

TEST_CASE("exhaustion throws bad_alloc without changing counts") {
  dsa::pool_allocator pool(sizeof(int), alignof(int), 2);
  REQUIRE(pool.allocate() != nullptr);
  REQUIRE(pool.allocate() != nullptr);
  REQUIRE_EQ(pool.available(), 0u);

  bool caught = false;
  try {
    pool.allocate();
  } catch (const std::bad_alloc &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(pool.capacity(), 2u);
  REQUIRE_EQ(pool.available(), 0u);
}

TEST_CASE("deallocate recycles slots and updates available count") {
  dsa::pool_allocator pool(sizeof(int), alignof(int), 2);
  auto *first = static_cast<int *>(pool.allocate());
  auto *second = static_cast<int *>(pool.allocate());
  *first = 10;
  *second = 20;

  pool.deallocate(first);
  REQUIRE_EQ(pool.available(), 1u);

  auto *reused = static_cast<int *>(pool.allocate());
  REQUIRE(reused == first);
  REQUIRE_EQ(pool.available(), 0u);
  *reused = 99;
  REQUIRE_EQ(*second, 20);
  REQUIRE_EQ(*reused, 99);
}

TEST_CASE("deallocate rejects null, foreign, misaligned, and freed pointers") {
  dsa::pool_allocator pool(16, 8, 3);
  dsa::pool_allocator other_pool(16, 8, 3);

  void *slot0 = pool.allocate();
  void *slot1 = pool.allocate();
  void *foreign = other_pool.allocate();
  int stack_var = 42;
  const std::size_t avail_before = pool.available();

  bool caught_null = false;
  bool caught_foreign_pool = false;
  bool caught_stack = false;
  bool caught_misaligned = false;
  bool caught_double_free = false;

  try {
    pool.deallocate(nullptr);
  } catch (const std::invalid_argument &) {
    caught_null = true;
  }
  try {
    pool.deallocate(foreign);
  } catch (const std::invalid_argument &) {
    caught_foreign_pool = true;
  }
  try {
    pool.deallocate(&stack_var);
  } catch (const std::invalid_argument &) {
    caught_stack = true;
  }
  try {
    pool.deallocate(static_cast<std::byte *>(slot0) + 1);
  } catch (const std::invalid_argument &) {
    caught_misaligned = true;
  }

  pool.deallocate(slot1);
  try {
    pool.deallocate(slot1);
  } catch (const std::invalid_argument &) {
    caught_double_free = true;
  }

  REQUIRE(caught_null);
  REQUIRE(caught_foreign_pool);
  REQUIRE(caught_stack);
  REQUIRE(caught_misaligned);
  REQUIRE(caught_double_free);
  REQUIRE_EQ(pool.available(), avail_before + 1);
}

TEST_CASE("pool destruction never runs object destructors") {
  struct Probe {
    int *destroyed_count;
    ~Probe() { ++(*destroyed_count); }
  };

  int destroyed = 0;
  {
    dsa::pool_allocator pool(sizeof(Probe), alignof(Probe), 2);
    void *mem = pool.allocate();
    ::new (mem) Probe{&destroyed};
  }

  REQUIRE_EQ(destroyed, 0);
}

TEST_CASE("move construction transfers ownership and empties source") {
  dsa::pool_allocator source(sizeof(int), alignof(int), 3);
  auto *slot = static_cast<int *>(source.allocate());
  *slot = 77;

  dsa::pool_allocator moved(std::move(source));

  REQUIRE_EQ(moved.capacity(), 3u);
  REQUIRE_EQ(moved.available(), 2u);
  REQUIRE_EQ(*slot, 77);
  REQUIRE_EQ(source.capacity(), 0u);
  REQUIRE_EQ(source.available(), 0u);

  moved.deallocate(slot);
  REQUIRE_EQ(moved.available(), 3u);
}

TEST_CASE("move assignment transfers ownership and empties source") {
  dsa::pool_allocator destination(sizeof(int), alignof(int), 1);
  dsa::pool_allocator source(sizeof(int), alignof(int), 4);
  auto *slot = static_cast<int *>(source.allocate());
  *slot = 55;

  destination = std::move(source);

  REQUIRE_EQ(destination.capacity(), 4u);
  REQUIRE_EQ(destination.available(), 3u);
  REQUIRE_EQ(*slot, 55);
  REQUIRE_EQ(source.capacity(), 0u);
  REQUIRE_EQ(source.available(), 0u);

  destination.deallocate(slot);
  REQUIRE_EQ(destination.available(), 4u);
}

TEST_CASE("pool allocator is noncopyable and movable") {
  using Pool = dsa::pool_allocator;

  static_assert(!std::is_copy_constructible_v<Pool>);
  static_assert(!std::is_copy_assignable_v<Pool>);
  static_assert(std::is_move_constructible_v<Pool>);
  static_assert(std::is_move_assignable_v<Pool>);
}

TEST_CASE("stress exhausts, recycles, and reuses many pool slots") {
  constexpr std::size_t count = 1024;
  dsa::pool_allocator pool(sizeof(std::size_t), alignof(std::size_t), count);
  std::vector<void *> slots;
  slots.reserve(count);

  for (std::size_t i = 0; i < count; ++i) {
    auto *slot = static_cast<std::size_t *>(pool.allocate());
    *slot = i;
    slots.push_back(slot);
  }
  REQUIRE_EQ(pool.available(), 0u);

  for (std::size_t i = 0; i < count; ++i) {
    pool.deallocate(slots[(i * 37) % count]);
  }
  REQUIRE_EQ(pool.available(), count);

  std::vector<unsigned char> reused(count, 0);
  for (std::size_t i = 0; i < count; ++i) {
    void *slot = pool.allocate();
    const auto original = std::find(slots.begin(), slots.end(), slot);
    REQUIRE(original != slots.end());
    const auto index = static_cast<std::size_t>(original - slots.begin());
    REQUIRE_EQ(reused[index], 0);
    reused[index] = 1;
  }

  REQUIRE_EQ(pool.available(), 0u);
}
