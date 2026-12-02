{
  self,
  nixpkgs,
  lawnch,
  ...
}:

let
  systems = [
    "x86_64-linux"
    "aarch64-linux"
  ];

  forAllSystems = nixpkgs.lib.genAttrs systems;

  moduleNames = [
    "app"
    "bin"
    "calculator"
    "clipboard"
    "command"
    "emoji"
    "files"
    "files-nav"
    "google"
    "powermenu"
    "wallpapers"
    "youtube"
  ];

  mkPackages =
    system:
    let
      pkgs = nixpkgs.legacyPackages.${system};
      lawnch-module-api = lawnch.packages.${system}.lawnch-module-api;
      mkModule = import ./mk-module.nix {
        inherit pkgs lawnch-module-api;
        root = ./..;
      };
      modulePkgs = pkgs.lib.genAttrs moduleNames mkModule;
    in
    modulePkgs
    // {
      default = pkgs.symlinkJoin {
        name = "lawnch-modules";
        paths = builtins.attrValues modulePkgs;
      };
    };
in
{
  packages = forAllSystems mkPackages;

  checks = forAllSystems (system: {
    default = self.packages.${system}.default;
  });

  devShells = forAllSystems (
    system:
    let
      pkgs = nixpkgs.legacyPackages.${system};
      perModulePkgs = builtins.removeAttrs self.packages.${system} [ "default" ];
    in
    {
      default = import ./devshell.nix {
        inherit pkgs;
        inputsFrom = builtins.attrValues perModulePkgs;
        extraPackages = with pkgs; [
          cmake
          gcc
          gdb
          python3
        ];
      };
    }
    // builtins.mapAttrs (
      _: pkg:
      import ./devshell.nix {
        inherit pkgs;
        inputsFrom = [ pkg ];
        extraPackages = with pkgs; [
          cmake
          gcc
          gdb
        ];
      }
    ) perModulePkgs
  );
}
