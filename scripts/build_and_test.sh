#!/usr/bin/env bash
# One-shot local build + test using the CMake presets.  Usage: scripts/build_and_test.sh [debug|release|asan|ci]
set -euo pipefail
cd "$(dirname "$0")/.."
PRESET="${1:-debug}"
cmake --preset "${PRESET}"
cmake --build --preset "${PRESET}" --parallel
ctest --preset "${PRESET}"
