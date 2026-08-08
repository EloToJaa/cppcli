#pragma once

#include <string>
#include <string_view>

namespace cppcli {

enum class Format { json, xml, yaml, toml };

[[nodiscard]] Format parse_format(std::string_view value);
[[nodiscard]] std::string convert(std::string_view input, Format input_format,
                                  Format output_format);

} // namespace cppcli
