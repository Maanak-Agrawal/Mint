#!/bin/bash

cmake -B build/debug -G Ninja \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_BUILD_TYPE=Debug
ninja -C build/Debug
