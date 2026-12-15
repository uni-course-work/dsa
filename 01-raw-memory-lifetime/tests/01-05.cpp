#include "test.hpp"
#include <dsa/01-03-arena_allocator.hpp>
#include <dsa/01-04-pool_allocator.hpp>
#include <dsa/01-05-dsa_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <memory>
#include <stdexcept>
#include <vector>

TEST_CASE("default allocator uses aligned global allocation and reports max_size") {
  struct alignas(32) OverAligned {
    int x;
  };

  dsa::dsa_allocator<OverAligned> alloc;
  using Traits = std::allocator_traits<decltype(alloc)>;

  REQUIRE_EQ(Traits::max_size(alloc),
             std::numeric_limits<std::size_t>::max() / sizeof(OverAligned));
  REQUIRE(Traits::allocate(alloc, 0) == nullptr);

  OverAligned *ptr = Traits::allocate(alloc, 2);
  REQUIRE(ptr != nullptr);
  REQUIRE_EQ(reinterpret_cast<std::uintptr_t>(ptr) % alignof(OverAligned), 0u);

  ptr[0].x = 10;
  ptr[1].x = 20;
  REQUIRE_EQ(ptr[0].x + ptr[1].x, 30);

  Traits::deallocate(alloc, ptr, 2);
}

TEST_CASE("global allocator throws length_error when n exceeds max_size") {
  dsa::dsa_allocator<int> alloc;
  const std::size_t too_many = alloc.max_size() + 1;
  bool caught = false;

  try {
    (void)alloc.allocate(too_many);
  } catch (const std::length_error &) {
    caught = true;
  }

  REQUIRE(caught);
}

TEST_CASE("arena-backed allocator allocates sequentially and treats deallocate as no-op") {
  dsa::arena_allocator arena(64);
  dsa::dsa_allocator<int> alloc(arena);

  REQUIRE_EQ(alloc.max_size(), 64u / sizeof(int));
  REQUIRE(alloc.allocate(0) == nullptr);
  REQUIRE_EQ(arena.used(), 0u);

  int *first = alloc.allocate(2);
  REQUIRE(first != nullptr);
  first[0] = 4;
  first[1] = 6;
  const std::size_t used_after_first = arena.used();
  REQUIRE(used_after_first >= 2 * sizeof(int));

  alloc.deallocate(first, 2);
  REQUIRE_EQ(arena.used(), used_after_first);

  int *second = alloc.allocate(1);
  REQUIRE(second != nullptr);
  REQUIRE(second != first);
  REQUIRE_EQ(first[0] + first[1], 10);
}

TEST_CASE("arena-backed allocator throws length_error when exceeding arena max_size") {
  dsa::arena_allocator arena(16);
  dsa::dsa_allocator<int> alloc(arena);
  const std::size_t max_ints = alloc.max_size();
  bool caught = false;

  try {
    (void)alloc.allocate(max_ints + 1);
  } catch (const std::length_error &) {
    caught = true;
  }

  REQUIRE(caught);
  REQUIRE_EQ(arena.used(), 0u);
}

TEST_CASE("pool-backed allocator enforces size, alignment, and single-element rules") {
  dsa::pool_allocator small_pool(sizeof(char), alignof(char), 2);
  bool caught_size = false;
  try {
    dsa::dsa_allocator<double> bad_size(small_pool);
  } catch (const std::invalid_argument &) {
    caught_size = true;
  }
  REQUIRE(caught_size);

  dsa::pool_allocator unaligned_pool(16, 1, 2);
  bool caught_align = false;
  try {
    dsa::dsa_allocator<int> bad_align(unaligned_pool);
  } catch (const std::invalid_argument &) {
    caught_align = true;
  }
  REQUIRE(caught_align);

  dsa::pool_allocator int_pool(sizeof(int), alignof(int), 2);
  dsa::dsa_allocator<int> alloc(int_pool);

  REQUIRE_EQ(alloc.max_size(), 1u);
  REQUIRE(alloc.allocate(0) == nullptr);
  REQUIRE_EQ(int_pool.available(), 2u);

  bool caught_n_gt_1 = false;
  try {
    (void)alloc.allocate(2);
  } catch (const std::length_error &) {
    caught_n_gt_1 = true;
  }
  REQUIRE(caught_n_gt_1);

  int *p1 = alloc.allocate(1);
  int *p2 = alloc.allocate(1);
  *p1 = 100;
  *p2 = 200;
  REQUIRE_EQ(int_pool.available(), 0u);

  alloc.deallocate(p1, 1);
  REQUIRE_EQ(int_pool.available(), 1u);

  int *p3 = alloc.allocate(1);
  REQUIRE(p3 == p1);
  REQUIRE_EQ(*p2, 200);
  alloc.deallocate(p2, 1);
  alloc.deallocate(p3, 1);
}

TEST_CASE("rebinding preserves resource and validates pool compatibility on allocate") {
  dsa::arena_allocator arena(128);
  dsa::dsa_allocator<int> int_arena_alloc(arena);
  dsa::dsa_allocator<double> double_arena_alloc(int_arena_alloc);

  REQUIRE(int_arena_alloc == double_arena_alloc);
  double *d = double_arena_alloc.allocate(2);
  REQUIRE(d != nullptr);
  d[0] = 1.5;
  d[1] = 2.5;
  REQUIRE_EQ(d[0] + d[1], 4.0);

  dsa::pool_allocator tiny_pool(sizeof(int), alignof(int), 2);
  dsa::dsa_allocator<int> int_pool_alloc(tiny_pool);
  dsa::dsa_allocator<double> rebound_too_big(int_pool_alloc);

  REQUIRE(int_pool_alloc == rebound_too_big);

  bool caught_rebound_mismatch = false;
  try {
    (void)rebound_too_big.allocate(1);
  } catch (const std::invalid_argument &) {
    caught_rebound_mismatch = true;
  }
  REQUIRE(caught_rebound_mismatch);
}

TEST_CASE("equality compares backend type and resource identity") {
  dsa::dsa_allocator<int> global_int;
  dsa::dsa_allocator<double> global_double;

  dsa::arena_allocator arena1(32);
  dsa::arena_allocator arena2(32);
  dsa::dsa_allocator<int> a1_int(arena1);
  dsa::dsa_allocator<char> a1_char(arena1);
  dsa::dsa_allocator<int> a2_int(arena2);

  dsa::pool_allocator pool1(8, 8, 2);
  dsa::pool_allocator pool2(8, 8, 2);
  dsa::dsa_allocator<int> p1_int(pool1);
  dsa::dsa_allocator<double> p1_double(pool1);
  dsa::dsa_allocator<int> p2_int(pool2);

  REQUIRE(global_int == global_double);
  REQUIRE(global_int != a1_int);
  REQUIRE(global_int != p1_int);

  REQUIRE(a1_int == a1_char);
  REQUIRE(a1_int != a2_int);
  REQUIRE(a1_int != p1_int);

  REQUIRE(p1_int == p1_double);
  REQUIRE(p1_int != p2_int);
}

TEST_CASE("standard containers work with global, arena, and pool allocators") {
  // Global std::vector
  std::vector<int, dsa::dsa_allocator<int>> global_vec;
  global_vec.push_back(3);
  global_vec.push_back(8);
  REQUIRE_EQ(global_vec.size(), 2u);
  REQUIRE_EQ(global_vec[1], 8);

  // Arena-backed std::vector
  dsa::arena_allocator arena(256);
  std::vector<int, dsa::dsa_allocator<int>> arena_vec{
      dsa::dsa_allocator<int>(arena)};
  arena_vec.reserve(4);
  arena_vec.push_back(10);
  arena_vec.push_back(20);
  REQUIRE_EQ(arena_vec[0] + arena_vec[1], 30);
  REQUIRE(arena.used() >= 4 * sizeof(int));

  // Pool-backed std::list (rebinds to list node type)
  dsa::pool_allocator node_pool(64, alignof(std::max_align_t), 8);
  {
    std::list<int, dsa::dsa_allocator<int>> pool_list{
        dsa::dsa_allocator<int>(node_pool)};
    pool_list.push_back(1);
    pool_list.push_back(2);
    pool_list.push_back(3);
    REQUIRE_EQ(pool_list.size(), 3u);
    REQUIRE(node_pool.available() <= 5u);
  }
  REQUIRE_EQ(node_pool.available(), 8u);
}

TEST_CASE("stress standard containers with arena and pool allocators") {
  constexpr int vector_count = 10'000;
  dsa::arena_allocator arena(vector_count * sizeof(int));
  std::vector<int, dsa::dsa_allocator<int>> values{
      dsa::dsa_allocator<int>(arena)};
  values.reserve(vector_count);

  long long vector_sum = 0;
  for (int i = 0; i < vector_count; ++i) {
    values.push_back(i);
    vector_sum += i;
  }
  REQUIRE_EQ(values.size(), static_cast<std::size_t>(vector_count));
  REQUIRE_EQ(values.front(), 0);
  REQUIRE_EQ(values.back(), vector_count - 1);
  REQUIRE_EQ(arena.used(), vector_count * sizeof(int));
  REQUIRE_EQ(vector_sum,
             static_cast<long long>(vector_count - 1) * vector_count / 2);

  constexpr std::size_t list_count = 2048;
  dsa::pool_allocator node_pool(64, alignof(std::max_align_t), list_count);
  {
    std::list<int, dsa::dsa_allocator<int>> values_from_pool{
        dsa::dsa_allocator<int>(node_pool)};
    long long list_sum = 0;
    for (std::size_t i = 0; i < list_count; ++i) {
      values_from_pool.push_back(static_cast<int>(i));
      list_sum += static_cast<long long>(i);
    }

    REQUIRE_EQ(values_from_pool.size(), list_count);
    REQUIRE_EQ(node_pool.available(), 0u);
    REQUIRE_EQ(list_sum,
               static_cast<long long>(list_count - 1) * list_count / 2);
  }
  REQUIRE_EQ(node_pool.available(), list_count);
}
