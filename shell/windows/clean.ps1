# PowerShell equivalent of clean.sh
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

Push-Location (Join-Path $PSScriptRoot '..\\..')

if (Test-Path 'build\debug\MintApp.exe' -or Test-Path 'build\debug\MintApp') {
    Remove-Item -Recurse -Force 'build\debug'
} elseif (Test-Path 'build\release\MintApp.exe' -or Test-Path 'build\release\MintApp') {
    Remove-Item -Recurse -Force 'build\release'
} else {
    Write-Host 'No executable found.'
}

Pop-Location
