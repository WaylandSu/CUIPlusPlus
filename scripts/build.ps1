#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Configure, build and smoke-test CUI++ on Windows.

.DESCRIPTION
    Finds a CUI source tree (explicit path, CUI_SOURCE_DIR environment variable,
    or a sibling ../CUI / ../CUI-master checkout), configures CMake, builds the
    selected configuration, and runs the cuixx_smoke test.

.PARAMETER CuiSource
    Path to the CUI source tree (the directory containing CUI's CMakeLists.txt).

.PARAMETER BuildDir
    Build directory, relative to the repository root. Default: build.

.PARAMETER Configuration
    CMake configuration: Debug, Release, RelWithDebInfo or MinSizeRel.
    Default: Release.

.PARAMETER Clean
    Delete the build directory before configuring.

.PARAMETER NoExamples
    Do not build the example programs.

.PARAMETER NoTests
    Do not build or run the smoke test.

.EXAMPLE
    .\scripts\build.ps1

.EXAMPLE
    .\scripts\build.ps1 -CuiSource ..\CUI -Clean

.EXAMPLE
    .\scripts\build.ps1 -BuildDir build-debug -Configuration Debug
#>
[CmdletBinding()]
param(
    [string]$CuiSource = $env:CUI_SOURCE_DIR,
    [string]$BuildDir = "build",
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Configuration = "Release",
    [switch]$Clean,
    [switch]$NoExamples,
    [switch]$NoTests
)

$ErrorActionPreference = "Stop"

function Fail([string]$Message) {
    Write-Host "error: $Message" -ForegroundColor Red
    exit 1
}

$Root = Split-Path -Parent $PSScriptRoot

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Fail "CMake was not found. Install CMake 3.14 or newer and make sure 'cmake' is on PATH."
}

# Resolve the CUI checkout: explicit argument, environment variable, or sibling.
$CuiDir = $null
$candidates = @()
if ($CuiSource) { $candidates += $CuiSource }
$candidates += (Join-Path (Split-Path -Parent $Root) "CUI")
$candidates += (Join-Path (Split-Path -Parent $Root) "CUI-master")
foreach ($candidate in $candidates) {
    if ($candidate -and (Test-Path (Join-Path $candidate "CMakeLists.txt"))) {
        $CuiDir = (Resolve-Path $candidate).Path
        break
    }
}

if (-not $CuiDir) {
    Fail @"
CUI source tree not found.

Clone CUI next to this repository:
  git clone --branch v1.4.0 --depth 1 https://github.com/yappologistic/CUI.git ..\CUI

Or pass the path explicitly:
  .\scripts\build.ps1 -CuiSource C:\path\to\CUI
"@
}

$BuildPath = if ([IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $Root $BuildDir
}

if ($Clean -and (Test-Path $BuildPath)) {
    Remove-Item -Recurse -Force $BuildPath
}

$configureArgs = @(
    "-S", $Root,
    "-B", $BuildPath,
    "-DCMAKE_BUILD_TYPE=$Configuration",
    "-DCUI_SOURCE_DIR=$CuiDir"
)
if ($NoExamples) { $configureArgs += "-DCUIXX_BUILD_EXAMPLES=OFF" }
if ($NoTests)    { $configureArgs += "-DCUIXX_BUILD_TESTS=OFF" }

Write-Host "CUI source: $CuiDir"
Write-Host "Configuring CUI++ ($Configuration)..." -ForegroundColor Cyan
& cmake @configureArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Building..." -ForegroundColor Cyan
& cmake --build $BuildPath --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if (-not $NoTests) {
    $smokeCandidates = @(
        (Join-Path $BuildPath "cuixx_smoke.exe"),
        (Join-Path $BuildPath "cuixx_smoke"),
        (Join-Path (Join-Path $BuildPath $Configuration) "cuixx_smoke.exe"),
        (Join-Path (Join-Path $BuildPath $Configuration) "cuixx_smoke")
    )
    $smoke = $smokeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $smoke) {
        Fail "Build succeeded, but the cuixx_smoke executable was not found."
    }
    Write-Host "Running smoke test: $smoke" -ForegroundColor Cyan
    & $smoke
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host ""
Write-Host "Build complete: $BuildPath" -ForegroundColor Green
Write-Host "Executables are in that directory; Visual Studio adds a '$Configuration' subfolder."
