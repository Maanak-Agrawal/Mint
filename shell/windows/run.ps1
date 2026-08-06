# PowerShell equivalent of run.sh
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

Push-Location (Join-Path $PSScriptRoot '..\\..')

$debugExe = 'build\debug\MintApp.exe'
$debugBin = 'build\debug\MintApp'
$releaseExe = 'build\release\MintApp.exe'
$releaseBin = 'build\release\MintApp'

if (Test-Path $debugExe) {
    & $debugExe
} elseif (Test-Path $debugBin) {
    & $debugBin
} elseif (Test-Path $releaseExe) {
    & $releaseExe
} elseif (Test-Path $releaseBin) {
    & $releaseBin
} else {
    Write-Host 'No executable found.'
}

Pop-Location
