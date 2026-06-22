#!/bin/bash
rm compile_commands.json
cmake -B build/debug -G Ninja \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
ninja -C build/Debug
ln -s build/debug/compile_commands.json compile_commands.json
