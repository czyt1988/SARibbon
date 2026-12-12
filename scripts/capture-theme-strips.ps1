<#
.SYNOPSIS
    Capture one ribbon strip per documented SARibbon theme for the README and the theme guide.

.DESCRIPTION
    Renders MainWindowExample offscreen (WA_DontShowOnScreen, no window is shown) once per theme,
    grabs only the ribbon bar with --capture-shot --capture-shot-ribbon and writes
    SARibbon-theme-<name>.png into docs/assets/screenshot.

    The file names are the documentation contract: readme.md, readme-cn.md and both theme guides
    link these six PNGs, so this script keeps their names and only refreshes their content. Each
    strip deliberately comes from the same example as the other documentation screenshots
    (scripts/capture-screens.ps1), so the old standalone "ribbon mainwindow test" render can no
    longer go stale unnoticed.

    Every capture is verified: the previous PNG is removed, the example's exit code is checked and
    the script fails when nothing was written. It also refuses to run when the located
    MainWindowExample.exe predates the example/icon sources, because the strips would silently
    show the previous icon set.

.PARAMETER Output
    Destination directory. Defaults to docs/assets/screenshot.

.PARAMETER Size
    Client size of the rendered window, WIDTHxHEIGHT. Only the width reaches the strip (the ribbon
    height defines the strip height); the default matches capture-screens.ps1 and capture-theme-gallery.ps1.

.PARAMETER Config
    Build configuration to run (Release by default).

.PARAMETER SkipStaleCheck
    Allow a MainWindowExample.exe that is older than its sources (only useful to reproduce an old
    strip on purpose).

.EXAMPLE
    .\scripts\capture-theme-strips.ps1
    .\scripts\capture-theme-strips.ps1 -Output C:\temp\strips -Size 1400x900
#>
[CmdletBinding()]
param(
    [string]$Output = "",
    [string]$Size = "1720x940",
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Release",
    [switch]$SkipStaleCheck
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "capture-common.ps1")

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $repoRoot "docs\assets\screenshot"
}
$Output = [System.IO.Path]::GetFullPath($Output)
New-Item -ItemType Directory -Force -Path $Output | Out-Null

$found = Find-MainWindowExample -RepoRoot $repoRoot -Config $Config
if (-not $found) {
    throw "MainWindowExample.exe not found. Build it first: .\scripts\build.ps1"
}
$exe = $found.Exe.FullName
$buildDir = $found.BuildDir
Write-Host ("Using {0} ({1:yyyy-MM-dd HH:mm:ss})" -f $exe, $found.Exe.LastWriteTime) -ForegroundColor Cyan

if (-not $SkipStaleCheck) {
    Assert-CaptureExeFresh -Exe $exe -SourceRoots (Get-CaptureSourceRoots -RepoRoot $repoRoot) `
        -RebuildHint ("cmake --build `"{0}`" --config {1} --target MainWindowExample" -f $buildDir, $Config)
}

$qtBin = Set-QtRuntimePath -BuildDir $buildDir
if (-not $qtBin) {
    Write-Warning "No Qt runtime found next to the build tree; relying on the current PATH."
}

# The six strips named by the docs. Values are the historical 2.x SARibbonTheme values (0-9),
# which SARibbonGlobal.h declares part of the API contract, so they stay put while the enum grows.
# Enum names are recorded so the table can be checked against the header below.
$themes = @(
    @{ Name = "win7";       Enum = "RibbonThemeWindows7";       Value = 0 },
    @{ Name = "office2013"; Enum = "RibbonThemeOffice2013";     Value = 1 },
    @{ Name = "office2016"; Enum = "RibbonThemeOffice2016Blue"; Value = 2 },
    @{ Name = "office2021"; Enum = "RibbonThemeOffice2021Blue"; Value = 5 },
    @{ Name = "dark";       Enum = "RibbonThemeDark";           Value = 8 },
    @{ Name = "dark2";      Enum = "RibbonThemeDark2";          Value = 9 }
)

# A renamed or dropped enum would otherwise make the script render whatever the leftover number
# means today under a name the docs no longer describe.
$themeHeader = Join-Path $repoRoot "src\SARibbonBar\SARibbonGlobal.h"
if (Test-Path $themeHeader) {
    $headerText = Get-Content -Path $themeHeader -Raw
    foreach ($theme in $themes) {
        if ($headerText -notmatch ("\b" + [regex]::Escape($theme.Enum) + "\b")) {
            throw ("SARibbonTheme::{0} is gone from {1}; update the theme table in this script " +
                "and the documentation links together.") -f $theme.Enum, $themeHeader
        }
    }
}

# A build tree carrying a Windows low-integrity label yields a low-integrity process that can
# only write inside that tree, so QPixmap::save() fails with "access denied". Stage a copy in
# %TEMP% and capture from there instead of failing (or, worse, keeping the old PNGs).
$runExe = $exe
$runOutput = $Output
$staging = $null
if (-not (Test-CaptureWritable -Exe $exe -ProbeDir $Output)) {
    $staging = New-CaptureStaging -Exe $exe
    $runExe = Join-Path $staging (Split-Path -Leaf $exe)
    $runOutput = Join-Path $staging "strips"
    New-Item -ItemType Directory -Force -Path $runOutput | Out-Null
    Write-Warning (("The example could not write {0}; capturing from a staged copy in {1}. " +
        "Clear the low-integrity label on the build tree to capture in place.") -f $Output, $staging)
}

function Capture-Strip
{
    param([hashtable] $Theme)

    $name = "SARibbon-theme-" + $Theme.Name
    $target = Join-Path $runOutput ($name + ".png")
    Invoke-CaptureCommand -Exe $runExe -ExpectedPath $target -Arguments @(
        "--capture-shot", $target,
        "--capture-shot-theme", "$($Theme.Value)",
        "--capture-shot-tab", "0",
        "--capture-shot-ribbon",
        "--capture-shot-size", $Size
    ) | Out-Null
    if ($staging) {
        Copy-Item -Path $target -Destination (Join-Path $Output ($name + ".png")) -Force
    }
    Write-Host ("  {0}.png  ({1})" -f $name, $Theme.Enum)
}

try {
    foreach ($theme in $themes) {
        Capture-Strip -Theme $theme
    }
} finally {
    if ($staging) {
        Remove-Item $staging -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ("captured {0} theme strips into {1}" -f $themes.Count, $Output) -ForegroundColor Green
