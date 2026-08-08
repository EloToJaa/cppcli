#include "cppcli/format.hpp"

#include "scalar.hpp"

#include <format>
#include <sstream>
#include <stdexcept>
#include <string>

#include <pugixml.hpp>

namespace cppcli {
namespace {

[[nodiscard]] Document to_document(const pugi::xml_node &element) {
  bool has_element_children = false;
  for (const auto &child : element.children()) {
    if (child.type() == pugi::node_element) {
      has_element_children = true;
      break;
    }
  }
  const bool has_attributes = element.first_attribute();
  if (!has_element_children && !has_attributes) {
    return detail::infer_scalar(element.text().as_string());
  }

  auto result = Document::object();
  for (const auto &attribute : element.attributes()) {
    result[std::string{"@"} + attribute.name()] = attribute.value();
  }

  for (const auto &child : element.children()) {
    if (child.type() != pugi::node_element) {
      continue;
    }
    auto child_value = to_document(child);
    const std::string key{child.name()};
    if (!result.contains(key)) {
      result[key] = std::move(child_value);
      continue;
    }
    if (!result[key].is_array()) {
      auto repeated = Document::array();
      repeated.push_back(std::move(result[key]));
      result[key] = std::move(repeated);
    }
    result[key].push_back(std::move(child_value));
  }

  const std::string text = element.text().as_string();
  if (!text.empty() && (has_attributes || !result.empty())) {
    result["#text"] = detail::infer_scalar(text);
  }
  return result;
}

[[nodiscard]] std::string scalar_text(const Document &document) {
  if (document.is_null()) {
    return "null";
  }
  if (document.is_boolean()) {
    return document.get<bool>() ? "true" : "false";
  }
  if (document.is_string()) {
    return document.get<std::string>();
  }
  return document.dump();
}

void append_value(pugi::xml_node element, const Document &document);

void append_child(pugi::xml_node parent, std::string_view name,
                  const Document &document) {
  if (document.is_array()) {
    for (const auto &item : document) {
      append_child(parent, name, item);
    }
    return;
  }
  auto child = parent.append_child(std::string{name}.c_str());
  append_value(child, document);
}

void append_value(pugi::xml_node element, const Document &document) {
  if (!document.is_object()) {
    if (document.is_array()) {
      for (const auto &item : document) {
        append_child(element, "item", item);
      }
      return;
    }
    element.text().set(scalar_text(document).c_str());
    return;
  }

  for (const auto &[key, item] : document.items()) {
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
    append_child(element, key, item);
  }
}
} // namespace

std::string_view XmlFormat::name() const noexcept { return "xml"; }

Document XmlFormat::parse(std::string_view input) const {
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
  auto value = Document::object();
  value[root.name()] = to_document(root);
  return value;
}

std::string XmlFormat::serialize(const Document &document) const {
  pugi::xml_document output_document;
  if (document.is_object() && document.size() == 1 &&
      !document.begin().key().starts_with('@') &&
      document.begin().key() != "#text") {
    append_child(output_document, document.begin().key(),
                 document.begin().value());
  } else {
    auto root = output_document.append_child("root");
    append_value(root, document);
  }
  std::ostringstream output;
  output_document.save(output, "  ", pugi::format_default, pugi::encoding_utf8);
  return output.str();
}

} // namespace cppcli
