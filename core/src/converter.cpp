#include "cppcli/converter.hpp"

#include <charconv>
#include <cstdint>
#include <format>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <pugixml.hpp>
#include <toml++/toml.hpp>
#include <yaml-cpp/yaml.h>

namespace cppcli {
namespace {
using Value = nlohmann::ordered_json;

[[nodiscard]] Value infer_scalar(std::string_view value) {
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

[[nodiscard]] Value yaml_to_value(const YAML::Node &node) {
  if (!node || node.IsNull()) {
    return nullptr;
  }
  if (node.IsScalar()) {
    const auto scalar = node.Scalar();
    if (node.Tag() == "tag:yaml.org,2002:str" || node.Tag() == "!") {
      return scalar;
    }
    return infer_scalar(scalar);
  }
  if (node.IsSequence()) {
    auto result = Value::array();
    for (const auto &item : node) {
      result.push_back(yaml_to_value(item));
    }
    return result;
  }
  if (node.IsMap()) {
    auto result = Value::object();
    for (const auto &entry : node) {
      if (!entry.first.IsScalar()) {
        throw std::runtime_error("YAML mapping keys must be scalars");
      }
      result[entry.first.Scalar()] = yaml_to_value(entry.second);
    }
    return result;
  }
  throw std::runtime_error("unsupported YAML node");
}

[[nodiscard]] YAML::Node value_to_yaml(const Value &value) {
  if (value.is_null()) {
    return YAML::Node{};
  }
  if (value.is_boolean()) {
    return YAML::Node{value.get<bool>()};
  }
  if (value.is_number_integer()) {
    return YAML::Node{value.get<std::int64_t>()};
  }
  if (value.is_number_unsigned()) {
    return YAML::Node{value.get<std::uint64_t>()};
  }
  if (value.is_number_float()) {
    return YAML::Node{value.get<double>()};
  }
  if (value.is_string()) {
    return YAML::Node{value.get<std::string>()};
  }
  if (value.is_array()) {
    YAML::Node result{YAML::NodeType::Sequence};
    for (const auto &item : value) {
      result.push_back(value_to_yaml(item));
    }
    return result;
  }

  YAML::Node result{YAML::NodeType::Map};
  for (const auto &[key, item] : value.items()) {
    result[key] = value_to_yaml(item);
  }
  return result;
}

[[nodiscard]] Value xml_element_to_value(const pugi::xml_node &element) {
  bool has_element_children = false;
  for (const auto &child : element.children()) {
    if (child.type() == pugi::node_element) {
      has_element_children = true;
      break;
    }
  }
  const bool has_attributes = element.first_attribute();
  if (!has_element_children && !has_attributes) {
    return infer_scalar(element.text().as_string());
  }

  auto result = Value::object();
  for (const auto &attribute : element.attributes()) {
    result[std::string{"@"} + attribute.name()] = attribute.value();
  }

  for (const auto &child : element.children()) {
    if (child.type() != pugi::node_element) {
      continue;
    }
    auto child_value = xml_element_to_value(child);
    const std::string key{child.name()};
    if (!result.contains(key)) {
      result[key] = std::move(child_value);
      continue;
    }
    if (!result[key].is_array()) {
      auto repeated = Value::array();
      repeated.push_back(std::move(result[key]));
      result[key] = std::move(repeated);
    }
    result[key].push_back(std::move(child_value));
  }

  const std::string text = element.text().as_string();
  if (!text.empty() && (has_attributes || !result.empty())) {
    result["#text"] = infer_scalar(text);
  }
  return result;
}

[[nodiscard]] std::string scalar_text(const Value &value) {
  if (value.is_null()) {
    return "null";
  }
  if (value.is_boolean()) {
    return value.get<bool>() ? "true" : "false";
  }
  if (value.is_string()) {
    return value.get<std::string>();
  }
  return value.dump();
}

void append_xml_value(pugi::xml_node element, const Value &value);

void append_xml_child(pugi::xml_node parent, std::string_view name,
                      const Value &value) {
  if (value.is_array()) {
    for (const auto &item : value) {
      append_xml_child(parent, name, item);
    }
    return;
  }
  auto child = parent.append_child(std::string{name}.c_str());
  append_xml_value(child, value);
}

void append_xml_value(pugi::xml_node element, const Value &value) {
  if (!value.is_object()) {
    if (value.is_array()) {
      for (const auto &item : value) {
        append_xml_child(element, "item", item);
      }
      return;
    }
    element.text().set(scalar_text(value).c_str());
    return;
  }

  for (const auto &[key, item] : value.items()) {
    if (key.starts_with('@')) {
      if (!item.is_primitive() || item.is_null()) {
        throw std::runtime_error("XML attributes must be non-null scalars");
      }
      element.append_attribute(key.c_str() + 1)
          .set_value(scalar_text(item).c_str());
      continue;
    }
    if (key == "#text") {
      if (!item.is_primitive()) {
        throw std::runtime_error("XML #text must be a scalar");
      }
      element.text().set(scalar_text(item).c_str());
      continue;
    }
    append_xml_child(element, key, item);
  }
}

void append_toml_array(toml::array &output, const Value &value);

void insert_toml(toml::table &output, std::string_view key,
                 const Value &value) {
  if (value.is_null()) {
    throw std::runtime_error("TOML cannot represent null values");
  }
  if (value.is_object()) {
    toml::table table;
    for (const auto &[child_key, child] : value.items()) {
      insert_toml(table, child_key, child);
    }
    output.insert(key, std::move(table));
    return;
  }
  if (value.is_array()) {
    toml::array array;
    append_toml_array(array, value);
    output.insert(key, std::move(array));
    return;
  }
  if (value.is_boolean()) {
    output.insert(key, value.get<bool>());
    return;
  }
  if (value.is_number_integer()) {
    output.insert(key, value.get<std::int64_t>());
    return;
  }
  if (value.is_number_unsigned()) {
    const auto number = value.get<std::uint64_t>();
    if (number >
        static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      throw std::runtime_error("integer is outside TOML's signed 64-bit range");
    }
    output.insert(key, static_cast<std::int64_t>(number));
    return;
  }
  if (value.is_number_float()) {
    output.insert(key, value.get<double>());
    return;
  }
  output.insert(key, value.get<std::string>());
}

void append_toml_array(toml::array &output, const Value &value) {
  for (const auto &item : value) {
    if (item.is_null()) {
      throw std::runtime_error("TOML cannot represent null values");
    }
    if (item.is_object()) {
      toml::table table;
      for (const auto &[key, child] : item.items()) {
        insert_toml(table, key, child);
      }
      output.push_back(std::move(table));
      continue;
    }
    if (item.is_array()) {
      toml::array array;
      append_toml_array(array, item);
      output.push_back(std::move(array));
      continue;
    }
    if (item.is_boolean()) {
      output.push_back(item.get<bool>());
    } else if (item.is_number_integer()) {
      output.push_back(item.get<std::int64_t>());
    } else if (item.is_number_unsigned()) {
      const auto number = item.get<std::uint64_t>();
      if (number > static_cast<std::uint64_t>(
                       std::numeric_limits<std::int64_t>::max())) {
        throw std::runtime_error(
            "integer is outside TOML's signed 64-bit range");
      }
      output.push_back(static_cast<std::int64_t>(number));
    } else if (item.is_number_float()) {
      output.push_back(item.get<double>());
    } else {
      output.push_back(item.get<std::string>());
    }
  }
}

[[nodiscard]] Value parse_input(std::string_view input, Format format) {
  switch (format) {
  case Format::json:
    return Value::parse(input);
  case Format::yaml:
    return yaml_to_value(YAML::Load(std::string{input}));
  case Format::toml: {
    const auto table = toml::parse(input);
    std::ostringstream json;
    json << toml::json_formatter{table};
    return Value::parse(json.str());
  }
  case Format::xml: {
    pugi::xml_document document;
    const auto result = document.load_buffer(input.data(), input.size());
    if (!result) {
      throw std::runtime_error(
          std::format("invalid XML: {}", result.description()));
    }
    const auto root = document.document_element();
    if (!root) {
      throw std::runtime_error("XML input has no root element");
    }
    auto value = Value::object();
    value[root.name()] = xml_element_to_value(root);
    return value;
  }
  }
  throw std::runtime_error("unknown input format");
}

[[nodiscard]] std::string serialize(const Value &value, Format format) {
  switch (format) {
  case Format::json:
    return value.dump(2) + '\n';
  case Format::yaml:
    return YAML::Dump(value_to_yaml(value)) + '\n';
  case Format::toml: {
    if (!value.is_object()) {
      throw std::runtime_error(
          "TOML output requires an object at the document root");
    }
    toml::table table;
    for (const auto &[key, item] : value.items()) {
      insert_toml(table, key, item);
    }
    std::ostringstream output;
    output << table;
    return output.str() + '\n';
  }
  case Format::xml: {
    pugi::xml_document document;
    if (value.is_object() && value.size() == 1 &&
        !value.begin().key().starts_with('@') &&
        value.begin().key() != "#text") {
      append_xml_child(document, value.begin().key(), value.begin().value());
    } else {
      auto root = document.append_child("root");
      append_xml_value(root, value);
    }
    std::ostringstream output;
    document.save(output, "  ", pugi::format_default, pugi::encoding_utf8);
    return output.str();
  }
  }
  throw std::runtime_error("unknown output format");
}
} // namespace

Format parse_format(std::string_view value) {
  if (value == "json") {
    return Format::json;
  }
  if (value == "xml") {
    return Format::xml;
  }
  if (value == "yaml" || value == "yml") {
    return Format::yaml;
  }
  if (value == "toml") {
    return Format::toml;
  }
  throw std::invalid_argument(std::format("unsupported format '{}'", value));
}

std::string convert(std::string_view input, Format input_format,
                    Format output_format) {
  return serialize(parse_input(input, input_format), output_format);
}

} // namespace cppcli
