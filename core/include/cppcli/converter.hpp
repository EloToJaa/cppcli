#pragma once

#include "cppcli/format.hpp"

#include <string>
#include <string_view>

namespace cppcli {

[[nodiscard]] std::string convert(std::string_view input,
                                  const Format &input_format,
                                  const Format &output_format);

} // namespace cppcli
