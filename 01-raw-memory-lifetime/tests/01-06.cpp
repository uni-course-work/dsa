#include "test.hpp"
#include <dsa/01-06-unique_ptr.hpp>

#include <type_traits>
#include <utility>
#include <vector>

namespace {
struct Tracked {
  static inline int alive = 0;
  static inline int destroyed = 0;

  int value;

  explicit Tracked(int v) : value(v) { ++alive; }
  ~Tracked() {
    --alive;
    ++destroyed;
  }

  static void reset_counts() {
    alive = 0;
    destroyed = 0;
  }
};

struct StatefulDeleter {
  int *delete_calls = nullptr;
  int tag = 0;

  explicit StatefulDeleter(int *calls, int t) noexcept
      : delete_calls(calls), tag(t) {}

  void operator()(Tracked *ptr) const noexcept {
    if (delete_calls != nullptr) {
      ++(*delete_calls);
    }
    delete ptr;
  }
};

struct MoveOnlyDeleter {
  int *delete_calls = nullptr;

  explicit MoveOnlyDeleter(int *calls) noexcept : delete_calls(calls) {}
  MoveOnlyDeleter(const MoveOnlyDeleter &) = delete;
  MoveOnlyDeleter &operator=(const MoveOnlyDeleter &) = delete;
  MoveOnlyDeleter(MoveOnlyDeleter &&other) noexcept
      : delete_calls(std::exchange(other.delete_calls, nullptr)) {}
  MoveOnlyDeleter &operator=(MoveOnlyDeleter &&other) noexcept {
    if (this != &other) {
      delete_calls = std::exchange(other.delete_calls, nullptr);
    }
    return *this;
  }

  void operator()(int *ptr) const noexcept {
    if (delete_calls != nullptr) {
      ++(*delete_calls);
    }
    delete ptr;
  }
};
} // namespace

TEST_CASE("default and nullptr construction produce empty unique_ptr") {
  dsa::unique_ptr<Tracked> default_ptr;
  dsa::unique_ptr<Tracked> null_ptr(nullptr);

  REQUIRE(default_ptr.get() == nullptr);
  REQUIRE(!static_cast<bool>(default_ptr));
  REQUIRE(null_ptr.get() == nullptr);
  REQUIRE(!static_cast<bool>(null_ptr));
  REQUIRE(default_ptr == nullptr);
  REQUIRE(null_ptr == default_ptr);
}

TEST_CASE("pointer ownership, dereferencing, and automatic destruction") {
  Tracked::reset_counts();
  {
    dsa::unique_ptr<Tracked> ptr(new Tracked(42));

    REQUIRE(static_cast<bool>(ptr));
    REQUIRE(ptr.get() != nullptr);
    REQUIRE_EQ((*ptr).value, 42);
    REQUIRE_EQ(ptr->value, 42);
    REQUIRE_EQ(Tracked::alive, 1);
    REQUIRE_EQ(Tracked::destroyed, 0);

    ptr->value = 99;
    REQUIRE_EQ((*ptr).value, 99);
  }

  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);
}

TEST_CASE("move construction transfers ownership and leaves source null") {
  Tracked::reset_counts();
  dsa::unique_ptr<Tracked> source(new Tracked(10));
  Tracked *raw = source.get();

  dsa::unique_ptr<Tracked> dest(std::move(source));

  REQUIRE(source.get() == nullptr);
  REQUIRE(!static_cast<bool>(source));
  REQUIRE(dest.get() == raw);
  REQUIRE_EQ(dest->value, 10);
  REQUIRE_EQ(Tracked::alive, 1);
  REQUIRE_EQ(Tracked::destroyed, 0);
}

TEST_CASE("move assignment destroys existing target and transfers source") {
  Tracked::reset_counts();
  dsa::unique_ptr<Tracked> source(new Tracked(1));
  dsa::unique_ptr<Tracked> dest(new Tracked(2));
  Tracked *raw_source = source.get();

  dest = std::move(source);

  REQUIRE(source.get() == nullptr);
  REQUIRE(dest.get() == raw_source);
  REQUIRE_EQ(dest->value, 1);
  REQUIRE_EQ(Tracked::alive, 1);
  REQUIRE_EQ(Tracked::destroyed, 1);

  dest = nullptr;
  REQUIRE(dest.get() == nullptr);
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 2);
}

TEST_CASE("release relinquishes ownership without invoking deleter") {
  Tracked::reset_counts();
  dsa::unique_ptr<Tracked> ptr(new Tracked(77));
  Tracked *raw = ptr.release();

  REQUIRE(ptr.get() == nullptr);
  REQUIRE(!static_cast<bool>(ptr));
  REQUIRE(raw != nullptr);
  REQUIRE_EQ(raw->value, 77);
  REQUIRE_EQ(Tracked::alive, 1);
  REQUIRE_EQ(Tracked::destroyed, 0);

  delete raw;
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);
}

TEST_CASE("reset replaces or clears owned object and deletes previous once") {
  Tracked::reset_counts();
  dsa::unique_ptr<Tracked> ptr;

  // Resetting an empty pointer does not invoke deleter
  ptr.reset();
  REQUIRE_EQ(Tracked::destroyed, 0);

  ptr.reset(new Tracked(5));
  REQUIRE_EQ(Tracked::alive, 1);
  REQUIRE_EQ(ptr->value, 5);

  ptr.reset(new Tracked(6));
  REQUIRE_EQ(Tracked::alive, 1);
  REQUIRE_EQ(Tracked::destroyed, 1);
  REQUIRE_EQ(ptr->value, 6);

  ptr.reset();
  REQUIRE(ptr.get() == nullptr);
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 2);
}

TEST_CASE("stateful and move-only deleters are stored and moved properly") {
  Tracked::reset_counts();
  int stateful_calls = 0;
  {
    dsa::unique_ptr<Tracked, StatefulDeleter> a(
        new Tracked(11), StatefulDeleter(&stateful_calls, 100));
    dsa::unique_ptr<Tracked, StatefulDeleter> b(
        new Tracked(22), StatefulDeleter(&stateful_calls, 200));

    REQUIRE_EQ(a.get_deleter().tag, 100);
    REQUIRE_EQ(b.get_deleter().tag, 200);

    swap(a, b);
    REQUIRE_EQ(a->value, 22);
    REQUIRE_EQ(b->value, 11);
    REQUIRE_EQ(a.get_deleter().tag, 200);
    REQUIRE_EQ(b.get_deleter().tag, 100);
    REQUIRE_EQ(stateful_calls, 0);
  }
  REQUIRE_EQ(stateful_calls, 2);
  REQUIRE_EQ(Tracked::alive, 0);

  int move_only_calls = 0;
  {
    dsa::unique_ptr<int, MoveOnlyDeleter> p1(
        new int(5), MoveOnlyDeleter(&move_only_calls));
    dsa::unique_ptr<int, MoveOnlyDeleter> p2 = std::move(p1);
    REQUIRE(p1.get() == nullptr);
    REQUIRE_EQ(*p2, 5);
  }
  REQUIRE_EQ(move_only_calls, 1);
}

TEST_CASE("make_unique, comparisons, and type traits match specification") {
  using DefaultPtr = dsa::unique_ptr<Tracked>;
  using StatefulPtr = dsa::unique_ptr<Tracked, StatefulDeleter>;

  static_assert(!std::is_copy_constructible_v<DefaultPtr>);
  static_assert(!std::is_copy_assignable_v<DefaultPtr>);
  static_assert(std::is_move_constructible_v<DefaultPtr>);
  static_assert(std::is_move_assignable_v<DefaultPtr>);
  static_assert(!std::is_constructible_v<StatefulPtr, Tracked *>);
  static_assert(sizeof(DefaultPtr) == sizeof(Tracked *));

  Tracked::reset_counts();
  auto first = dsa::make_unique<Tracked>(123);
  auto second = dsa::make_unique<Tracked>(456);

  REQUIRE(first != nullptr);
  REQUIRE(first != second);
  REQUIRE((first < second) || (second < first));
  REQUIRE_EQ(first->value, 123);
  REQUIRE_EQ(second->value, 456);
}

TEST_CASE("stress repeated unique_ptr ownership transfers and cleanup") {
  constexpr int count = 10'000;
  Tracked::reset_counts();

  {
    std::vector<dsa::unique_ptr<Tracked>> owners;
    owners.reserve(count);
    for (int i = 0; i < count; ++i) {
      owners.push_back(dsa::make_unique<Tracked>(i));
    }
    REQUIRE_EQ(Tracked::alive, count);

    for (int i = 0; i < count / 2; ++i) {
      owners[i] = std::move(owners[count - 1 - i]);
    }
    REQUIRE_EQ(Tracked::alive, count / 2);

    for (int i = 0; i < count; i += 2) {
      owners[i].reset();
    }
  }

  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, count);
}
