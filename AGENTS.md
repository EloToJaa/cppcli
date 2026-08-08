# Repository Guidelines

## Project Overview

`cppcli` is a C++23 converter for JSON, XML, YAML, and TOML. It ships a reusable conversion library and a CLI11-based executable so other interfaces can use the core without depending on CLI concerns.

## Architecture & Data Flow

`cli/src/main.cpp` owns argument parsing, file/stdin I/O, diagnostics, and exit statuses. It calls the public API in `core/include/cppcli/converter.hpp`. `core/src/converter.cpp` parses input into an internal `nlohmann::ordered_json` value, then serializes that value to the requested format.

Keep interface concerns out of `cppcli-core`. New frontends should link the core library and call `cppcli::convert`; format-specific behavior belongs in the core implementation.

XML uses natural mapping: keys become elements, repeated elements become arrays, attributes use `@key`, and mixed text uses `#text`. TOML output requires a root object and cannot represent null.

## Key Directories

- `core/include/cppcli/`: stable public library headers.
- `core/src/`: format parsing and serialization implementation.
- `cli/src/`: CLI11 application only.
- `tests/`: core behavioral tests and format conversion matrix.
- `build/`: generated Premake files and binaries; never edit or commit it.

## Development Commands

```sh
nix develop
premake5 gmake
make -C build config=debug
./build/bin/Debug/cppcli-tests
printf '{"name":"Ada"}' | ./build/bin/Debug/cppcli convert -f json -t yaml
make -C build config=release
nix build
nix run -- convert --from json --to yaml input.json
```

## Code Conventions & Common Patterns

- Use C++23 and standard-library facilities where they improve clarity or safety.
- Keep the public API small and interface-neutral; do not expose third-party parser types.
- Prefer `std::string_view` for borrowed input and `[[nodiscard]]` for returned results.
- Use guard clauses and explicit failures rather than silent coercion.
- Use `std::print`/`std::println` for CLI output and CLI11 for argument parsing.
- Report successful conversion on stdout and diagnostics on stderr.
- Preserve scalar types where destination formats support them; reject unrepresentable values.
- Internal symbols remain in anonymous namespaces; namespace-closing comments follow `} // namespace`.

## Important Files

- `core/include/cppcli/converter.hpp`: public `Format`, `parse_format`, and `convert` API.
- `core/src/converter.cpp`: all parser/serializer adapters and cross-format model logic.
- `cli/src/main.cpp`: CLI11 command definition and stream/file handling.
- `tests/converter_test.cpp`: conversion matrix, XML mapping, and malformed-input tests.
- `premake5.lua`: separate core library, CLI, and test projects.
- `flake.nix`: toolchain, parser dependencies, package, checks, and development shell.

## Runtime/Tooling Preferences

Premake 5 is the only build generator. The Nix shell supplies GCC, Clang tooling, CLI11, nlohmann-json, pugixml, toml++, and yaml-cpp. Do not add CMake or vendor duplicate parser libraries.

Release builds optimize; debug builds include symbols. Unix builds enable `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`; Windows uses extra warnings.

## Testing & QA

Run `./build/bin/Debug/cppcli-tests` after rebuilding. Tests must cover every input/output format pair, malformed documents, destination limitations, XML repeated elements and attributes, and CLI file/stdin/error behavior when affected. There is no coverage or formatter command configured.
