#include "dsa/01-03-arena_allocator.hpp"
#include "dsa/01-04-pool_allocator.hpp"
#include "dsa/01-05-dsa_allocator.hpp"
#include "dsa/02-04-ring_buffer.hpp"
#include "test.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

struct LifetimeTracker {
  static inline int live_count = 0;
  int value;

  static void reset() { live_count = 0; }

  LifetimeTracker() : value(0) { ++live_count; }
  explicit LifetimeTracker(int v) : value(v) { ++live_count; }
  LifetimeTracker(const LifetimeTracker &o) : value(o.value) { ++live_count; }
  LifetimeTracker(LifetimeTracker &&o) noexcept : value(o.value) {
    o.value = -1;
    ++live_count;
  }
  LifetimeTracker &operator=(const LifetimeTracker &) = default;
  LifetimeTracker &operator=(LifetimeTracker &&o) noexcept {
    value = o.value;
    o.value = -1;
    return *this;
  }
  ~LifetimeTracker() { --live_count; }
  bool operator==(const LifetimeTracker &o) const { return value == o.value; }
};

struct MoveOnly {
  int x;
  explicit MoveOnly(int v) : x(v) {}
  MoveOnly(const MoveOnly &) = delete;
  MoveOnly &operator=(const MoveOnly &) = delete;
  MoveOnly(MoveOnly &&o) noexcept : x(o.x) { o.x = -1; }
  MoveOnly &operator=(MoveOnly &&o) noexcept {
    x = o.x;
    o.x = -1;
    return *this;
  }
};

} // namespace

TEST_CASE("ring_buffer: capacity zero is always empty and full") {
  dsa::ring_buffer<int> q(0);
  REQUIRE_EQ(q.capacity(), 0u);
  REQUIRE_EQ(q.size(), 0u);
  REQUIRE(q.empty());
  REQUIRE(q.full());

  REQUIRE(!q.try_push_back(1));
  REQUIRE(!q.try_push_front(2));
  REQUIRE(!q.pop_front());
  REQUIRE(!q.pop_back());

  bool threw = false;
  try {
    (void)q.at(0);
  } catch (const std::out_of_range &) {
    threw = true;
  }
  REQUIRE(threw);
}

TEST_CASE("ring_buffer: circular wrap-around push/pop front and back") {
  dsa::ring_buffer<int> q(4);
  REQUIRE_EQ(q.capacity(), 4u);
  REQUIRE(q.empty());
  REQUIRE(!q.full());

  // Push back to full, verify rejection when full
  REQUIRE(q.try_push_back(10));
  REQUIRE(q.try_push_back(20));
  REQUIRE(q.try_push_back(30));
  REQUIRE(q.try_push_back(40));
  REQUIRE(q.full());
  REQUIRE(!q.try_push_back(50));
  REQUIRE(!q.try_push_front(5));
  REQUIRE_EQ(q.size(), 4u);

  // Pop two from front and wrap around with push_back
  REQUIRE(q.pop_front());
  REQUIRE(q.pop_front());
  REQUIRE_EQ(q.size(), 2u);
  REQUIRE_EQ(q.front(), 30);
  REQUIRE_EQ(q.back(), 40);

  REQUIRE(q.try_push_back(50));
  REQUIRE(q.try_push_back(60));
  REQUIRE(q.full());
  REQUIRE_EQ(q.at(0), 30);
  REQUIRE_EQ(q.at(1), 40);
  REQUIRE_EQ(q.at(2), 50);
  REQUIRE_EQ(q.at(3), 60);

  // Pop from back and push to front (wrapping head_ backward across 0)
  REQUIRE(q.pop_back());
  REQUIRE(q.pop_back());
  REQUIRE_EQ(q.back(), 40);

  REQUIRE(q.try_push_front(20));
  REQUIRE(q.try_push_front(10));
  REQUIRE(q.full());
  REQUIRE_EQ(q.front(), 10);
  REQUIRE_EQ(q.back(), 40);
  for (std::size_t i = 0; i < 4; ++i) {
    REQUIRE_EQ(q.at(i), static_cast<int>((i + 1) * 10));
  }

  // Checked at() out of range
  bool threw_oob = false;
  try {
    (void)q.at(4);
  } catch (const std::out_of_range &) {
    threw_oob = true;
  }
  REQUIRE(threw_oob);
}
TEST_CASE("ring_buffer: wrapped object lifetimes, copy, move, and swap") {
  LifetimeTracker::reset();
  {
    dsa::ring_buffer<LifetimeTracker> rb(4);
    rb.try_push_back(LifetimeTracker(1));
    rb.try_push_back(LifetimeTracker(2));
    rb.try_push_back(LifetimeTracker(3));
    REQUIRE(rb.pop_front());
    rb.try_push_back(LifetimeTracker(4));
    rb.try_push_back(LifetimeTracker(5)); // wrapped around!
    REQUIRE_EQ(LifetimeTracker::live_count, 4);
    REQUIRE_EQ(rb.front().value, 2);
    REQUIRE_EQ(rb.back().value, 5);

    // Deep copy unwraps logically and preserves source
    dsa::ring_buffer<LifetimeTracker> copy_rb(rb);
    REQUIRE_EQ(LifetimeTracker::live_count, 8);
    REQUIRE_EQ(copy_rb, rb);

    // Move constructor
    dsa::ring_buffer<LifetimeTracker> move_rb(std::move(copy_rb));
    REQUIRE_EQ(LifetimeTracker::live_count, 8);
    REQUIRE(copy_rb.empty());
    REQUIRE_EQ(copy_rb.capacity(), 0u);
    REQUIRE_EQ(move_rb, rb);

    // Swap
    dsa::ring_buffer<LifetimeTracker> other(2);
    other.try_push_back(LifetimeTracker(99));
    swap(move_rb, other);
    REQUIRE_EQ(move_rb.size(), 1u);
    REQUIRE_EQ(move_rb.front().value, 99);
    REQUIRE_EQ(other.size(), 4u);
    REQUIRE_EQ(other.back().value, 5);

    other.clear();
    REQUIRE_EQ(LifetimeTracker::live_count, 5);
  }
  REQUIRE_EQ(LifetimeTracker::live_count, 0);
}

TEST_CASE("ring_buffer: move-only types and custom allocators") {
  dsa::ring_buffer<MoveOnly> mo(3);
  REQUIRE(mo.try_push_back(MoveOnly(10)));
  REQUIRE(mo.try_push_front(MoveOnly(5)));
  REQUIRE(mo.try_push_back(MoveOnly(20)));
  REQUIRE(!mo.try_push_back(MoveOnly(30)));
  REQUIRE_EQ(mo.front().x, 5);
  REQUIRE_EQ(mo.at(1).x, 10);
  REQUIRE_EQ(mo.back().x, 20);

  dsa::arena_allocator arena(4096);
  dsa::dsa_allocator<int> arena_alloc(arena);
  dsa::ring_buffer<int, dsa::dsa_allocator<int>> aq(5, arena_alloc);
  for (int i = 0; i < 5; ++i) {
    REQUIRE(aq.try_push_back(i * 100));
  }
  REQUIRE(aq.full());
  REQUIRE_EQ(aq.at(3), 300);

  // Pool allocator: 1 slot of size sizeof(int) * 4 -> capacity 1 ring_buffer
  // succeeds, capacity > 1 throws
  dsa::pool_allocator pool(sizeof(int), alignof(int), 4);
  dsa::dsa_allocator<int> pool_alloc(pool);
  dsa::ring_buffer<int, dsa::dsa_allocator<int>> pq(1, pool_alloc);
  REQUIRE(pq.try_push_back(77));
  REQUIRE(!pq.try_push_back(88));

  bool threw_len = false;
  try {
    dsa::ring_buffer<int, dsa::dsa_allocator<int>> too_big(2, pool_alloc);
  } catch (const std::length_error &) {
    threw_len = true;
  }
  REQUIRE(threw_len);
}

TEST_CASE("ring_buffer: stress repeated wrap-around while preserving order") {
  constexpr std::size_t capacity = 1024;
  constexpr int rotations = 50'000;
  dsa::ring_buffer<int> queue(capacity);

  for (std::size_t i = 0; i < capacity; ++i) {
    REQUIRE(queue.try_push_back(static_cast<int>(i)));
  }
  REQUIRE(queue.full());

  for (int i = 0; i < rotations; ++i) {
    REQUIRE(queue.pop_front());
    REQUIRE(queue.try_push_back(static_cast<int>(capacity) + i));
  }

  REQUIRE_EQ(queue.size(), capacity);
  REQUIRE_EQ(queue.front(), rotations);
  REQUIRE_EQ(queue.back(), static_cast<int>(capacity) + rotations - 1);
  for (std::size_t i = 0; i < capacity; ++i) {
    REQUIRE_EQ(queue.at(i), rotations + static_cast<int>(i));
  }
}
