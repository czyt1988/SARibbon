<#
.SYNOPSIS
    Render every SARibbon theme of MainWindowExample into one stacked PNG.

.DESCRIPTION
    One-command theme contact sheet:
      1. locates (or builds) build/bin/<Config>/MainWindowExample.exe
      2. puts the matching Qt runtime on PATH
      3. runs `MainWindowExample --capture-themes <Output> --capture-width <Width>`

    The example itself creates one window, switches through every built-in theme and
    stacks the captured ribbon headers, so every row shares identical geometry.

.PARAMETER Output
    Destination PNG. Defaults to docs/assets/screenshot/theme-gallery.png.

.PARAMETER Width
    Row width in logical pixels (default 1600).

.PARAMETER Config
    Build configuration to run (Release by default).

.PARAMETER NoBuild
    Fail instead of building when the example executable is missing.

.PARAMETER Offscreen
    Run with the Qt offscreen platform plugin (useful for headless CI).

.EXAMPLE
    .\scripts\capture-theme-gallery.ps1
    .\scripts\capture-theme-gallery.ps1 -Width 1920 -Output C:\temp\themes.png
#>
[CmdletBinding()]
param(
    [string]$Output = "",
    [int]$Width = 1600,
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Release",
    [switch]$NoBuild,
    [switch]$Offscreen
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $repoRoot "docs\assets\screenshot\theme-gallery.png"
}
$Output = [System.IO.Path]::GetFullPath($Output)

$buildDir = Join-Path $repoRoot "build"
$exe = Join-Path $buildDir "bin\$Config\MainWindowExample.exe"

function Invoke-Build {
    param([string]$Target)
    if (Test-Path (Join-Path $buildDir "CMakeCache.txt")) {
        Write-Host "Building $Target ($Config)..." -ForegroundColor Cyan
        & cmake --build $buildDir --config $Config --target $Target --parallel
        if ($LASTEXITCODE -ne 0) { throw "cmake build failed ($LASTEXITCODE)" }
    } else {
        Write-Host "Configuring and building the project (first run)..." -ForegroundColor Cyan
        & (Join-Path $PSScriptRoot "build.ps1")
        if ($LASTEXITCODE -ne 0) { throw "build.ps1 failed ($LASTEXITCODE)" }
    }
}

if (-not (Test-Path $exe)) {
    if ($NoBuild) { throw "MainWindowExample.exe not found: $exe" }
    Invoke-Build -Target "MainWindowExample"
}
if (-not (Test-Path $exe)) { throw "MainWindowExample.exe not found after build: $exe" }

# Put the Qt runtime on PATH: a plain build tree has no deployed Qt DLLs.
$qtBin = $null
$cache = Join-Path $buildDir "CMakeCache.txt"
if (Test-Path $cache) {
    $qtLine = (Select-String -Path $cache -Pattern '^Qt[56]_DIR:PATH=' | Select-Object -First 1).Line
    if ($qtLine) {
        $qtPrefix = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent ($qtLine -replace '^Qt[56]_DIR:PATH=', '')))
        $candidate = Join-Path $qtPrefix "bin"
        if (Test-Path $candidate) { $qtBin = $candidate }
    }
}
$env:PATH = "$(Join-Path $buildDir "bin\$Config");$env:PATH"
if ($qtBin) { $env:PATH = "$qtBin;$env:PATH" }

New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Output) | Out-Null

$arguments = @("--capture-themes", $Output, "--capture-width", "$Width")
if ($Offscreen) { $arguments += @("-platform", "offscreen") }

Write-Host "Rendering theme gallery -> $Output" -ForegroundColor Cyan
$proc = Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory (Split-Path -Parent $exe) -PassThru -Wait
if ($proc.ExitCode -ne 0) { throw "MainWindowExample --capture-themes failed (exit $($proc.ExitCode))" }
if (-not (Test-Path $Output)) { throw "Capture finished but the output file is missing: $Output" }

$info = Get-Item $Output
Write-Host ("Saved {0} ({1:N1} KB)" -f $info.FullName, ($info.Length / 1KB)) -ForegroundColor Green
