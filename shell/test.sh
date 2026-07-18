#!/bin/bash
# Build debug (if needed) and run CTest from repo root.
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p data/logs data/test

if [ ! -f build/debug/build.ninja ]; then
    cmake -B build/debug -G Ninja \
        -DCMAKE_C_COMPILER=gcc \
        -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
fi

ninja -C build/debug
ctest --test-dir build/debug --output-on-failure
