@echo off

del compile_commands.json 2>nul
rmdir /s /q build\debug 2>nul

cmake -B build\release -G Ninja ^
    -DCMAKE_C_COMPILER=gcc ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    -DMINT_ENABLE_HOT_RELOAD=OFF ^
    -DMINT_ENABLE_LOG_ALWAYS_FLUSH=OFF

ninja -C build\release

copy build\release\compile_commands.json compile_commands.json
