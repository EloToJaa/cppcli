{
  description = "A small C++ command-line application";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in {
      packages = forAllSystems (system:
        let pkgs = import nixpkgs { inherit system; };
        in {
          default = pkgs.stdenv.mkDerivation {
            pname = "cppcli";
            version = "0.1.0";
            src = self;
            nativeBuildInputs = [ pkgs.premake5 ];
            buildPhase = ''
              premake5 gmake
              make -C build config=release
            '';
            installPhase = ''
              install -Dm755 build/bin/Release/cppcli $out/bin/cppcli
            '';
          };
        });

      apps = forAllSystems (system: {
        default = {
          type = "app";
          program = "${self.packages.${system}.default}/bin/cppcli";
        };
      });

      devShells = forAllSystems (system:
        let pkgs = import nixpkgs { inherit system; };
        in {
          default = pkgs.mkShell {
            packages = [ pkgs.premake5 pkgs.gcc pkgs.clang-tools ];
          };
        });
    };
}
