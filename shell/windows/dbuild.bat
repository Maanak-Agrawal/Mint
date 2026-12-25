@echo off

del compile_commands.json 2>nul
rmdir /s /q build\release 2>nul

cmake -B build\debug -G Ninja ^
    -DCMAKE_C_COMPILER=gcc ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ^
    -DMINT_ENABLE_HOT_RELOAD=ON ^
    -DMINT_ENABLE_LOG_ALWAYS_FLUSH=ON

ninja -C build\debug

copy build\debug\compile_commands.json compile_commands.json
