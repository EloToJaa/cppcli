# cppcli

A C++23 command-line application and reusable library for converting JSON, XML, YAML, and TOML.

## Usage

Convert a file:

```sh
cppcli convert --from json --to yaml input.json
```

Read from standard input:

```sh
printf '{"name":"Ada"}' | cppcli convert --from json --to toml
```

XML uses a natural mapping: object keys become element names, repeated elements become arrays, attributes use `@`-prefixed keys, and mixed text uses `#text`. When an object cannot provide one document element, XML output uses `<root>`.

TOML output requires an object at the document root and rejects null values because TOML cannot represent them.

## Build

Enter the Nix development shell to obtain Premake, the compiler, and libraries:

```sh
nix develop
premake5 gmake
make -C build config=release
./build/bin/Release/cppcli --help
```

Run the package directly with `nix run -- convert ...`, or build it with `nix build`.

## Tests

```sh
make -C build config=debug
./build/bin/Debug/cppcli-tests
```
