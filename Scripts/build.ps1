<#
.SYNOPSIS
    Configure and build ColorMap (VST3 + Standalone) on Windows.

.DESCRIPTION
    Prefers Visual Studio 2022, then falls back to VS 2026 / 2019 generators.
    Downloads JUCE via CMake FetchContent on first configure.

.EXAMPLE
    .\Scripts\build.ps1
    .\Scripts\build.ps1 -Config Debug
    .\Scripts\build.ps1 -Clean
#>
[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo")]
    [string]$Config = "Release",

    [ValidateSet("Auto", "vs2026", "vs2022", "vs2019")]
    [string]$Preset = "Auto",

    [switch]$Clean,
    [switch]$ConfigureOnly,
    [switch]$NoTests
)

$ErrorActionPreference = "Stop"
$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
Set-Location $Root

# Ensure JUCE is available locally (codeload) before CMake configure.
$juceCmake = Join-Path $Root "third_party\JUCE\CMakeLists.txt"
if (-not (Test-Path $juceCmake)) {
    Write-Host "==> Fetching JUCE..."
    & (Join-Path $PSScriptRoot "fetch-juce.ps1")
}

function Test-CMakeGenerator([string]$GeneratorName) {
    $help = & cmake --help 2>&1 | Out-String
    return $help -match [regex]::Escape($GeneratorName)
}

function Resolve-Preset {
    param([string]$Requested)

    if ($Requested -ne "Auto") {
        return $Requested
    }

    # Prefer VS2022 per project target, then newer Insiders, then 2019 Build Tools.
    if (Test-CMakeGenerator "Visual Studio 17 2022") {
        $vs2022Paths = @(
            "${env:ProgramFiles}\Microsoft Visual Studio\2022",
            "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022"
        )
        foreach ($p in $vs2022Paths) {
            if (Test-Path $p) { return "vs2022" }
        }
    }

    if (Test-CMakeGenerator "Visual Studio 18 2026") {
        if (Test-Path "${env:ProgramFiles}\Microsoft Visual Studio\18") {
            return "vs2026"
        }
    }

    if (Test-CMakeGenerator "Visual Studio 16 2019") {
        return "vs2019"
    }

    throw "No supported Visual Studio CMake generator found (need VS2022, VS2026, or VS2019)."
}

$resolved = Resolve-Preset -Requested $Preset
Write-Host "==> Using CMake preset: $resolved ($Config)"

$binaryDir = Join-Path $Root "build\$resolved"

if ($Clean -and (Test-Path $binaryDir)) {
    Write-Host "==> Cleaning $binaryDir"
    Remove-Item -Recurse -Force $binaryDir
}

$cacheArgs = @()
if ($NoTests) {
    $cacheArgs += "-DCOLORMAP_BUILD_TESTS=OFF"
}

Write-Host "==> Configuring..."
& cmake --preset $resolved @cacheArgs
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }

if ($ConfigureOnly) {
    Write-Host "==> Configure-only complete."
    exit 0
}

Write-Host "==> Building ($Config)..."
& cmake --build --preset "$resolved-release" --config $Config
if ($LASTEXITCODE -ne 0) {
    # Fallback if preset build name mismatches config
    & cmake --build $binaryDir --config $Config
    if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)" }
}

Write-Host "==> Build finished."
Write-Host "    Binary dir: $binaryDir"

if (-not $NoTests) {
    Write-Host "==> Running tests..."
    & ctest --test-dir $binaryDir -C $Config --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "Tests failed ($LASTEXITCODE)" }
}

Write-Host "==> Done."
