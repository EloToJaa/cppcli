#include "cppcli/format.hpp"

#include <cstdint>
#include <limits>
#include <sstream>
#include <stdexcept>

#include <toml++/toml.hpp>

namespace cppcli {
namespace {

void append_array(toml::array &output, const Document &document);

void insert_value(toml::table &output, std::string_view key,
                  const Document &document) {
  if (document.is_null()) {
    throw std::runtime_error("TOML cannot represent null values");
  }
  if (document.is_object()) {
    toml::table table;
    for (const auto &[child_key, child] : document.items()) {
      insert_value(table, child_key, child);
    }
    output.insert(key, std::move(table));
    return;
  }
  if (document.is_array()) {
    toml::array array;
    append_array(array, document);
    output.insert(key, std::move(array));
    return;
  }
  if (document.is_boolean()) {
    output.insert(key, document.get<bool>());
    return;
  }
  if (document.is_number_integer()) {
    output.insert(key, document.get<std::int64_t>());
    return;
  }
  if (document.is_number_unsigned()) {
    const auto number = document.get<std::uint64_t>();
    if (number >
        static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      throw std::runtime_error("integer is outside TOML's signed 64-bit range");
    }
    output.insert(key, static_cast<std::int64_t>(number));
    return;
  }
  if (document.is_number_float()) {
    output.insert(key, document.get<double>());
    return;
  }
  output.insert(key, document.get<std::string>());
}

void append_array(toml::array &output, const Document &document) {
  for (const auto &item : document) {
    if (item.is_null()) {
      throw std::runtime_error("TOML cannot represent null values");
    }
    if (item.is_object()) {
      toml::table table;
      for (const auto &[key, child] : item.items()) {
        insert_value(table, key, child);
      }
      output.push_back(std::move(table));
      continue;
    }
    if (item.is_array()) {
      toml::array array;
      append_array(array, item);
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
} // namespace

std::string_view TomlFormat::name() const noexcept { return "toml"; }

Document TomlFormat::parse(std::string_view input) const {
  const auto table = toml::parse(input);
  std::ostringstream json;
  json << toml::json_formatter{table};
  return Document::parse(json.str());
}

std::string TomlFormat::serialize(const Document &document) const {
  if (!document.is_object()) {
    throw std::runtime_error(
        "TOML output requires an object at the document root");
  }
  toml::table table;
  for (const auto &[key, item] : document.items()) {
    insert_value(table, key, item);
  }
  std::ostringstream output;
  output << table;
  return output.str() + '\n';
}

} // namespace cppcli
