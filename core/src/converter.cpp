#include "cppcli/converter.hpp"

namespace cppcli {

std::string convert(std::string_view input, const Format &input_format,
                    const Format &output_format) {
  return output_format.serialize(input_format.parse(input));
}

} // namespace cppcli
