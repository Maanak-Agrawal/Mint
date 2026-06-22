#!/bin/bash
rm compile_commands.json
cmake -B build/release -G Ninja \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
ninja -C build/release
ln -s build/release/compile_commands.json compile_commands.json
