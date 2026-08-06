#!/bin/bash

if [ -f build/debug/MintApp ]; then
    rm -rf ./build/debug/
elif [ -f build/release/MintApp ]; then
    rm -rf ./build/release/
else
    echo "No executable found."
fi

