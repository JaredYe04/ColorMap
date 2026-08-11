<#
.SYNOPSIS
    Run ColorMap CTest suite for the active build tree.
#>
[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo")]
    [string]$Config = "Release",

    [ValidateSet("vs2026", "vs2022", "vs2019")]
    [string]$Preset = "vs2026"
)

$ErrorActionPreference = "Stop"
$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
$binaryDir = Join-Path $Root "build\$Preset"

if (-not (Test-Path $binaryDir)) {
    throw "Build directory not found: $binaryDir — run Scripts/build.ps1 first."
}

& ctest --test-dir $binaryDir -C $Config --output-on-failure
exit $LASTEXITCODE
