#include "cppcli/converter.hpp"

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <string_view>

namespace {
int failures = 0;

void expect(bool condition, std::string_view message) {
  if (condition) {
    return;
  }
  std::cerr << "FAIL: " << message << '\n';
  ++failures;
}

template <typename Function>
void expect_throws(Function &&function, std::string_view message) {
  try {
    function();
    expect(false, message);
  } catch (const std::exception &) {
  }
}
} // namespace

class PassthroughFormat final : public cppcli::Format {
public:
  [[nodiscard]] std::string_view name() const noexcept override {
    return "passthrough";
  }

  [[nodiscard]] cppcli::Document parse(std::string_view input) const override {
    return std::string{input};
  }

  [[nodiscard]] std::string
  serialize(const cppcli::Document &document) const override {
    return document.get<std::string>();
  }
};

int main() {
  const cppcli::JsonFormat json;
  const cppcli::XmlFormat xml;
  const cppcli::YamlFormat yaml;
  const cppcli::TomlFormat toml;
  const std::array<const cppcli::Format *, 4> formats{&json, &xml, &yaml,
                                                      &toml};
  constexpr std::array<std::string_view, 4> inputs{
      R"({"name":"Ada","active":true,"count":2,"tags":["a","b"]})",
      R"(<root><name>Ada</name><active>true</active><count>2</count><tags>a</tags><tags>b</tags></root>)",
      "name: Ada\nactive: true\ncount: 2\ntags: [a, b]\n",
      "name = \"Ada\"\nactive = true\ncount = 2\ntags = [\"a\", \"b\"]\n"};

  for (std::size_t input = 0; input < formats.size(); ++input) {
    for (const auto *output : formats) {
      try {
        expect(
            !cppcli::convert(inputs[input], *formats[input], *output).empty(),
            "every supported format pair produces output");
      } catch (const std::exception &error) {
        std::cerr << "FAIL: conversion matrix entry threw: " << error.what()
                  << '\n';
        ++failures;
      }
    }
  }

  expect(cppcli::format_for("json").name() == "json",
         "the built-in factory resolves formats by name");
  expect(cppcli::format_for("yml").name() == "yaml",
         "the built-in factory supports the YAML alias");

  const auto repeated_xml =
      cppcli::convert("<items><item>1</item><item>2</item></items>", xml, json);
  expect(repeated_xml.find("[\n      1,\n      2\n    ]") != std::string::npos,
         "repeated XML elements become an array");

  const auto attributed_xml =
      cppcli::convert(R"(<person id="7"><name>Ada</name></person>)", xml, json);
  expect(attributed_xml.find(R"("@id": "7")") != std::string::npos,
         "XML attributes use @-prefixed object keys");

  expect_throws([] { (void)cppcli::format_for("csv"); },
                "unknown formats are rejected");
  expect_throws([&] { (void)cppcli::convert("{", json, yaml); },
                "malformed JSON is rejected");
  expect_throws([&] { (void)cppcli::convert("<root>", xml, json); },
                "malformed XML is rejected");
  expect_throws([&] { (void)cppcli::convert("key =", toml, json); },
                "malformed TOML is rejected");
  expect_throws([&] { (void)cppcli::convert("{\"value\":null}", json, toml); },
                "TOML conversion rejects null values");

  const PassthroughFormat passthrough;
  expect(cppcli::convert("custom", passthrough, passthrough) == "custom",
         "a new format works without changing conversion logic");

  return failures == 0 ? 0 : 1;
}
