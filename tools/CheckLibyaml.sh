#!/bin/sh

if pkg-config --exists yaml-0.1 2>/dev/null; then
  exit 0
fi

if command -v pacman >/dev/null 2>&1; then
  install="sudo pacman -S --needed libyaml pkgconf"
elif command -v apt-get >/dev/null 2>&1; then
  install="sudo apt-get install libyaml-dev pkg-config"
elif command -v dnf >/dev/null 2>&1; then
  install="sudo dnf install libyaml-devel pkgconf"
elif command -v brew >/dev/null 2>&1; then
  install="brew install libyaml pkg-config"
else
  install=""
fi

echo "libyaml: library not found (pkg-config yaml-0.1)" >&2
if [ -z "$install" ]; then
  echo "libyaml: install libyaml and pkg-config with your package manager" >&2
  exit 1
fi
echo "libyaml: install it with: $install" >&2

if [ ! -t 0 ]; then
  exit 1
fi
printf "libyaml: run this command now? [y/N] " >&2
read -r answer
case "$answer" in
  y | Y | yes) ;;
  *) exit 1 ;;
esac

$install || exit 1
if ! pkg-config --exists yaml-0.1; then
  echo "libyaml: still not found after installation" >&2
  exit 1
fi
