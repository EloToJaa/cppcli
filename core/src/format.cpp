#include "cppcli/format.hpp"

#include <array>
#include <format>
#include <stdexcept>

namespace cppcli {

const Format &format_for(std::string_view name) {
  static const JsonFormat json;
  static const XmlFormat xml;
  static const YamlFormat yaml;
  static const TomlFormat toml;
  static const std::array<const Format *, 4> formats{&json, &xml, &yaml, &toml};

  if (name == "yml") {
    return yaml;
  }
  for (const auto *format : formats) {
    if (format->name() == name) {
      return *format;
    }
  }
  throw std::invalid_argument(std::format("unsupported format '{}'", name));
}

} // namespace cppcli
