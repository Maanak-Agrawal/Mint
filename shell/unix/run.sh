#!/bin/bash

if [ -f build/debug/MintApp ]; then
    ./build/debug/MintApp
elif [ -f build/release/MintApp ]; then
    ./build/release/MintApp
else
    echo "No executable found."
fi
