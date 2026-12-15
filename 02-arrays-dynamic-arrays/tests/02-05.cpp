#include "dsa/02-05-span.hpp"
#include "test.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

struct Base {
  int b{1};
};
struct Derived : Base {
  int d{2};
};

// Compile-time invariants
static_assert(sizeof(dsa::span<int>) == 2 * sizeof(int *));
static_assert(sizeof(dsa::span<int, 5>) == sizeof(int *));
static_assert(sizeof(dsa::span<int, 0>) == sizeof(int *));

static_assert(std::is_default_constructible_v<dsa::span<int>>);
static_assert(std::is_default_constructible_v<dsa::span<int, 0>>);
static_assert(!std::is_default_constructible_v<dsa::span<int, 3>>);

static_assert(std::is_trivially_copyable_v<dsa::span<int>>);
static_assert(std::is_trivially_copyable_v<dsa::span<int, 4>>);

// Qualification conversions allowed, derived-to-base slicing forbidden
static_assert(std::is_constructible_v<dsa::span<const int>, dsa::span<int>>);
static_assert(!std::is_constructible_v<dsa::span<int>, dsa::span<const int>>);
static_assert(!std::is_constructible_v<dsa::span<Base>, dsa::span<Derived>>);
static_assert(
    !std::is_constructible_v<dsa::span<Base>, dsa::vector<Derived> &>);

// Static extent mismatch forbidden at compile time for C-array & dsa::array
static_assert(std::is_constructible_v<dsa::span<int, 3>, int (&)[3]>);
static_assert(!std::is_constructible_v<dsa::span<int, 4>, int (&)[3]>);
static_assert(std::is_constructible_v<dsa::span<int, 3>, dsa::array<int, 3> &>);
static_assert(
    !std::is_constructible_v<dsa::span<int, 4>, dsa::array<int, 3> &>);
static_assert(std::is_constructible_v<dsa::span<const int, 3>,
                                      const dsa::array<int, 3> &>);
static_assert(
    !std::is_constructible_v<dsa::span<int, 3>, const dsa::array<int, 3> &>);

// Implicit vs explicit conversions
static_assert(std::is_convertible_v<dsa::span<int, 3>, dsa::span<int>>);
static_assert(std::is_convertible_v<dsa::span<int, 3>, dsa::span<const int>>);
static_assert(!std::is_convertible_v<dsa::span<int>, dsa::span<int, 3>>);
static_assert(std::is_constructible_v<dsa::span<int, 3>, dsa::span<int>>);
static_assert(std::is_convertible_v<dsa::vector<int> &, dsa::span<int>>);
static_assert(!std::is_convertible_v<dsa::vector<int> &, dsa::span<int, 3>>);
static_assert(std::is_constructible_v<dsa::span<int, 3>, dsa::vector<int> &>);

} // namespace

TEST_CASE("span default construction and empty states") {
  dsa::span<int> dyn_empty;
  REQUIRE_EQ(dyn_empty.data(), nullptr);
  REQUIRE_EQ(dyn_empty.size(), 0u);
  REQUIRE_EQ(dyn_empty.size_bytes(), 0u);
  REQUIRE(dyn_empty.empty());
  REQUIRE_EQ(dyn_empty.begin(), dyn_empty.end());

  dsa::span<int, 0> fixed_empty;
  REQUIRE_EQ(fixed_empty.data(), nullptr);
  REQUIRE_EQ(fixed_empty.size(), 0u);
  REQUIRE_EQ(fixed_empty.size_bytes(), 0u);
  REQUIRE(fixed_empty.empty());

  dsa::array<int, 0> zero_arr{};
  dsa::span<int, 0> from_zero_arr(zero_arr);
  REQUIRE_EQ(from_zero_arr.size(), 0u);
  REQUIRE(from_zero_arr.empty());

  dsa::span<int> dyn_from_zero_arr(zero_arr);
  REQUIRE_EQ(dyn_from_zero_arr.size(), 0u);
  REQUIRE(dyn_from_zero_arr.empty());
}

TEST_CASE("span pointer+count and pointer-pair construction") {
  int arr[] = {10, 20, 30, 40};

  dsa::span<int> s_ptr(arr + 1, 2);
  REQUIRE_EQ(s_ptr.data(), arr + 1);
  REQUIRE_EQ(s_ptr.size(), 2u);
  REQUIRE_EQ(s_ptr[0], 20);
  REQUIRE_EQ(s_ptr[1], 30);

  dsa::span<int> s_pair(arr, arr + 4);
  REQUIRE_EQ(s_pair.size(), 4u);
  REQUIRE_EQ(s_pair.front(), 10);
  REQUIRE_EQ(s_pair.back(), 40);

  // Empty pointer ranges are valid
  dsa::span<int> s_empty_pair(arr + 2, arr + 2);
  REQUIRE(s_empty_pair.empty());
  REQUIRE_EQ(s_empty_pair.data(), arr + 2);

  // Fixed extent matching count succeeds
  dsa::span<int, 2> fixed_ok(arr, 2);
  REQUIRE_EQ(fixed_ok.size(), 2u);
  REQUIRE_EQ(fixed_ok[1], 20);

  dsa::span<int, 3> fixed_pair_ok(arr + 1, arr + 4);
  REQUIRE_EQ(fixed_pair_ok.size(), 3u);
  REQUIRE_EQ(fixed_pair_ok[0], 20);

  // Mismatched count throws std::invalid_argument
  bool threw_count = false;
  try {
    dsa::span<int, 3> bad(arr, 2);
  } catch (const std::invalid_argument &) {
    threw_count = true;
  }
  REQUIRE(threw_count);

  bool threw_pair_count = false;
  try {
    dsa::span<int, 3> bad(arr, arr + 2);
  } catch (const std::invalid_argument &) {
    threw_pair_count = true;
  }
  REQUIRE(threw_pair_count);

  // Reversed pointers throw std::invalid_argument
  bool threw_reversed = false;
  try {
    dsa::span<int> bad(arr + 3, arr + 1);
  } catch (const std::invalid_argument &) {
    threw_reversed = true;
  }
  REQUIRE(threw_reversed);
}

TEST_CASE("span construction from C-array, dsa::array, and dsa::vector") {
  int raw[] = {2, 4, 6};
  dsa::span<int> s_raw_dyn(raw);
  dsa::span<int, 3> s_raw_fix(raw);
  REQUIRE_EQ(s_raw_dyn.size(), 3u);
  REQUIRE_EQ(s_raw_fix.size(), 3u);
  REQUIRE_EQ(s_raw_fix.size_bytes(), 3u * sizeof(int));

  dsa::array<int, 4> darr = {1, 2, 3, 4};
  dsa::span<int> s_darr_dyn(darr);
  dsa::span<int, 4> s_darr_fix(darr);
  REQUIRE_EQ(s_darr_dyn.size(), 4u);
  REQUIRE_EQ(s_darr_fix[3], 4);

  const dsa::array<int, 4> &cdarr = darr;
  dsa::span<const int, 4> cs_darr(cdarr);
  REQUIRE_EQ(cs_darr[2], 3);

  dsa::vector<int> vec;
  vec.push_back(100);
  vec.push_back(200);
  vec.push_back(300);

  dsa::span<int> s_vec(vec);
  REQUIRE_EQ(s_vec.size(), 3u);
  REQUIRE_EQ(s_vec.data(), vec.data());

  dsa::span<int, 3> s_vec_fix(vec);
  REQUIRE_EQ(s_vec_fix.size(), 3u);
  REQUIRE_EQ(s_vec_fix[1], 200);

  const dsa::vector<int> &cvec = vec;
  dsa::span<const int> cs_vec(cvec);
  REQUIRE_EQ(cs_vec[2], 300);

  // Vector with mismatched size throws std::invalid_argument
  bool threw_vec = false;
  try {
    dsa::span<int, 5> bad(vec);
  } catch (const std::invalid_argument &) {
    threw_vec = true;
  }
  REQUIRE(threw_vec);

  bool threw_cvec = false;
  try {
    dsa::span<const int, 2> bad(cvec);
  } catch (const std::invalid_argument &) {
    threw_cvec = true;
  }
  REQUIRE(threw_cvec);
}

TEST_CASE("span converting constructor and pointer-like const semantics") {
  int data[] = {7, 8, 9};
  dsa::span<int, 3> fixed_mut(data);

  // Fixed -> dynamic and mutable -> const conversions
  dsa::span<int> dyn_mut = fixed_mut;
  dsa::span<const int> dyn_const = fixed_mut;
  dsa::span<const int, 3> fixed_const = fixed_mut;

  REQUIRE_EQ(dyn_mut.size(), 3u);
  REQUIRE_EQ(dyn_const.size(), 3u);
  REQUIRE_EQ(fixed_const.size(), 3u);

  // Const span object still mutates underlying T when T is non-const
  const dsa::span<int> const_view_of_mut = dyn_mut;
  const_view_of_mut[1] = 88;
  REQUIRE_EQ(data[1], 88);
  REQUIRE_EQ(dyn_const[1], 88);

  // Dynamic -> fixed conversion succeeds if runtime size matches, throws
  // otherwise
  dsa::span<int, 3> back_to_fixed(dyn_mut);
  REQUIRE_EQ(back_to_fixed[1], 88);

  bool threw_conv = false;
  try {
    dsa::span<int, 2> bad(dyn_mut);
  } catch (const std::invalid_argument &) {
    threw_conv = true;
  }
  REQUIRE(threw_conv);
}
TEST_CASE("span element access, bounds checking, and iterators") {
  int arr[] = {10, 20, 30, 40, 50};
  dsa::span<int> s(arr);

  REQUIRE_EQ(s[0], 10);
  REQUIRE_EQ(s[4], 50);
  REQUIRE_EQ(s.at(2), 30);
  REQUIRE_EQ(s.front(), 10);
  REQUIRE_EQ(s.back(), 50);

  s.at(2) = 33;
  REQUIRE_EQ(arr[2], 33);

  // Out-of-range at() throws std::out_of_range
  bool threw_at = false;
  try {
    (void)s.at(5);
  } catch (const std::out_of_range &) {
    threw_at = true;
  }
  REQUIRE(threw_at);

  // Empty span at(), front(), back() throw std::out_of_range
  dsa::span<int> empty_s;
  bool threw_empty_at = false;
  try {
    (void)empty_s.at(0);
  } catch (const std::out_of_range &) {
    threw_empty_at = true;
  }
  REQUIRE(threw_empty_at);

  bool threw_front = false;
  try {
    (void)empty_s.front();
  } catch (const std::out_of_range &) {
    threw_front = true;
  }
  REQUIRE(threw_front);

  bool threw_back = false;
  try {
    (void)empty_s.back();
  } catch (const std::out_of_range &) {
    threw_back = true;
  }
  REQUIRE(threw_back);

  // Forward and reverse iteration
  int sum = 0;
  for (int x : s) {
    sum += x;
  }
  REQUIRE_EQ(sum, 10 + 20 + 33 + 40 + 50);

  int rev_expected[] = {50, 40, 33, 20, 10};
  std::size_t idx = 0;
  for (auto it = s.rbegin(); it != s.rend(); ++it, ++idx) {
    REQUIRE_EQ(*it, rev_expected[idx]);
  }
  REQUIRE_EQ(idx, 5u);
}

TEST_CASE("span subspan, first, last, and out-of-range checks") {
  int arr[] = {2, 4, 6, 8, 10};
  dsa::span<int> s(arr);

  // Contract example check
  dsa::span<int> ex(arr, 3);
  REQUIRE_EQ(ex.subspan(1).front(), 4);
  REQUIRE_EQ(ex.size_bytes(), 3u * sizeof(int));

  // Dynamic subspan(offset) and subspan(offset, count)
  auto tail = s.subspan(2);
  REQUIRE_EQ(tail.size(), 3u);
  REQUIRE_EQ(tail[0], 6);
  REQUIRE_EQ(tail[2], 10);

  auto mid = s.subspan(1, 3);
  REQUIRE_EQ(mid.size(), 3u);
  REQUIRE_EQ(mid.front(), 4);
  REQUIRE_EQ(mid.back(), 8);

  // Boundary empty subspans are valid
  auto end_empty = s.subspan(5);
  REQUIRE(end_empty.empty());
  auto zero_len = s.subspan(2, 0);
  REQUIRE(zero_len.empty());

  // Dynamic first(count) and last(count)
  auto f2 = s.first(2);
  REQUIRE_EQ(f2.size(), 2u);
  REQUIRE_EQ(f2[0], 2);
  REQUIRE_EQ(f2[1], 4);

  auto l2 = s.last(2);
  REQUIRE_EQ(l2.size(), 2u);
  REQUIRE_EQ(l2[0], 8);
  REQUIRE_EQ(l2[1], 10);

  // Static template subviews on fixed-extent span
  dsa::span<int, 5> fixed_s(arr);
  auto sf2 = fixed_s.first<2>();
  static_assert(decltype(sf2)::extent == 2);
  REQUIRE_EQ(sf2[1], 4);

  auto sl2 = fixed_s.last<2>();
  static_assert(decltype(sl2)::extent == 2);
  REQUIRE_EQ(sl2[0], 8);

  auto ssub_fixed = fixed_s.subspan<1, 2>();
  static_assert(decltype(ssub_fixed)::extent == 2);
  REQUIRE_EQ(ssub_fixed[0], 4);
  REQUIRE_EQ(ssub_fixed[1], 6);

  auto ssub_rem = fixed_s.subspan<3>();
  static_assert(decltype(ssub_rem)::extent == 2);
  REQUIRE_EQ(ssub_rem[0], 8);
  REQUIRE_EQ(ssub_rem[1], 10);

  // Out-of-range offset throws std::out_of_range
  bool threw_offset = false;
  try {
    (void)s.subspan(6);
  } catch (const std::out_of_range &) {
    threw_offset = true;
  }
  REQUIRE(threw_offset);

  // Out-of-range count throws std::out_of_range
  bool threw_count = false;
  try {
    (void)s.subspan(3, 3);
  } catch (const std::out_of_range &) {
    threw_count = true;
  }
  REQUIRE(threw_count);

  // Overflow guard: offset + count would wrap std::size_t if written naively
  bool threw_overflow = false;
  try {
    (void)s.subspan(2, std::numeric_limits<std::size_t>::max() - 1);
  } catch (const std::out_of_range &) {
    threw_overflow = true;
  }
  REQUIRE(threw_overflow);
}

TEST_CASE("span CTAD and non-trivial element lifetime safety") {
  int c_arr[] = {1, 2, 3};
  dsa::span deduced_c(c_arr);
  static_assert(std::is_same_v<decltype(deduced_c), dsa::span<int, 3>>);
  REQUIRE_EQ(deduced_c.size(), 3u);

  dsa::array<int, 2> d_arr = {9, 8};
  dsa::span deduced_darr(d_arr);
  static_assert(std::is_same_v<decltype(deduced_darr), dsa::span<int, 2>>);

  const dsa::array<int, 2> cd_arr = {7, 6};
  dsa::span deduced_cdarr(cd_arr);
  static_assert(
      std::is_same_v<decltype(deduced_cdarr), dsa::span<const int, 2>>);

  dsa::vector<std::string> words;
  words.push_back("hello");
  words.push_back("world");

  {
    dsa::span deduced_vec(words);
    static_assert(
        std::is_same_v<decltype(deduced_vec), dsa::span<std::string>>);
    REQUIRE_EQ(deduced_vec.size(), 2u);
    REQUIRE_EQ(deduced_vec[0], "hello");
    deduced_vec[1] = "dsa";
  } // Destroying span must not destroy or free elements owned by vector

  REQUIRE_EQ(words.size(), 2u);
  REQUIRE_EQ(words[0], "hello");
  REQUIRE_EQ(words[1], "dsa");

  const dsa::vector<std::string> &cwords = words;
  dsa::span deduced_cvec(cwords);
  static_assert(
      std::is_same_v<decltype(deduced_cvec), dsa::span<const std::string>>);
  REQUIRE_EQ(deduced_cvec.back(), "dsa");
}

TEST_CASE("span: stress large vector views and subrange mutation") {
  constexpr std::size_t count = 50'000;
  dsa::vector<int> values;
  values.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    values.push_back(static_cast<int>(i));
  }

  dsa::span<int> view(values);
  REQUIRE_EQ(view.size(), count);
  REQUIRE_EQ(view.size_bytes(), count * sizeof(int));
  REQUIRE_EQ(view.front(), 0);
  REQUIRE_EQ(view.back(), static_cast<int>(count - 1));

  auto middle = view.subspan(10'000, 30'000);
  REQUIRE_EQ(middle.size(), 30'000u);
  REQUIRE_EQ(middle.front(), 10'000);
  REQUIRE_EQ(middle.back(), 39'999);
  middle[15'000] = -7;
  REQUIRE_EQ(values[25'000], -7);

  long long sum = 0;
  for (int value : view) {
    sum += value;
  }
  REQUIRE_EQ(sum,
             static_cast<long long>(count - 1) * count / 2 - 25'007);
}
