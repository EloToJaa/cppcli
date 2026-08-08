# Repository Guidelines

## Project Overview

`cppcli` is a dependency-free C++23 example CLI. It currently provides help, version, and `greet [NAME]` commands.

## Architecture & Data Flow

`main()` converts `argv` to a non-owning `std::span` and delegates to `run()`. `run()` dispatches on the first argument using `std::string_view`; command handlers receive the remaining span. Successful output goes to `stdout`, usage/input errors go to `stderr`, and handlers return `EXIT_SUCCESS` or `EXIT_FAILURE`.

Keep command parsing allocation-free. Add command-specific behavior in a focused `run_<command>()` function and register it in `run()`.

## Key Directories

- `src/`: C++ application sources; currently the complete CLI is in `src/main.cpp`.
- `build/`: generated Premake files, objects, and binaries; never edit or commit it.

There are currently no test or script directories.

## Development Commands

```sh
premake5 gmake
make -C build config=debug
make -C build config=release
./build/bin/Release/cppcli --help
nix develop
nix run
nix build
```

Premake places binaries in `build/bin/<Configuration>/` and objects in `build/obj/<Configuration>/`.

## Code Conventions & Common Patterns

- Use C++23 and standard-library facilities; avoid dependencies unless necessary.
- Prefer non-owning `std::span` and `std::string_view` when parsing arguments; do not allocate or copy input needlessly.
- Keep constants `constexpr` and internal symbols in an anonymous namespace.
- Use early-return guards for validation and flat command dispatch rather than nested conditionals.
- Name internal constants `kPascalCase` and command handlers `run_snake_case`.
- Write diagnostics to `std::cerr`; write successful command output to `std::cout`.
- Return standard `EXIT_SUCCESS`/`EXIT_FAILURE` values and reject invalid argument counts explicitly.
- No async, dependency injection, or persistent state patterns are present or needed.

## Important Files

- `src/main.cpp`: entry point, usage text, parser, dispatch, and command handlers.
- `premake5.lua`: C++23 workspace, warning flags, configurations, and output paths.
- `flake.nix`: reproducible package, app, and development shell definitions.
- `README.md`: supported build and run workflow.
- `.gitignore`: generated C/C++ and Premake build artifacts.

## Runtime/Tooling Preferences

Premake 5 is the canonical build generator; do not introduce CMake alongside it. The generated GNU Make build uses GCC by default. The Nix development shell supplies Premake, GCC, and Clang tooling on Linux and macOS systems declared in `flake.nix`.

Release builds enable optimization; debug builds enable symbols. Unix builds enable `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`; Windows builds use extra warnings.

## Testing & QA

No automated test framework, coverage target, formatter, or dedicated lint command currently exists. Before changing behavior, add focused tests when test infrastructure is introduced; cover valid commands, aliases, argument bounds, unknown commands, output streams, and exit statuses.

At minimum, regenerate and compile both affected configurations, then exercise behavior directly:

```sh
./build/bin/Debug/cppcli greet
./build/bin/Debug/cppcli greet Ada
./build/bin/Debug/cppcli --version
./build/bin/Debug/cppcli unknown  # must fail and write usage to stderr
```
