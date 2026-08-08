# Repository Guidelines

## Project Overview

`cppcli` is a C++23 converter for JSON, XML, YAML, and TOML. It ships a reusable conversion library and a CLI11-based executable so other interfaces can use the core without depending on CLI concerns.

## Architecture & Data Flow

`cli/src/main.cpp` owns argument parsing, file/stdin I/O, diagnostics, and exit statuses. It resolves built-ins with `format_for()` and calls the public conversion API.

Each format is a final class derived from the abstract `Format` interface in `core/include/cppcli/format.hpp`. A format parses into the shared `Document` model and serializes from it. `convert()` only composes those two virtual operations, so new interfaces can instantiate custom format classes without changing conversion logic. Add a built-in instance to `core/src/format.cpp` only when name-based CLI lookup is required.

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
bear -- make -C build -B config=debug
./build/bin/Debug/cppcli-tests
printf '{"name":"Ada"}' | ./build/bin/Debug/cppcli convert -f json -t yaml
make -C build config=release
nix build
nix run -- convert --from json --to yaml input.json
```

## Code Conventions & Common Patterns

- Use C++23 and standard-library facilities where they improve clarity or safety.
- Keep the public API small and interface-neutral; only the shared `Document` model may expose nlohmann-json.
- Prefer `std::string_view` for borrowed input and `[[nodiscard]]` for returned results.
- Use guard clauses and explicit failures rather than silent coercion.
- Use `std::print`/`std::println` for CLI output and CLI11 for argument parsing.
- Report successful conversion on stdout and diagnostics on stderr.
- Preserve scalar types where destination formats support them; reject unrepresentable values.
- Internal symbols remain in anonymous namespaces; namespace-closing comments follow `} // namespace`.

## Important Files

- `core/include/cppcli/format.hpp`: public `Document`, base `Format`, and concrete format classes.
- `core/include/cppcli/converter.hpp`: interface-neutral conversion function.
- `core/src/*_format.cpp`: one parser/serializer implementation per format.
- `core/src/format.cpp`: built-in name lookup used by the CLI.
- `core/src/converter.cpp`: format-independent parse/serialize composition.
- `cli/src/main.cpp`: CLI11 command definition and stream/file handling.
- `tests/converter_test.cpp`: conversion matrix, XML mapping, and malformed-input tests.
- `premake5.lua`: separate core library, CLI, and test projects.
- `flake.nix`: toolchain, parser dependencies, package, checks, and development shell.

## Runtime/Tooling Preferences

Premake 5 is the only build generator. The Nix shell supplies GCC, Clang tooling, CLI11, nlohmann-json, pugixml, toml++, and yaml-cpp. Do not add CMake or vendor duplicate parser libraries.

Release builds optimize; debug builds include symbols. Unix builds enable `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`; Windows uses extra warnings.

## Testing & QA

Run `./build/bin/Debug/cppcli-tests` after rebuilding. Tests must cover every input/output format pair, malformed documents, destination limitations, XML repeated elements and attributes, and CLI file/stdin/error behavior when affected. There is no coverage or formatter command configured.
