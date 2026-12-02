{
  description = "Official modules for Lawnch";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";

    lawnch = {
      url = "github:hoppxi/lawnch";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = inputs: import ./nix inputs;
}
