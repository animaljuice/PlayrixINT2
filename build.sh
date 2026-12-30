#!/usr/bin/env bash
# Configure + build. Usage: ./build.sh [debug|release]   (default: debug)
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
PRESET="${1:-debug}"
cmake --preset "$PRESET"
cmake --build --preset "$PRESET"
echo "Built: build/$PRESET/bin/match3"
