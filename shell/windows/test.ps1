# PowerShell equivalent of test.sh
# Build debug (if needed) and run ctest from repo root.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Change to repository root (script folder's parent)
Push-Location (Join-Path $PSScriptRoot '..\\..')

# Ensure directories exist
New-Item -ItemType Directory -Path 'data\logs','data\test' -Force | Out-Null

# Configure build if needed
if (-not (Test-Path 'build\debug\build.ninja')) {
    & cmake -B build\debug -G Ninja `
        -DCMAKE_C_COMPILER=gcc `
        -DCMAKE_BUILD_TYPE=Debug `
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
}

# Build and run tests
& ninja -C build\debug
& ctest --test-dir build\debug --output-on-failure

Pop-Location
