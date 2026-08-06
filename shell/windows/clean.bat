@echo off

if exist build\debug\MintApp.exe (
    rmdir /s /q build\debug
) else if exist build\release\MintApp.exe (
    rmdir /s /q build\release
) else (
    echo No executable found.
)
