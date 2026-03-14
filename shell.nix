# shell.nix – Nix development environment for Lab10 All Labs
{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  name = "lab10-all-dev";

  buildInputs = with pkgs; [
    gcc
    gnumake
    gdb
    valgrind
  ];

  shellHook = ''
    echo "===================================================="
    echo "   Lab10 All-in-One Development Shell Ready         "
    echo "===================================================="
  '';
}
