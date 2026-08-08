#include "cppcli/converter.hpp"

#include <CLI/CLI.hpp>

#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
[[nodiscard]] std::string read_all(std::istream &input) {
  return {std::istreambuf_iterator<char>{input},
          std::istreambuf_iterator<char>{}};
}

int run_conversion(const std::string &input_path, const std::string &from,
                   const std::string &to) {
  const auto input_format = cppcli::parse_format(from);
  const auto output_format = cppcli::parse_format(to);

  if (input_path == "-") {
    std::print(
        "{}", cppcli::convert(read_all(std::cin), input_format, output_format));
    return EXIT_SUCCESS;
  }

  std::ifstream input{input_path, std::ios::binary};
  if (!input) {
    throw std::runtime_error("cannot open input file '" + input_path + "'");
  }
  std::print("{}",
             cppcli::convert(read_all(input), input_format, output_format));
  return EXIT_SUCCESS;
}
} // namespace

int main(int argc, char *argv[]) {
  CLI::App app{"Convert data between JSON, XML, YAML, and TOML", "cppcli"};
  app.set_version_flag("-v,--version", "cppcli 0.2.0");
  app.require_subcommand(0, 1);

  std::string input_format;
  std::string output_format;
  std::string input_path{"-"};
  const std::vector<std::string> formats{"json", "xml", "yaml", "toml"};

  auto *convert = app.add_subcommand("convert", "Convert structured data");
  convert->add_option("-f,--from", input_format, "Input format")
      ->required()
      ->check(CLI::IsMember(formats));
  convert->add_option("-t,--to", output_format, "Output format")
      ->required()
      ->check(CLI::IsMember(formats));
  convert
      ->add_option("input", input_path,
                   "Input file; omit or use '-' to read from stdin")
      ->check(CLI::ExistingFile | CLI::IsMember({"-"}));

  if (argc == 1) {
    std::print("{}", app.help());
    return EXIT_SUCCESS;
  }

  CLI11_PARSE(app, argc, argv);

  try {
    if (*convert) {
      return run_conversion(input_path, input_format, output_format);
    }
  } catch (const std::exception &error) {
    std::println(std::cerr, "cppcli: {}", error.what());
    return EXIT_FAILURE;
  }

  std::print("{}", app.help());
  return EXIT_SUCCESS;
}
