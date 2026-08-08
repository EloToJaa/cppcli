#include <cstdlib>
#include <iostream>
#include <span>
#include <string_view>

namespace {
constexpr std::string_view kProgramName = "cppcli";
constexpr std::string_view kVersion = "0.1.0";

void print_usage(std::ostream& output) {
    output << "Usage: " << kProgramName << " <command> [arguments]\n\n"
           << "Commands:\n"
           << "  greet [NAME]  Print a greeting (default: world)\n"
           << "  help          Show this help message\n"
           << "  version       Show the version\n";
}

int run_greet(std::span<const char* const> arguments) {
    if (arguments.size() > 1) {
        std::cerr << kProgramName << ": greet accepts at most one name\n";
        return EXIT_FAILURE;
    }

    const auto name = arguments.empty() ? std::string_view{"world"}
                                        : std::string_view{arguments.front()};
    std::cout << "Hello, " << name << "!\n";
    return EXIT_SUCCESS;
}

int run(std::span<const char* const> arguments) {
    if (arguments.empty()) {
        print_usage(std::cout);
        return EXIT_SUCCESS;
    }

    const std::string_view command{arguments.front()};
    const auto command_arguments = arguments.subspan(1);
    if (command == "help" || command == "--help" || command == "-h") {
        print_usage(std::cout);
        return EXIT_SUCCESS;
    }
    if (command == "version" || command == "--version" || command == "-v") {
        std::cout << kProgramName << " " << kVersion << '\n';
        return EXIT_SUCCESS;
    }
    if (command == "greet") {
        return run_greet(command_arguments);
    }

    std::cerr << kProgramName << ": unknown command '" << command << "'\n\n";
    print_usage(std::cerr);
    return EXIT_FAILURE;
}
}  // namespace

int main(int argc, char* argv[]) {
    return run(std::span<const char* const>{argv + 1, static_cast<std::size_t>(argc - 1)});
}
