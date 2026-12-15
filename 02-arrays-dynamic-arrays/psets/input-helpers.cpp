#include <charconv>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace dsa {
std::string next_token(std::istream &in) {
  std::string tok;
  if (!(in >> tok)) {
    throw std::invalid_argument("unexpected end of input");
  }
  return tok;
}
std::size_t parse_size_t(std::string_view tok) {
  if (tok.empty()) {
    throw std::invalid_argument("empty unsigned token");
  }
  std::size_t value = 0;
  auto [ptr, ec] = std::from_chars(tok.data(), tok.data() + tok.size(), value);
  if (ec != std::errc{} || ptr != tok.data() + tok.size()) {
    throw std::invalid_argument("invalid unsigned integer token");
  }
  return value;
}
std::int64_t parse_int64_t(std::string_view tok) {
  if (tok.empty()) {
    throw std::invalid_argument("empty signed token");
  }
  std::int64_t value = 0;
  auto [ptr, ec] = std::from_chars(tok.data(), tok.data() + tok.size(), value);
  if (ec != std::errc{} || ptr != tok.data() + tok.size()) {
    throw std::invalid_argument("invalid signed integer token");
  }
  return value;
}
std::int64_t checked_add(std::int64_t a, std::int64_t b) {
  std::int64_t result = 0;
  if (__builtin_add_overflow(a, b, &result)) {
    throw std::overflow_error("signed 64-bit integer overflow");
  }
  return result;
}
} // namespace dsa