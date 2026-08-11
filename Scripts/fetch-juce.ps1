<#
.SYNOPSIS
    Download JUCE 8.0.6 into third_party/JUCE (uses codeload.github.com).
#>
[CmdletBinding()]
param(
    [string]$Version = "8.0.6"
)

$ErrorActionPreference = "Stop"
$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
$tp = Join-Path $Root "third_party"
$dest = Join-Path $tp "JUCE"
$zip = Join-Path $tp "JUCE-$Version.zip"
$url = "https://codeload.github.com/juce-framework/JUCE/zip/refs/tags/$Version"

New-Item -ItemType Directory -Force -Path $tp | Out-Null

if (Test-Path (Join-Path $dest "CMakeLists.txt")) {
    Write-Host "JUCE already present at $dest"
    exit 0
}

Write-Host "Downloading $url ..."
& curl.exe -L --connect-timeout 30 --max-time 600 -o $zip $url
if ($LASTEXITCODE -ne 0) { throw "Download failed" }

if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
Expand-Archive -Path $zip -DestinationPath $tp -Force
$extracted = Join-Path $tp "JUCE-$Version"
if (-not (Test-Path $extracted)) { throw "Extracted folder not found: $extracted" }
Rename-Item $extracted $dest
Write-Host "JUCE ready at $dest"
