@echo off
setlocal

rem Move to repo root (one directory above this script)
cd /d "%~dp0.."

if not exist data\logs mkdir data\logs
if not exist data\test mkdir data\test

if not exist build\debug\build.ninja (
    cmake -B build\debug -G Ninja ^
        -DCMAKE_C_COMPILER=gcc ^
        -DCMAKE_BUILD_TYPE=Debug ^
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
)

ninja -C build\debug

ctest --test-dir build\debug --output-on-failure
