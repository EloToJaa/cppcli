# cppcli

An example C++23 command-line application with a dependency-free command parser.

## Build

```sh
premake5 gmake
make -C build config=release
```

Run `./build/bin/Release/cppcli --help` for available commands.

## Nix

```sh
nix run
nix develop
```
