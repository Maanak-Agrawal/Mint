@echo off
setlocal

:: Allegedly, this is the drive + directory containing this batch file. I need to test this on windows at some point and remove the comment!
set "ROOT=%~dp0"
set "PYTHONPATH=%ROOT%;%PYTHONPATH%""

if not exist "%ROOT%.venv\Scripts\python.exe" (
    echo Mint CLI environment not found.
    echo See "docs/BUILDING.md" for help.
    exit /b 1
)

cd /d "%ROOT%" || exit /b 1

"%ROOT%.venv\Scripts\python.exe" -m tooling %*

exit /b %ERRORLEVEL%
