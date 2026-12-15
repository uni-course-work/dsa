#include "test.hpp"
#include <dsa/01-03-arena_allocator.hpp>
#include <dsa/01-04-pool_allocator.hpp>
#include <dsa/01-05-dsa_allocator.hpp>
#include <dsa/02-02-vector.hpp>

#include <compare>
#include <cstddef>
#include <iterator>
#include <list>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

struct LifetimeTracker {
  static inline int live_count = 0;
  static inline int copy_count = 0;
  static inline int move_count = 0;

  int value;

  static void reset() {
    live_count = 0;
    copy_count = 0;
    move_count = 0;
  }

  LifetimeTracker() : value(0) { ++live_count; }
  explicit LifetimeTracker(int v) : value(v) { ++live_count; }

  LifetimeTracker(const LifetimeTracker &other) : value(other.value) {
    ++live_count;
    ++copy_count;
  }

  LifetimeTracker(LifetimeTracker &&other) noexcept : value(other.value) {
    other.value = -1;
    ++live_count;
    ++move_count;
  }

  LifetimeTracker &operator=(const LifetimeTracker &other) {
    if (this != &other) {
      value = other.value;
      ++copy_count;
    }
    return *this;
  }

  LifetimeTracker &operator=(LifetimeTracker &&other) noexcept {
    if (this != &other) {
      value = other.value;
      other.value = -1;
      ++move_count;
    }
    return *this;
  }

  ~LifetimeTracker() { --live_count; }

  bool operator==(const LifetimeTracker &other) const {
    return value == other.value;
  }
};

struct NoDefault {
  int x;
  explicit NoDefault(int v) : x(v) {}
  bool operator==(const NoDefault &other) const { return x == other.x; }
};

struct MoveOnly {
  int x;
  explicit MoveOnly(int v) : x(v) {}
  MoveOnly(const MoveOnly &) = delete;
  MoveOnly &operator=(const MoveOnly &) = delete;
  MoveOnly(MoveOnly &&other) noexcept : x(other.x) { other.x = -1; }
  MoveOnly &operator=(MoveOnly &&other) noexcept {
    x = other.x;
    other.x = -1;
    return *this;
  }
};

// Copyable type with non-noexcept move -> reallocation must copy (strong
// guarantee).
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

  ThrowingCopyAndMove(const ThrowingCopyAndMove &other) : id(other.id) {
    if (throw_after_copies >= 0 && copy_ops >= throw_after_copies) {
      throw std::runtime_error("copy failed");
    }
    ++copy_ops;
  }

  ThrowingCopyAndMove(ThrowingCopyAndMove &&other) : id(other.id) {
    ++move_ops;
  }

  ThrowingCopyAndMove &operator=(const ThrowingCopyAndMove &) = default;
  ThrowingCopyAndMove &operator=(ThrowingCopyAndMove &&) = default;
};

// Move-only type with non-noexcept move -> must still move on reallocation
// (basic guarantee).
struct ThrowingMoveOnly {
  int id;
  explicit ThrowingMoveOnly(int v) : id(v) {}
  ThrowingMoveOnly(const ThrowingMoveOnly &) = delete;
  ThrowingMoveOnly &operator=(const ThrowingMoveOnly &) = delete;
  ThrowingMoveOnly(ThrowingMoveOnly &&other) : id(other.id) { other.id = -1; }
  ThrowingMoveOnly &operator=(ThrowingMoveOnly &&other) {
    id = other.id;
    other.id = -1;
    return *this;
  }
};

// Single-pass input iterator wrapper to test non-forward iterator construction.
template <typename It> class InputItWrapper {
public:
  using iterator_category = std::input_iterator_tag;
  using iterator_concept = std::input_iterator_tag;
  using value_type = typename std::iterator_traits<It>::value_type;
  using difference_type = std::ptrdiff_t;

  InputItWrapper() = default;
  explicit InputItWrapper(It it) : it_(it) {}

  value_type operator*() const { return *it_; }
  InputItWrapper &operator++() {
    ++it_;
    return *this;
  }
  InputItWrapper operator++(int) {
    auto tmp = *this;
    ++it_;
    return tmp;
  }
  bool operator==(const InputItWrapper &other) const {
    return it_ == other.it_;
  }

private:
  It it_{};
};

} // namespace

TEST_CASE("vector: default, allocator, size, fill, and range constructors") {
  dsa::vector<int> empty_v;
  REQUIRE(empty_v.empty());
  REQUIRE_EQ(empty_v.size(), 0u);
  REQUIRE_EQ(empty_v.capacity(), 0u);
  REQUIRE_EQ(empty_v.data(), nullptr);

  dsa::vector<int> default_elems(4);
  REQUIRE_EQ(default_elems.size(), 4u);
  REQUIRE_EQ(default_elems.capacity(), 4u);
  for (std::size_t i = 0; i < 4; ++i) {
    REQUIRE_EQ(default_elems[i], 0);
  }

  dsa::vector<NoDefault> filled(3, NoDefault{42});
  REQUIRE_EQ(filled.size(), 3u);
  for (const auto &item : filled) {
    REQUIRE_EQ(item.x, 42);
  }

  // Ensure (5, 10) dispatches to count+value constructor, not iterator range.
  dsa::vector<int> five_tens(5, 10);
  REQUIRE_EQ(five_tens.size(), 5u);
  for (int x : five_tens) {
    REQUIRE_EQ(x, 10);
  }

  // Forward iterator range
  std::list<int> src = {10, 20, 30, 40};
  dsa::vector<int> from_fwd(src.begin(), src.end());
  REQUIRE_EQ(from_fwd.size(), 4u);
  REQUIRE_EQ(from_fwd[0], 10);
  REQUIRE_EQ(from_fwd[3], 40);

  // Single-pass input iterator range
  dsa::vector<int> from_input(InputItWrapper(src.begin()),
                              InputItWrapper(src.end()));
  REQUIRE_EQ(from_input.size(), 4u);
  REQUIRE_EQ(from_input, from_fwd);

  // Initializer list
  dsa::vector<int> from_init{1, 2, 3};
  REQUIRE_EQ(from_init.size(), 3u);
  REQUIRE_EQ(from_init.front(), 1);
  REQUIRE_EQ(from_init.back(), 3);
}

TEST_CASE("vector: equality and three-way lexicographical comparison") {
  dsa::vector<int> values{1, 2};
  dsa::vector<int> equal{1, 2};
  dsa::vector<int> prefix{1};
  dsa::vector<int> greater{1, 3};
  dsa::vector<int> smaller{0, 9};

  REQUIRE(values == equal);
  REQUIRE((values <=> equal) == std::strong_ordering::equal);
  REQUIRE(values != prefix);
  REQUIRE(prefix < values);
  REQUIRE((prefix <=> values) == std::strong_ordering::less);
  REQUIRE(values < greater);
  REQUIRE(greater > values);
  REQUIRE((values <=> greater) == std::strong_ordering::less);
  REQUIRE(values > smaller);
  REQUIRE((values <=> smaller) == std::strong_ordering::greater);
}

TEST_CASE(
    "vector: object lifetime tracking on copy, move, clear, and destroy") {
  LifetimeTracker::reset();
  {
    dsa::vector<LifetimeTracker> v;
    v.emplace_back(1);
    v.emplace_back(2);
    v.emplace_back(3);
    REQUIRE_EQ(LifetimeTracker::live_count, 3);

    dsa::vector<LifetimeTracker> copy_v(v);
    REQUIRE_EQ(LifetimeTracker::live_count, 6);
    REQUIRE_EQ(copy_v[1].value, 2);

    dsa::vector<LifetimeTracker> move_v(std::move(copy_v));
    REQUIRE_EQ(LifetimeTracker::live_count, 6);
    REQUIRE_EQ(copy_v.size(), 0u);
    REQUIRE_EQ(copy_v.data(), nullptr);
    REQUIRE_EQ(move_v[2].value, 3);

    move_v.pop_back();
    REQUIRE_EQ(LifetimeTracker::live_count, 5);

    move_v.clear();
    REQUIRE_EQ(LifetimeTracker::live_count, 3);
    REQUIRE(move_v.empty());
    REQUIRE(move_v.capacity() >= 3u);
  }
  REQUIRE_EQ(LifetimeTracker::live_count, 0);
}

TEST_CASE("vector: copy, move, and initializer_list assignment") {
  dsa::vector<std::string> a{"alpha", "beta", "gamma"};
  dsa::vector<std::string> b{"one"};

  // Reallocating copy assignment
  b = a;
  REQUIRE_EQ(b, a);

  // Non-reallocating copy assignment
  dsa::vector<std::string> c{"x"};
  b = c;
  REQUIRE_EQ(b.size(), 1u);
  REQUIRE_EQ(b[0], "x");
  REQUIRE(b.capacity() >= 3u);

  // Self copy-assignment & move-assignment
  b = b;
  REQUIRE_EQ(b.size(), 1u);
  REQUIRE_EQ(b[0], "x");

  // Move assignment
  dsa::vector<std::string> d;
  d = std::move(a);
  REQUIRE_EQ(d.size(), 3u);
  REQUIRE_EQ(d[2], "gamma");
  REQUIRE(a.empty());

  // Initializer list assignment
  d = {"first", "second"};
  REQUIRE_EQ(d.size(), 2u);
  REQUIRE_EQ(d[0], "first");
  REQUIRE_EQ(d[1], "second");
}
TEST_CASE("vector: element access, checked at(), iterators, and reserve") {
  dsa::vector<int> v{10, 20, 30};
  REQUIRE_EQ(v.front(), 10);
  REQUIRE_EQ(v.back(), 30);
  REQUIRE_EQ(v[1], 20);
  REQUIRE_EQ(v.at(2), 30);
  REQUIRE_EQ(*v.data(), 10);

  bool threw_oob = false;
  try {
    (void)v.at(3);
  } catch (const std::out_of_range &) {
    threw_oob = true;
  }
  REQUIRE(threw_oob);

  // Reverse iterators
  int expected = 30;
  for (auto it = v.rbegin(); it != v.rend(); ++it) {
    REQUIRE_EQ(*it, expected);
    expected -= 10;
  }

  // reserve never shrinks
  v.reserve(20);
  REQUIRE_EQ(v.capacity(), 20u);
  REQUIRE_EQ(v.size(), 3u);
  int *ptr_before = v.data();
  v.reserve(5);
  REQUIRE_EQ(v.capacity(), 20u);
  REQUIRE_EQ(v.data(), ptr_before);

  // Non-reallocating push_back preserves pointers/references
  int &ref0 = v[0];
  v.push_back(40);
  REQUIRE_EQ(&v[0], &ref0);
  REQUIRE_EQ(v.back(), 40);
}

TEST_CASE("vector: insert, emplace, erase, and self-aliasing safety") {
  dsa::vector<std::string> v;
  v.reserve(2); // Force reallocation during inserts

  v.insert(v.begin(), "b");
  v.insert(v.end(), "d");
  // Triggers reallocation on insert in the middle
  auto it = v.insert(v.begin() + 1, "c");
  REQUIRE_EQ(*it, "c");
  REQUIRE_EQ(v.size(), 3u);
  REQUIRE_EQ(v[0], "b");
  REQUIRE_EQ(v[1], "c");
  REQUIRE_EQ(v[2], "d");

  // In-place insert at front
  v.insert(v.begin(), "a");
  REQUIRE_EQ(v.size(), 4u);
  REQUIRE_EQ(v[0], "a");
  REQUIRE_EQ(v[3], "d");

  // Self-aliasing push_back and insert (both in-place and reallocating)
  v.insert(v.begin() + 1, v[0]); // inserts "a" at index 1
  REQUIRE_EQ(v[1], "a");
  while (v.size() < v.capacity()) {
    v.push_back("pad");
  }
  std::string expected_self = v[0];
  v.push_back(v[0]); // reallocating push_back referencing old buffer element
  REQUIRE_EQ(v.back(), expected_self);

  // Erase middle and end
  auto after_erase = v.erase(v.begin() + 1);
  REQUIRE_EQ(*after_erase, "b");
  auto end_erase = v.erase(v.end() - 1);
  REQUIRE_EQ(end_erase, v.end());

  // Out-of-range insert/erase throw std::out_of_range
  bool threw_erase_end = false;
  try {
    (void)v.erase(v.end());
  } catch (const std::out_of_range &) {
    threw_erase_end = true;
  }
  REQUIRE(threw_erase_end);
}

TEST_CASE("vector: exception safety guarantees and move-only support") {
  // 1. Copyable type with non-noexcept move must COPY on reallocation
  ThrowingCopyAndMove::reset();
  {
    dsa::vector<ThrowingCopyAndMove> v;
    v.reserve(2);
    v.emplace_back(1);
    v.emplace_back(2);
    REQUIRE_EQ(ThrowingCopyAndMove::copy_ops, 0);
    REQUIRE_EQ(ThrowingCopyAndMove::move_ops, 0);

    // Next push_back triggers reallocation: should copy (strong guarantee)
    v.emplace_back(3);
    REQUIRE_EQ(ThrowingCopyAndMove::move_ops, 0);
    REQUIRE_EQ(ThrowingCopyAndMove::copy_ops, 2);

    // Force copy to throw mid-reallocation: vector must remain intact!
    while (v.size() < v.capacity()) {
      v.emplace_back(99);
    }
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();
    int first_id = v[0].id;

    ThrowingCopyAndMove::reset(/*limit=*/1);
    bool threw = false;
    try {
      v.emplace_back(100);
    } catch (const std::runtime_error &) {
      threw = true;
    }
    REQUIRE(threw);
    REQUIRE_EQ(v.size(), old_size);
    REQUIRE_EQ(v.capacity(), old_cap);
    REQUIRE_EQ(v[0].id, first_id);
  }

  // 2. Move-only types (both noexcept and throwing move) compile and move
  dsa::vector<MoveOnly> mo;
  mo.emplace_back(7);
  mo.emplace_back(8);
  mo.insert(mo.begin() + 1, MoveOnly{75});
  REQUIRE_EQ(mo[0].x, 7);
  REQUIRE_EQ(mo[1].x, 75);
  REQUIRE_EQ(mo[2].x, 8);

  dsa::vector<ThrowingMoveOnly> tmo;
  tmo.emplace_back(1);
  tmo.emplace_back(2);
  REQUIRE_EQ(tmo[0].id, 1);
  REQUIRE_EQ(tmo[1].id, 2);
}

TEST_CASE("vector: custom arena_allocator and pool_allocator backends") {
  // Arena backend
  dsa::arena_allocator arena(4096);
  dsa::dsa_allocator<int> arena_alloc(arena);
  {
    dsa::vector<int, dsa::dsa_allocator<int>> v(arena_alloc);
    for (int i = 0; i < 50; ++i) {
      v.push_back(i * 2);
    }
    REQUIRE_EQ(v.size(), 50u);
    REQUIRE_EQ(v[25], 50);

    // Allocator-extended move across distinct arenas
    dsa::arena_allocator arena2(4096);
    dsa::dsa_allocator<int> arena_alloc2(arena2);
    dsa::vector<int, dsa::dsa_allocator<int>> v2(std::move(v), arena_alloc2);
    REQUIRE_EQ(v2.size(), 50u);
    REQUIRE_EQ(v2[25], 50);
  }

  // Pool backend: verify max_size() bound throws std::length_error
  dsa::pool_allocator pool(sizeof(int), alignof(int), 4);
  dsa::dsa_allocator<int> pool_alloc(pool);
  dsa::vector<int, dsa::dsa_allocator<int>> pv(pool_alloc);
  REQUIRE_EQ(pv.max_size(), 1u);

  pv.push_back(42);
  REQUIRE_EQ(pv.size(), 1u);
  REQUIRE_EQ(pv[0], 42);

  bool threw_length = false;
  try {
    pv.push_back(99);
  } catch (const std::length_error &) {
    threw_length = true;
  }
  REQUIRE(threw_length);
}

TEST_CASE("vector: stress growth, reallocation, and element preservation") {
  constexpr std::size_t count = 100'000;
  dsa::vector<int> values;

  for (std::size_t i = 0; i < count; ++i) {
    values.push_back(static_cast<int>(i));
  }

  REQUIRE_EQ(values.size(), count);
  REQUIRE(values.capacity() >= count);
  REQUIRE_EQ(values.front(), 0);
  REQUIRE_EQ(values.back(), static_cast<int>(count - 1));

  long long sum = 0;
  for (std::size_t i = 0; i < count; ++i) {
    REQUIRE_EQ(values[i], static_cast<int>(i));
    sum += values[i];
  }
  REQUIRE_EQ(sum, static_cast<long long>(count - 1) * count / 2);

  int *const old_data = values.data();
  values.reserve(values.capacity() + 1);
  REQUIRE(values.data() != old_data);
  REQUIRE_EQ(values.size(), count);
  REQUIRE_EQ(values.at(count / 2), static_cast<int>(count / 2));
  REQUIRE_EQ(values.back(), static_cast<int>(count - 1));
}