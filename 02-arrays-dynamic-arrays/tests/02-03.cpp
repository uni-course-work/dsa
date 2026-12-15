#include "dsa/01-03-arena_allocator.hpp"
#include "dsa/01-04-pool_allocator.hpp"
#include "dsa/01-05-dsa_allocator.hpp"
#include "dsa/02-03-small_vector.hpp"
#include "test.hpp"

#include <list>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Custom allocator that counts heap allocations/deallocations to verify SBO.
template <typename T> struct CountingAllocator {
  using value_type = T;
  static inline int alloc_calls = 0;
  static inline int dealloc_calls = 0;

  static void reset() {
    alloc_calls = 0;
    dealloc_calls = 0;
  }

  CountingAllocator() noexcept = default;
  template <typename U>
  CountingAllocator(const CountingAllocator<U> &) noexcept {}

  T *allocate(std::size_t n) {
    ++alloc_calls;
    return static_cast<T *>(
        ::operator new(n * sizeof(T), std::align_val_t(alignof(T))));
  }

  void deallocate(T *p, std::size_t) noexcept {
    if (p) {
      ++dealloc_calls;
      ::operator delete(p, std::align_val_t(alignof(T)));
    }
  }

  template <typename U>
  bool operator==(const CountingAllocator<U> &) const noexcept {
    return true;
  }
};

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

struct NoDefault {
  int x;
  explicit NoDefault(int v) : x(v) {}
  bool operator==(const NoDefault &o) const { return x == o.x; }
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

struct ThrowingCopyAndMove {
  static inline int copy_ops = 0;
  static inline int move_ops = 0;
  static inline int throw_after_copies = -1;
  int id;

  static void reset(int limit = -1) {
    copy_ops = 0;
    move_ops = 0;
    throw_after_copies = limit;
  }

  explicit ThrowingCopyAndMove(int v) : id(v) {}
  ThrowingCopyAndMove(const ThrowingCopyAndMove &o) : id(o.id) {
    if (throw_after_copies >= 0 && copy_ops >= throw_after_copies) {
      throw std::runtime_error("copy failed");
    }
    ++copy_ops;
  }
  ThrowingCopyAndMove(ThrowingCopyAndMove &&o) : id(o.id) { ++move_ops; }
  ThrowingCopyAndMove &operator=(const ThrowingCopyAndMove &) = default;
  ThrowingCopyAndMove &operator=(ThrowingCopyAndMove &&) = default;
};

} // namespace

TEST_CASE(
    "small_vector: inline storage uses zero heap allocations until spill") {
  CountingAllocator<int>::reset();
  {
    dsa::small_vector<int, 4, CountingAllocator<int>> v;
    REQUIRE(v.empty());
    REQUIRE_EQ(v.size(), 0u);
    REQUIRE_EQ(v.capacity(), 4u);
    REQUIRE_EQ(CountingAllocator<int>::alloc_calls, 0);

    v.push_back(10);
    v.push_back(20);
    v.push_back(30);
    v.push_back(40);
    REQUIRE_EQ(v.size(), 4u);
    REQUIRE_EQ(v.capacity(), 4u);
    REQUIRE_EQ(CountingAllocator<int>::alloc_calls, 0);

    // 5th element triggers spill to heap
    int *old_inline_ptr = v.data();
    v.push_back(50);
    REQUIRE_EQ(v.size(), 5u);
    REQUIRE(v.capacity() > 4u);
    REQUIRE(v.data() != old_inline_ptr);
    REQUIRE_EQ(CountingAllocator<int>::alloc_calls, 1);
    REQUIRE_EQ(CountingAllocator<int>::dealloc_calls, 0);

    // Popping back down does NOT deallocate or return to inline
    v.pop_back();
    v.pop_back();
    REQUIRE_EQ(v.size(), 3u);
    REQUIRE(v.capacity() > 4u);
    REQUIRE_EQ(CountingAllocator<int>::dealloc_calls, 0);
  }
  REQUIRE_EQ(CountingAllocator<int>::dealloc_calls, 1);
}

TEST_CASE("small_vector: InlineCapacity == 0 behaves as dynamic vector") {
  CountingAllocator<int>::reset();
  {
    dsa::small_vector<int, 0, CountingAllocator<int>> v;
    REQUIRE(v.empty());
    REQUIRE_EQ(v.capacity(), 0u);
    REQUIRE_EQ(v.data(), nullptr);
    REQUIRE_EQ(CountingAllocator<int>::alloc_calls, 0);

    v.push_back(1);
    v.push_back(2);
    REQUIRE_EQ(v.size(), 2u);
    REQUIRE_EQ(v[0], 1);
    REQUIRE_EQ(v[1], 2);
    REQUIRE_EQ(CountingAllocator<int>::alloc_calls, 1);

    dsa::small_vector<int, 0, CountingAllocator<int>> moved(std::move(v));
    REQUIRE(v.empty());
    REQUIRE_EQ(v.data(), nullptr);
    REQUIRE_EQ(moved.size(), 2u);
    REQUIRE_EQ(moved[1], 2);
  }
  REQUIRE_EQ(CountingAllocator<int>::dealloc_calls, 1);
}

TEST_CASE("small_vector: constructors, lifetimes, and deep copy vs move") {
  LifetimeTracker::reset();
  {
    dsa::small_vector<NoDefault, 3> nd(2, NoDefault{7});
    REQUIRE_EQ(nd.size(), 2u);
    REQUIRE_EQ(nd.capacity(), 3u);
    REQUIRE_EQ(nd[1].x, 7);

    std::list<int> lst = {1, 2, 3, 4, 5};
    dsa::small_vector<int, 3> spilled_from_range(lst.begin(), lst.end());
    REQUIRE_EQ(spilled_from_range.size(), 5u);
    REQUIRE_EQ(spilled_from_range[4], 5);

    // Inline move constructor leaves source empty and tracks lifetimes
    dsa::small_vector<LifetimeTracker, 4> a;
    a.emplace_back(10);
    a.emplace_back(20);
    REQUIRE_EQ(LifetimeTracker::live_count, 2);

    dsa::small_vector<LifetimeTracker, 4> b(std::move(a));
    REQUIRE_EQ(LifetimeTracker::live_count, 2);
    REQUIRE(a.empty());
    REQUIRE_EQ(b.size(), 2u);
    REQUIRE_EQ(b[0].value, 10);
    REQUIRE_EQ(b[1].value, 20);

    // Spilled move constructor steals heap buffer and resets source to inline
    b.emplace_back(30);
    b.emplace_back(40);
    b.emplace_back(50);
    REQUIRE_EQ(LifetimeTracker::live_count, 5);

    dsa::small_vector<LifetimeTracker, 4> c(std::move(b));
    REQUIRE_EQ(LifetimeTracker::live_count, 5);
    REQUIRE(b.empty());
    REQUIRE_EQ(b.capacity(), 4u);
    REQUIRE_EQ(c.size(), 5u);
    REQUIRE_EQ(c[4].value, 50);
  }
  REQUIRE_EQ(LifetimeTracker::live_count, 0);
}
TEST_CASE("small_vector: copy and move assignment across inline and heap") {
  dsa::small_vector<std::string, 2> inline_src{"a", "b"};
  dsa::small_vector<std::string, 2> heap_src{"one", "two", "three", "four"};

  // Inline -> inline copy assignment
  dsa::small_vector<std::string, 2> target{"x"};
  target = inline_src;
  REQUIRE_EQ(target, inline_src);
  REQUIRE_EQ(target.capacity(), 2u);

  // Heap -> inline copy assignment (spills target)
  target = heap_src;
  REQUIRE_EQ(target, heap_src);
  REQUIRE_EQ(target.size(), 4u);

  // Inline -> heap copy assignment (reuses target's heap buffer)
  std::size_t prev_cap = target.capacity();
  target = inline_src;
  REQUIRE_EQ(target, inline_src);
  REQUIRE_EQ(target.capacity(), prev_cap);

  // Self copy-assignment & self move-assignment
  target = target;
  REQUIRE_EQ(target, inline_src);

  // Move assignment from inline source leaves source empty
  dsa::small_vector<std::string, 2> m1{"keep"};
  m1 = std::move(inline_src);
  REQUIRE_EQ(m1.size(), 2u);
  REQUIRE_EQ(m1[1], "b");
  REQUIRE(inline_src.empty());

  // Move assignment from heap source steals buffer and resets source to inline
  dsa::small_vector<std::string, 2> m2;
  m2 = std::move(heap_src);
  REQUIRE_EQ(m2.size(), 4u);
  REQUIRE_EQ(m2[3], "four");
  REQUIRE(heap_src.empty());
  REQUIRE_EQ(heap_src.capacity(), 2u);

  // Initializer list assignment
  m2 = {"only"};
  REQUIRE_EQ(m2.size(), 1u);
  REQUIRE_EQ(m2[0], "only");
}

TEST_CASE("small_vector: swap covers all 4 inline/heap combinations") {
  // 1. Both inline (different sizes)
  dsa::small_vector<std::string, 4> in1{"a", "b", "c"};
  dsa::small_vector<std::string, 4> in2{"x"};
  in1.swap(in2);
  REQUIRE_EQ(in1.size(), 1u);
  REQUIRE_EQ(in1[0], "x");
  REQUIRE_EQ(in2.size(), 3u);
  REQUIRE_EQ(in2[2], "c");

  // 2. Inline <-> Heap (both directions)
  dsa::small_vector<std::string, 2> in_small{"s1", "s2"};
  dsa::small_vector<std::string, 2> heap_big{"h1", "h2", "h3", "h4"};
  in_small.swap(heap_big);
  REQUIRE_EQ(in_small.size(), 4u);
  REQUIRE_EQ(in_small[3], "h4");
  REQUIRE_EQ(heap_big.size(), 2u);
  REQUIRE_EQ(heap_big.capacity(), 2u);
  REQUIRE_EQ(heap_big[1], "s2");

  // Swap back (Heap <-> Inline)
  in_small.swap(heap_big);
  REQUIRE_EQ(in_small.size(), 2u);
  REQUIRE_EQ(in_small.capacity(), 2u);
  REQUIRE_EQ(heap_big.size(), 4u);
  REQUIRE_EQ(heap_big[0], "h1");

  // 3. Both heap
  dsa::small_vector<std::string, 2> heap_other{"p1", "p2", "p3"};
  std::string *ptr_big = heap_big.data();
  std::string *ptr_other = heap_other.data();
  swap(heap_big, heap_other);
  REQUIRE_EQ(heap_big.data(), ptr_other);
  REQUIRE_EQ(heap_other.data(), ptr_big);
  REQUIRE_EQ(heap_big.size(), 3u);
  REQUIRE_EQ(heap_other.size(), 4u);
}

TEST_CASE("small_vector: insert, emplace, erase, reserve, and self-aliasing") {
  dsa::small_vector<std::string, 2> v;
  v.insert(v.begin(), "b");
  v.insert(v.end(), "d");
  REQUIRE_EQ(v.capacity(), 2u);

  // Insert causing spill from inline to heap
  auto it = v.insert(v.begin() + 1, "c");
  REQUIRE_EQ(*it, "c");
  REQUIRE_EQ(v.size(), 3u);
  REQUIRE(v.capacity() > 2u);

  // Self-aliasing insert & push_back across spill boundary
  v.insert(v.begin(), v[0]);
  REQUIRE_EQ(v[0], "b");
  REQUIRE_EQ(v[1], "b");

  while (v.size() < v.capacity()) {
    v.push_back("pad");
  }
  std::string self_val = v[0];
  v.push_back(v[0]);
  REQUIRE_EQ(v.back(), self_val);

  // Erase & checked at()
  auto next_it = v.erase(v.begin());
  REQUIRE_EQ(*next_it, "b");

  bool threw_oob = false;
  try {
    (void)v.at(v.size());
  } catch (const std::out_of_range &) {
    threw_oob = true;
  }
  REQUIRE(threw_oob);
}

TEST_CASE("small_vector: exception safety and move-only types") {
  ThrowingCopyAndMove::reset();
  {
    dsa::small_vector<ThrowingCopyAndMove, 2> v;
    v.emplace_back(1);
    v.emplace_back(2);
    REQUIRE_EQ(ThrowingCopyAndMove::copy_ops, 0);
    REQUIRE_EQ(ThrowingCopyAndMove::move_ops, 0);

    // Spilling from inline to heap must COPY when move is not noexcept
    v.emplace_back(3);
    REQUIRE_EQ(ThrowingCopyAndMove::move_ops, 0);
    REQUIRE_EQ(ThrowingCopyAndMove::copy_ops, 2);

    // Strong exception guarantee if copy throws during reallocation
    while (v.size() < v.capacity()) {
      v.emplace_back(9);
    }
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();
    ThrowingCopyAndMove::reset(/*limit=*/1);
    bool threw = false;
    try {
      v.emplace_back(99);
    } catch (const std::runtime_error &) {
      threw = true;
    }
    REQUIRE(threw);
    REQUIRE_EQ(v.size(), old_size);
    REQUIRE_EQ(v.capacity(), old_cap);
  }

  dsa::small_vector<MoveOnly, 2> mo;
  mo.emplace_back(1);
  mo.emplace_back(2);
  mo.emplace_back(3); // spills move-only elements
  REQUIRE_EQ(mo[0].x, 1);
  REQUIRE_EQ(mo[2].x, 3);
}

TEST_CASE("small_vector: custom arena_allocator and pool_allocator backends") {
  dsa::arena_allocator arena(4096);
  dsa::dsa_allocator<int> arena_alloc(arena);
  dsa::small_vector<int, 4, dsa::dsa_allocator<int>> v(arena_alloc);

  for (int i = 0; i < 20; ++i) {
    v.push_back(i);
  }
  REQUIRE_EQ(v.size(), 20u);
  REQUIRE_EQ(v[19], 19);

  // Pool backend: inline holds 2 elements without allocating, 3rd spills ->
  // max_size() == 1 -> throws
  dsa::pool_allocator pool(sizeof(int), alignof(int), 4);
  dsa::dsa_allocator<int> pool_alloc(pool);
  dsa::small_vector<int, 2, dsa::dsa_allocator<int>> pv(pool_alloc);
  pv.push_back(10);
  pv.push_back(20);
  REQUIRE_EQ(pv.size(), 2u);

  bool threw_length = false;
  try {
    pv.push_back(30);
  } catch (const std::length_error &) {
    threw_length = true;
  }
  REQUIRE(threw_length);
}

TEST_CASE("small_vector: stress inline spill, growth, copy, and move") {
  constexpr std::size_t count = 50'000;
  dsa::small_vector<int, 8> values;

  for (std::size_t i = 0; i < count; ++i) {
    values.push_back(static_cast<int>(i * 3));
  }

  REQUIRE_EQ(values.size(), count);
  REQUIRE(values.capacity() >= count);
  REQUIRE_EQ(values.front(), 0);
  REQUIRE_EQ(values.back(), static_cast<int>((count - 1) * 3));
  for (std::size_t i = 0; i < count; i += 997) {
    REQUIRE_EQ(values[i], static_cast<int>(i * 3));
  }

  dsa::small_vector<int, 8> copy(values);
  REQUIRE_EQ(copy, values);
  dsa::small_vector<int, 8> moved(std::move(copy));
  REQUIRE(copy.empty());
  REQUIRE_EQ(moved.size(), count);
  REQUIRE_EQ(moved[count / 2], static_cast<int>((count / 2) * 3));
  REQUIRE_EQ(moved.back(), values.back());
}
