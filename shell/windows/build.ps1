# PowerShell equivalent of build.sh (release build and prepare compile_commands.json)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

Push-Location (Join-Path $PSScriptRoot '..\\..')

Remove-Item -Path 'compile_commands.json' -Force -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force 'build\debug' -ErrorAction SilentlyContinue

& cmake -B build\release -G Ninja `
    -DCMAKE_C_COMPILER=gcc `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

& ninja -C build\release

if (Test-Path 'build\release\compile_commands.json') {
    Copy-Item -Path 'build\release\compile_commands.json' -Destination 'compile_commands.json' -Force
}

Pop-Location
