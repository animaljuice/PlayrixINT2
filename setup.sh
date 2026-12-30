#!/usr/bin/env bash
# Installs the toolchain for the match3 project on macOS / Linux and builds it once.
# Usage: ./setup.sh [--no-build]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
step() { printf '\033[36m==> %s\033[0m\n' "$*"; }
ok()   { printf '\033[32m    %s\033[0m\n' "$*"; }
die()  { printf '\033[31mERROR: %s\033[0m\n' "$*" >&2; exit 1; }
has()  { command -v "$1" >/dev/null 2>&1; }

SUDO=""
if [ "$(id -u)" -ne 0 ]; then SUDO="sudo"; fi

setup_macos() {
    step "Xcode Command Line Tools (clang, lldb)"
    if xcode-select -p >/dev/null 2>&1; then
        ok "found: $(xcode-select -p)"
    else
        xcode-select --install || true
        echo "    Finish the installer dialog, waiting..."
        until xcode-select -p >/dev/null 2>&1; do sleep 5; done
        ok "installed"
    fi

    step "Homebrew"
    if ! has brew; then
        for p in /opt/homebrew/bin/brew /usr/local/bin/brew; do
            [ -x "$p" ] && eval "$("$p" shellenv)" && break
        done
    fi
    if ! has brew; then
        /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
        for p in /opt/homebrew/bin/brew /usr/local/bin/brew; do
            [ -x "$p" ] && eval "$("$p" shellenv)" && break
        done
    fi
    has brew || die "brew not found after install"
    ok "found: $(command -v brew)"

    step "cmake, ninja, git"
    local pkgs=()
    for t in cmake ninja git; do has "$t" || pkgs+=("$t"); done
    if [ ${#pkgs[@]} -gt 0 ]; then brew install "${pkgs[@]}"; fi
    ok "ok"
}

setup_linux() {
    step "Compiler, cmake, ninja, X11/OpenGL dev packages"
    if has apt-get; then
        $SUDO apt-get update
        $SUDO apt-get install -y build-essential gdb cmake ninja-build git pkg-config \
            libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
    elif has dnf; then
        $SUDO dnf install -y gcc-c++ make gdb cmake ninja-build git pkgconf-pkg-config \
            libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel
    elif has pacman; then
        $SUDO pacman -Sy --needed --noconfirm base-devel gdb cmake ninja git pkgconf \
            libx11 libxrandr libxinerama libxcursor libxi mesa
    elif has zypper; then
        $SUDO zypper install -y gcc-c++ make gdb cmake ninja git pkg-config \
            libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel Mesa-libGL-devel
    else
        die "Unsupported package manager. Install manually: C++ compiler, cmake>=3.21, ninja, git, X11 (Xrandr, Xinerama, Xcursor, Xi) and OpenGL dev headers."
    fi
    ok "ok"
}

case "$(uname -s)" in
    Darwin) setup_macos ;;
    Linux)  setup_linux ;;
    *)      die "Unsupported OS: $(uname -s). On Windows run setup.bat" ;;
esac

step "CMake version"
ver="$(cmake --version | head -n1 | awk '{print $3}')"
if [ "$(printf '%s\n3.21\n' "$ver" | sort -V | head -n1)" != "3.21" ]; then
    die "CMake $ver is too old, need 3.21+. Try: pip3 install --user --upgrade cmake (or snap install cmake --classic)"
fi
ok "cmake $ver"

if [ "${1:-}" = "--no-build" ]; then exit 0; fi

step "Configure + build (debug)"
"$ROOT/build.sh" debug

echo
printf '\033[32mAll set. Run: ./build/debug/bin/match3\033[0m\n'
echo "Open the folder (CMakeLists.txt / CMakePresets.json) in any IDE, code goes to src/."
