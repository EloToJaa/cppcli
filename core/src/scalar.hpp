#pragma once

#include "cppcli/format.hpp"

#include <charconv>
#include <cstdint>
#include <string_view>
#include <system_error>

namespace cppcli::detail {

[[nodiscard]] inline Document infer_scalar(std::string_view value) {
  if (value == "null" || value == "Null" || value == "NULL" || value == "~") {
    return nullptr;
  }
  if (value == "true" || value == "True" || value == "TRUE") {
    return true;
  }
  if (value == "false" || value == "False" || value == "FALSE") {
    return false;
  }

  std::int64_t integer{};
  const auto integer_result =
      std::from_chars(value.data(), value.data() + value.size(), integer);
  if (integer_result.ec == std::errc{} &&
      integer_result.ptr == value.data() + value.size()) {
    return integer;
  }

  double floating_point{};
  const auto float_result = std::from_chars(
      value.data(), value.data() + value.size(), floating_point);
  if (float_result.ec == std::errc{} &&
      float_result.ptr == value.data() + value.size()) {
    return floating_point;
  }

  return value;
}

} // namespace cppcli::detail
