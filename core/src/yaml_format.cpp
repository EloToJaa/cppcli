#include "cppcli/format.hpp"

#include "scalar.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

#include <yaml-cpp/yaml.h>

namespace cppcli {
namespace {

[[nodiscard]] Document to_document(const YAML::Node &node) {
  if (!node || node.IsNull()) {
    return nullptr;
  }
  if (node.IsScalar()) {
    const auto scalar = node.Scalar();
    if (node.Tag() == "tag:yaml.org,2002:str" || node.Tag() == "!") {
      return scalar;
    }
    return detail::infer_scalar(scalar);
  }
  if (node.IsSequence()) {
    auto result = Document::array();
    for (const auto &item : node) {
      result.push_back(to_document(item));
    }
    return result;
  }
  if (node.IsMap()) {
    auto result = Document::object();
    for (const auto &entry : node) {
      if (!entry.first.IsScalar()) {
        throw std::runtime_error("YAML mapping keys must be scalars");
      }
      result[entry.first.Scalar()] = to_document(entry.second);
    }
    return result;
  }
  throw std::runtime_error("unsupported YAML node");
}

[[nodiscard]] YAML::Node to_yaml(const Document &document) {
  if (document.is_null()) {
    return YAML::Node{};
  }
  if (document.is_boolean()) {
    return YAML::Node{document.get<bool>()};
  }
  if (document.is_number_integer()) {
    return YAML::Node{document.get<std::int64_t>()};
  }
  if (document.is_number_unsigned()) {
    return YAML::Node{document.get<std::uint64_t>()};
  }
  if (document.is_number_float()) {
    return YAML::Node{document.get<double>()};
  }
  if (document.is_string()) {
    return YAML::Node{document.get<std::string>()};
  }
  if (document.is_array()) {
    YAML::Node result{YAML::NodeType::Sequence};
    for (const auto &item : document) {
      result.push_back(to_yaml(item));
    }
    return result;
  }

  YAML::Node result{YAML::NodeType::Map};
  for (const auto &[key, item] : document.items()) {
    result[key] = to_yaml(item);
  }
  return result;
}
} // namespace

std::string_view YamlFormat::name() const noexcept { return "yaml"; }

Document YamlFormat::parse(std::string_view input) const {
  return to_document(YAML::Load(std::string{input}));
}

std::string YamlFormat::serialize(const Document &document) const {
  return YAML::Dump(to_yaml(document)) + '\n';
}

} // namespace cppcli
