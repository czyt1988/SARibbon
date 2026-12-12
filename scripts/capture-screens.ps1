<#
.SYNOPSIS
    Capture the MainWindowExample UI in both light and dark mode for docs and review.

.DESCRIPTION
    Renders the demo window offscreen (no window is shown) for every ribbon tab in the light and
    the dark face of the Modern theme family, plus the start page and the contextual tabs, and
    writes one PNG per shot.

    The example itself does the rendering (`--capture-shot`): it lays the window out with
    WA_DontShowOnScreen and grabs it, so the shots are deterministic and do not depend on the
    desktop, the compositor or the mouse position.

.PARAMETER Output
    Destination directory. Defaults to docs/assets/screenshot.

.PARAMETER Size
    Client size of the captured window, WIDTHxHEIGHT. Defaults to 1720x940.

.PARAMETER Theme
    Base SARibbonTheme value for the light shots (the dark shots use Theme + 3 by default, which is
    Modern Light -> Modern Dark). Defaults to 100.

.PARAMETER Config
    Build configuration to run (Release by default).

.EXAMPLE
    .\scripts\capture-screens.ps1
    .\scripts\capture-screens.ps1 -Output C:\temp\shots -Size 1440x900
#>
[CmdletBinding()]
param(
    [string]$Output = "",
    [string]$Size = "1720x940",
    [int]$Theme = 100,
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $repoRoot "docs\assets\screenshot"
}
$Output = [System.IO.Path]::GetFullPath($Output)
New-Item -ItemType Directory -Force -Path $Output | Out-Null

# Locate the built example: prefer build/bin, then any build*/**/bin/<Config> that has it
# (the repository keeps several throw-away build trees, e.g. build/panel-compress).
$buildDirs = @(Join-Path $repoRoot "build") + (Get-ChildItem -Path $repoRoot -Directory -Filter "build*" -ErrorAction SilentlyContinue |
    ForEach-Object { $_.FullName })
$exe = $null
$buildDir = $null
foreach ($dir in $buildDirs) {
    if (-not (Test-Path $dir)) { continue }
    $direct = Join-Path $dir "bin\$Config\MainWindowExample.exe"
    if (Test-Path $direct) {
        $exe = $direct
        $buildDir = $dir
        break
    }
    $nested = Get-ChildItem -Path $dir -Recurse -Filter "MainWindowExample.exe" -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match "\\$Config\\" } |
        Sort-Object LastWriteTime -Descending |
        Select-Object -First 1
    if ($nested) {
        $exe = $nested.FullName
        $buildDir = $dir
        break
    }
}
if (-not $exe) {
    throw "MainWindowExample.exe not found. Build it first: .\scripts\build.ps1"
}
Write-Host "Using $exe" -ForegroundColor Cyan

# Put the matching Qt runtime on PATH so the example starts outside of Qt Creator.
$qtBin = $null
$cachePath = Join-Path $buildDir "CMakeCache.txt"
if (Test-Path $cachePath) {
    $prefix = (Select-String -Path $cachePath -Pattern "^CMAKE_PREFIX_PATH:PATH=(.+)$" | Select-Object -First 1).Matches.Groups[1].Value
    if ($prefix) {
        $bin = Join-Path $prefix "bin"
        if (Test-Path $bin) { $qtBin = $bin }
    }
}
if ($qtBin) { $env:PATH = "$qtBin;$env:PATH" }

$tabs = @(
    @{ Index = 0; Name = "home" },
    @{ Index = 1; Name = "design" },
    @{ Index = 2; Name = "insert" },
    @{ Index = 3; Name = "contextual" },
    @{ Index = 4; Name = "typography" },
    @{ Index = 5; Name = "mdi" },
    @{ Index = 6; Name = "compress" },
    @{ Index = 7; Name = "more" }
)
$themes = @(
    @{ Value = $Theme;     Suffix = "light" },
    @{ Value = $Theme + 3; Suffix = "dark" }
)

$count = 0
foreach ($themeEntry in $themes) {
    foreach ($tab in $tabs) {
        $target = Join-Path $Output ("mainwindow-{0}-{1}.png" -f $tab.Name, $themeEntry.Suffix)
        & $exe --capture-shot $target --capture-shot-theme $themeEntry.Value --capture-shot-tab $tab.Index --capture-shot-size $Size | Out-Null
        if (-not (Test-Path $target)) { throw "capture failed: $target" }
        $count++
        Write-Host ("  {0}" -f (Split-Path -Leaf $target))
    }
    # The contextual tabs only exist while a context category is shown.
    $contextTarget = Join-Path $Output ("mainwindow-context-{0}.png" -f $themeEntry.Suffix)
    & $exe --capture-shot $contextTarget --capture-shot-theme $themeEntry.Value --capture-shot-tab 3 --capture-shot-context --capture-shot-size $Size | Out-Null
    if (Test-Path $contextTarget) {
        $count++
        Write-Host ("  {0}" -f (Split-Path -Leaf $contextTarget))
    }
    # The application button backstage (the slide-in animation is awaited by the example).
    $backstageTarget = Join-Path $Output ("mainwindow-backstage-{0}.png" -f $themeEntry.Suffix)
    & $exe --capture-shot $backstageTarget --capture-shot-theme $themeEntry.Value --capture-shot-backstage --capture-shot-size $Size | Out-Null
    if (Test-Path $backstageTarget) {
        $count++
        Write-Host ("  {0}" -f (Split-Path -Leaf $backstageTarget))
    }
}

Write-Host ("captured {0} screenshots into {1}" -f $count, $Output) -ForegroundColor Green
