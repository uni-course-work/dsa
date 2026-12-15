#include "test.hpp"
#include <dsa/01-07-shared_ptr.hpp>
#include <dsa/01-07-weak_ptr.hpp>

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

struct Node {
  static inline int alive = 0;
  dsa::shared_ptr<Node> next;
  dsa::weak_ptr<Node> prev;

  Node() { ++alive; }
  ~Node() { --alive; }
};
struct ThrowOnConstruct {
  static inline int alive = 0;
  ThrowOnConstruct() {
    ++alive;
    --alive;
    throw std::runtime_error("construction failed");
  }
};
} // namespace

TEST_CASE("default and nullptr shared_ptr start empty") {
  dsa::shared_ptr<Tracked> p1;
  dsa::shared_ptr<Tracked> p2(nullptr);

  REQUIRE(p1.get() == nullptr);
  REQUIRE(!static_cast<bool>(p1));
  REQUIRE_EQ(p1.use_count(), 0u);

  REQUIRE(p2.get() == nullptr);
  REQUIRE(!static_cast<bool>(p2));
  REQUIRE_EQ(p2.use_count(), 0u);

  dsa::shared_ptr<Tracked> p3(p1);
  REQUIRE_EQ(p3.use_count(), 0u);
}

TEST_CASE("shared_ptr manages shared ownership and destroys on last owner") {
  Tracked::reset_counts();
  {
    dsa::shared_ptr<Tracked> p1(new Tracked(10));
    REQUIRE(static_cast<bool>(p1));
    REQUIRE_EQ(p1.use_count(), 1u);
    REQUIRE_EQ(p1->value, 10);
    REQUIRE_EQ((*p1).value, 10);
    REQUIRE_EQ(Tracked::alive, 1);

    {
      dsa::shared_ptr<Tracked> p2 = p1;
      REQUIRE_EQ(p1.use_count(), 2u);
      REQUIRE_EQ(p2.use_count(), 2u);
      REQUIRE(p1.get() == p2.get());

      p2->value = 25;
      REQUIRE_EQ(p1->value, 25);
    }

    REQUIRE_EQ(p1.use_count(), 1u);
    REQUIRE_EQ(Tracked::alive, 1);
    REQUIRE_EQ(Tracked::destroyed, 0);
  }

  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);
}

TEST_CASE("shared_ptr move, reset, and swap behave properly") {
  Tracked::reset_counts();
  auto p1 = dsa::make_shared<Tracked>(1);
  auto p2 = dsa::make_shared<Tracked>(2);

  p1.swap(p2);
  REQUIRE_EQ(p1->value, 2);
  REQUIRE_EQ(p2->value, 1);

  dsa::shared_ptr<Tracked> p3(std::move(p1));
  REQUIRE(p1.get() == nullptr);
  REQUIRE_EQ(p1.use_count(), 0u);
  REQUIRE_EQ(p3->value, 2);
  REQUIRE_EQ(p3.use_count(), 1u);

  p3.reset(new Tracked(99));
  REQUIRE_EQ(Tracked::destroyed, 1);
  REQUIRE_EQ(p3->value, 99);

  p3.reset();
  p2 = nullptr;
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 3);
}

TEST_CASE(
    "weak_ptr observes without extending object lifetime and locks safely") {
  Tracked::reset_counts();
  dsa::weak_ptr<Tracked> weak;
  REQUIRE(weak.expired());
  REQUIRE_EQ(weak.use_count(), 0u);
  REQUIRE(weak.lock().get() == nullptr);

  {
    auto shared = dsa::make_shared<Tracked>(6);
    weak = shared;

    REQUIRE(!weak.expired());
    REQUIRE_EQ(weak.use_count(), 1u);

    auto locked = weak.lock();
    REQUIRE(static_cast<bool>(locked));
    REQUIRE_EQ(shared.use_count(), 2u);
    REQUIRE_EQ(weak.use_count(), 2u);
    REQUIRE_EQ(locked->value, 6);
  }

  // Last shared owner is gone; weak_ptr is now expired
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);
  REQUIRE(weak.expired());
  REQUIRE_EQ(weak.use_count(), 0u);
  REQUIRE(weak.lock().get() == nullptr);
}

TEST_CASE("weak_ptr breaks reference cycles without leaking") {
  Node::alive = 0;
  {
    auto parent = dsa::make_shared<Node>();
    auto child = dsa::make_shared<Node>();
    parent->next = child;
    child->prev = parent;

    REQUIRE_EQ(Node::alive, 2);
    REQUIRE_EQ(parent.use_count(), 1u);
    REQUIRE_EQ(child.use_count(), 2u);
  }

  REQUIRE_EQ(Node::alive, 0);
}
TEST_CASE("make_shared leaves no leaked object or control block when "
          "constructor throws") {
  bool caught = false;
  try {
    auto p = dsa::make_shared<ThrowOnConstruct>();
    (void)p;
  } catch (const std::runtime_error &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(ThrowOnConstruct::alive, 0);
}

TEST_CASE(
    "weak_ptr copy, move, and self-assignment preserve counts accurately") {
  Tracked::reset_counts();
  auto sp = dsa::make_shared<Tracked>(50);
  dsa::weak_ptr<Tracked> w1(sp);
  dsa::weak_ptr<Tracked> w2(w1);

  REQUIRE_EQ(w1.use_count(), 1u);
  REQUIRE_EQ(w2.use_count(), 1u);

  dsa::weak_ptr<Tracked> w3(std::move(w1));
  REQUIRE(w1.expired());
  REQUIRE_EQ(w1.use_count(), 0u);
  REQUIRE_EQ(w3.use_count(), 1u);

  w2 = w3;
  w3 = std::move(w2);
  REQUIRE(w2.expired());
  REQUIRE_EQ(w3.lock()->value, 50);

  sp.reset();
  REQUIRE(w3.expired());
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);
}

TEST_CASE("stress shared and weak ownership copies and locks") {
  constexpr std::size_t count = 10'000;
  Tracked::reset_counts();

  auto owner = dsa::make_shared<Tracked>(73);
  std::vector<dsa::shared_ptr<Tracked>> shared_copies;
  std::vector<dsa::weak_ptr<Tracked>> observers;
  shared_copies.reserve(count);
  observers.reserve(count);

  for (std::size_t i = 0; i < count; ++i) {
    shared_copies.push_back(owner);
    observers.emplace_back(owner);
  }
  REQUIRE_EQ(owner.use_count(), count + 1);

  for (const auto &observer : observers) {
    auto locked = observer.lock();
    REQUIRE(locked.get() == owner.get());
    REQUIRE_EQ(locked->value, 73);
    REQUIRE_EQ(owner.use_count(), count + 2);
  }

  shared_copies.clear();
  REQUIRE_EQ(owner.use_count(), 1u);
  owner.reset();
  REQUIRE_EQ(Tracked::alive, 0);
  REQUIRE_EQ(Tracked::destroyed, 1);

  for (const auto &observer : observers) {
    REQUIRE(observer.expired());
    REQUIRE(observer.lock().get() == nullptr);
  }
  observers.clear();
}