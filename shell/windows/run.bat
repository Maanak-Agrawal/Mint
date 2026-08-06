@echo off

if exist build\debug\MintApp.exe (
    build\debug\MintApp.exe
) else if exist build\release\MintApp.exe (
    build\release\MintApp.exe
) else (
    echo No executable found.
)
