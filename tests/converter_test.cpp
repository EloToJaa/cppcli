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

int main() {
  using cppcli::Format;
  constexpr std::array formats{Format::json, Format::xml, Format::yaml,
                               Format::toml};
  constexpr std::array<std::string_view, 4> inputs{
      R"({"name":"Ada","active":true,"count":2,"tags":["a","b"]})",
      R"(<root><name>Ada</name><active>true</active><count>2</count><tags>a</tags><tags>b</tags></root>)",
      "name: Ada\nactive: true\ncount: 2\ntags: [a, b]\n",
      "name = \"Ada\"\nactive = true\ncount = 2\ntags = [\"a\", \"b\"]\n"};

  for (std::size_t input = 0; input < formats.size(); ++input) {
    for (const auto output : formats) {
      try {
        expect(!cppcli::convert(inputs[input], formats[input], output).empty(),
               "every supported format pair produces output");
      } catch (const std::exception &error) {
        std::cerr << "FAIL: conversion matrix entry threw: " << error.what()
                  << '\n';
        ++failures;
      }
    }
  }

  const auto repeated_xml = cppcli::convert(
      "<items><item>1</item><item>2</item></items>", Format::xml, Format::json);
  expect(repeated_xml.find("[\n      1,\n      2\n    ]") != std::string::npos,
         "repeated XML elements become an array");

  const auto attributed_xml = cppcli::convert(
      R"(<person id="7"><name>Ada</name></person>)", Format::xml, Format::json);
  expect(attributed_xml.find(R"("@id": "7")") != std::string::npos,
         "XML attributes use @-prefixed object keys");

  expect_throws([] { (void)cppcli::convert("{", Format::json, Format::yaml); },
                "malformed JSON is rejected");
  expect_throws(
      [] { (void)cppcli::convert("<root>", Format::xml, Format::json); },
      "malformed XML is rejected");
  expect_throws(
      [] { (void)cppcli::convert("key =", Format::toml, Format::json); },
      "malformed TOML is rejected");
  expect_throws(
      [] {
        (void)cppcli::convert("{\"value\":null}", Format::json, Format::toml);
      },
      "TOML conversion rejects null values");

  return failures == 0 ? 0 : 1;
}
