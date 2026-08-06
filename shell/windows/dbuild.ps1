# PowerShell equivalent of dbuild.sh (debug build and prepare compile_commands.json)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

Push-Location (Join-Path $PSScriptRoot '..\\..')

# Remove existing compile_commands.json if present
Remove-Item -Path 'compile_commands.json' -Force -ErrorAction SilentlyContinue

# Remove any previous release build directory (intent mirrors original dbuild)
Remove-Item -Recurse -Force 'build\release' -ErrorAction SilentlyContinue

# Configure debug build
& cmake -B build\debug -G Ninja `
    -DCMAKE_C_COMPILER=gcc `
    -DCMAKE_BUILD_TYPE=Debug `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# Build
& ninja -C build\debug

# Copy compile_commands.json into repo root (symlink on Windows requires admin; copy is safer)
if (Test-Path 'build\debug\compile_commands.json') {
    Copy-Item -Path 'build\debug\compile_commands.json' -Destination 'compile_commands.json' -Force
}

Pop-Location
