#!/bin/bash

cmake -B build/release -G Ninja \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_BUILD_TYPE=Release
ninja -C build/release
