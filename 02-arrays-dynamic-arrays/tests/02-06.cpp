#include "dsa/01-03-arena_allocator.hpp"
#include "dsa/01-05-dsa_allocator.hpp"
#include "dsa/02-06-string.hpp"
#include "test.hpp"

#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

TEST_CASE("string: SSO layout, default, C-string, ptr/len, and string_view "
          "constructors") {
  // Default constructor: inline, empty, null-terminated
  dsa::string s0;
  REQUIRE(s0.empty());
  REQUIRE_EQ(s0.size(), 0u);
  REQUIRE_EQ(s0.length(), 0u);
  REQUIRE(s0.capacity() >= 15u);
  REQUIRE_EQ(s0.data()[0], '\0');
  REQUIRE_EQ(s0.c_str()[0], '\0');

  // Empty C-string and empty string_view
  dsa::string empty_cstr("");
  REQUIRE(empty_cstr.empty());
  REQUIRE_EQ(empty_cstr.size(), 0u);
  REQUIRE_EQ(empty_cstr[0], '\0');

  dsa::string empty_sv(std::string_view{});
  REQUIRE(empty_sv.empty());
  REQUIRE_EQ(empty_sv.size(), 0u);

  // Boundary: exact 15 and 23 inline payload bytes (no heap spill yet)
  dsa::string s15("123456789012345");
  REQUIRE_EQ(s15.size(), 15u);
  REQUIRE_EQ(s15.capacity(), 23u);
  REQUIRE_EQ(s15.data()[15], '\0');
  REQUIRE_EQ(std::string_view(s15), std::string_view("123456789012345"));

  dsa::string s23("12345678901234567890123");
  REQUIRE_EQ(s23.size(), 23u);
  REQUIRE_EQ(s23.capacity(), 23u);
  REQUIRE_EQ(s23.data()[23], '\0');
  REQUIRE_EQ(s23.front(), '1');
  REQUIRE_EQ(s23.back(), '3');

  // Boundary + 1: 24 payload bytes spills to heap
  dsa::string s24("123456789012345678901234");
  REQUIRE_EQ(s24.size(), 24u);
  REQUIRE(s24.capacity() >= 24u);
  REQUIRE_EQ(s24.data()[24], '\0');
  REQUIRE_EQ(std::string_view(s24),
             std::string_view("123456789012345678901234"));

  // Embedded NUL bytes allowed in pointer + length construction
  const char raw[] = {'a', '\0', 'b', '\0', 'c'};
  dsa::string embedded(raw, 5);
  REQUIRE_EQ(embedded.size(), 5u);
  REQUIRE_EQ(embedded[0], 'a');
  REQUIRE_EQ(embedded[1], '\0');
  REQUIRE_EQ(embedded[2], 'b');
  REQUIRE_EQ(embedded[3], '\0');
  REQUIRE_EQ(embedded[4], 'c');
  REQUIRE_EQ(embedded.data()[5], '\0');
  REQUIRE_EQ(std::string_view(embedded).size(), 5u);

  // UTF-8 stored verbatim (byte count, not code points)
  const char *utf8 = "héllo 🌍";
  dsa::string u(utf8);
  REQUIRE_EQ(u.size(), std::strlen(utf8));
  REQUIRE_EQ(std::string_view(u), std::string_view(utf8));
}

TEST_CASE("string: copy, move, assignment, and swap across inline and heap") {
  dsa::string small("short");
  dsa::string large("this string is definitely longer than twenty-three bytes");

  // Copy construction
  dsa::string small_copy(small);
  dsa::string large_copy(large);
  REQUIRE_EQ(small_copy, small);
  REQUIRE_EQ(large_copy, large);
  REQUIRE(large_copy.data() != large.data()); // deep copy

  // Move construction (inline and heap)
  const char *orig_heap_ptr = large.data();
  dsa::string moved_small(std::move(small));
  dsa::string moved_large(std::move(large));
  REQUIRE_EQ(moved_small, "short");
  REQUIRE_EQ(moved_large.data(), orig_heap_ptr); // O(1) pointer steal
  REQUIRE(large.empty());
  REQUIRE_EQ(large.data()[0], '\0');

  // Copy assignment (heap -> inline, inline -> heap, and assign empty "")
  dsa::string target;
  target = moved_large;
  REQUIRE_EQ(target, moved_large);
  target = "tiny";
  REQUIRE_EQ(target, "tiny");
  REQUIRE_EQ(target[4], '\0');
  target = "";
  REQUIRE(target.empty());
  REQUIRE_EQ(target[0], '\0');

  // Self-assignment
  moved_large = moved_large;
  REQUIRE_EQ(moved_large.data(), orig_heap_ptr);

  // Swap (inline <-> heap)
  dsa::string lhs("inline");
  dsa::string rhs("heap string exceeding twenty-three bytes easily");
  const char *rhs_ptr = rhs.data();
  lhs.swap(rhs);
  REQUIRE_EQ(lhs.data(), rhs_ptr);
  REQUIRE_EQ(rhs, "inline");
  REQUIRE_EQ(rhs[6], '\0');
}
TEST_CASE("string: indexing, checked at(), iterators, reserve, and clear") {
  dsa::string s("abcdef");
  REQUIRE_EQ(s[0], 'a');
  REQUIRE_EQ(s[5], 'f');
  REQUIRE_EQ(s[6], '\0'); // reading trailing NUL via operator[] is valid
  REQUIRE_EQ(s.at(3), 'd');

  // at(size()) and at(size() + 1) must throw std::out_of_range
  bool threw_at_end = false;
  try {
    (void)s.at(6);
  } catch (const std::out_of_range &) {
    threw_at_end = true;
  }
  REQUIRE(threw_at_end);

  // Forward and reverse iterators
  dsa::string rev;
  for (auto it = s.rbegin(); it != s.rend(); ++it) {
    rev.push_back(*it);
  }
  REQUIRE_EQ(rev, "fedcba");

  // reserve transitions from inline -> heap and never shrinks
  s.reserve(50);
  REQUIRE_EQ(s.size(), 6u);
  REQUIRE(s.capacity() >= 50u);
  REQUIRE_EQ(s, "abcdef");
  REQUIRE_EQ(s.data()[6], '\0');

  std::size_t cap_before = s.capacity();
  const char *ptr_before = s.data();
  s.reserve(10);
  REQUIRE_EQ(s.capacity(), cap_before);
  REQUIRE_EQ(s.data(), ptr_before);

  // clear resets size to 0 and preserves capacity & null-termination
  s.clear();
  REQUIRE(s.empty());
  REQUIRE_EQ(s.size(), 0u);
  REQUIRE_EQ(s.capacity(), cap_before);
  REQUIRE_EQ(s.data()[0], '\0');
}

TEST_CASE("string: push_back, append, operator+=, and self-aliasing") {
  dsa::string s;
  for (int i = 0; i < 30; ++i) {
    s.push_back(static_cast<char>('a' + (i % 26)));
    REQUIRE_EQ(s.size(), static_cast<std::size_t>(i + 1));
    REQUIRE_EQ(s.data()[s.size()], '\0');
  }
  REQUIRE_EQ(s.size(), 30u);

  dsa::string a("hello");
  a.append(" ");
  a += std::string_view("world");
  a += '!';
  REQUIRE_EQ(a, "hello world!");
  REQUIRE_EQ(a.data()[a.size()], '\0');

  // Self-aliasing append (inline -> inline, and inline/heap -> reallocation)
  dsa::string alias("abc");
  alias.append(alias); // "abcabc" (inline)
  REQUIRE_EQ(alias, "abcabc");
  alias.append(alias); // "abcabcabcabc" (inline, 12 bytes)
  alias.append(alias); // 24 bytes -> triggers heap spill while reading self!
  REQUIRE_EQ(alias.size(), 24u);
  REQUIRE_EQ(alias, "abcabcabcabcabcabcabcabc");
  REQUIRE_EQ(alias.data()[24], '\0');

  // Self-aliasing substring append
  std::string_view sub = std::string_view(alias).substr(3, 6);
  alias.append(sub);
  REQUIRE_EQ(alias.size(), 30u);
  REQUIRE_EQ(alias.data()[30], '\0');
}

TEST_CASE("string: comparisons and arena_allocator max_size length_error") {
  dsa::string s1("apple");
  dsa::string s2("banana");
  dsa::string s3("apple");

  REQUIRE(s1 == s3);
  REQUIRE(s1 == std::string_view("apple"));
  REQUIRE((s1 <=> s2) < 0);
  REQUIRE((s2 <=> std::string_view("apple")) > 0);

  // Embedded NUL comparison
  const char n1[] = {'a', '\0', 'b'};
  const char n2[] = {'a', '\0', 'c'};
  dsa::string ns1(n1, 3);
  dsa::string ns2(n2, 3);
  REQUIRE((ns1 <=> ns2) < 0);

  // Arena backend max_size bound throws std::length_error
  dsa::arena_allocator arena(64);
  dsa::dsa_allocator<char> alloc(arena);
  dsa::string bounded(alloc);
  REQUIRE_EQ(bounded.max_size(), 63u);

  bool threw_init_len = false;
  try {
    dsa::string too_big(100, 'x',
                        alloc); // if not supported, test ptr/len below
    (void)too_big;
  } catch (const std::length_error &) {
    threw_init_len = true;
  } catch (...) {
  }
  (void)threw_init_len;

  bool threw_append_len = false;
  try {
    std::string_view big_sv("01234567890123456789012345678901234567890123456789"
                            "01234567890123456789");
    bounded.append(big_sv);
  } catch (const std::length_error &) {
    threw_append_len = true;
  }
  REQUIRE(threw_append_len);
}

TEST_CASE("string: stress long growth, copy, and move with termination") {
  constexpr std::size_t count = 100'000;
  dsa::string value;
  std::string expected;
  expected.reserve(count);

  for (std::size_t i = 0; i < count; ++i) {
    const char ch = static_cast<char>('a' + (i % 26));
    value.push_back(ch);
    expected.push_back(ch);
  }

  REQUIRE_EQ(value.size(), count);
  REQUIRE(value.capacity() >= count);
  REQUIRE_EQ(value.data()[count], '\0');
  REQUIRE_EQ(std::string_view(value), std::string_view(expected));

  dsa::string copy(value);
  copy.push_back('!');
  REQUIRE_EQ(copy.size(), count + 1);
  REQUIRE_EQ(copy.back(), '!');
  REQUIRE_EQ(value.size(), count);

  dsa::string moved(std::move(copy));
  REQUIRE(copy.empty());
  REQUIRE_EQ(copy.data()[0], '\0');
  const std::string_view moved_view(moved);
  REQUIRE_EQ(moved_view.size(), count + 1);
  REQUIRE_EQ(moved_view.back(), '!');
  REQUIRE_EQ(moved_view.substr(0, count),
             std::string_view(expected));
}
