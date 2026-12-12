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

    Every shot is verified: the script removes the previous PNG, checks the example's exit code
    and refuses to continue when nothing was written. A capture that fails therefore fails the
    script instead of leaving the previous screenshots in place. The script also refuses to run
    when the located MainWindowExample.exe predates the example/icon sources, because the shots
    would silently show the previous icon set.

.PARAMETER Output
    Destination directory. Defaults to docs/assets/screenshot.

.PARAMETER Size
    Client size of the captured window, WIDTHxHEIGHT. Defaults to 1720x940.

.PARAMETER Theme
    Base SARibbonTheme value for the light shots (the dark shots use Theme + 3 by default, which is
    Modern Light -> Modern Dark). Defaults to 100.

.PARAMETER Config
    Build configuration to run (Release by default).

.PARAMETER SkipStaleCheck
    Allow a MainWindowExample.exe that is older than its sources (only useful to reproduce an old
    screenshot on purpose).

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

# A build tree carrying a Windows low-integrity label yields a low-integrity process that can
# only write inside that tree, so QPixmap::save() fails with "access denied". Stage a copy in
# %TEMP% and capture from there instead of failing (or, worse, keeping the old PNGs).
$runExe = $exe
$runOutput = $Output
$staging = $null
if (-not (Test-CaptureWritable -Exe $exe -ProbeDir $Output)) {
    $staging = New-CaptureStaging -Exe $exe
    $runExe = Join-Path $staging (Split-Path -Leaf $exe)
    $runOutput = Join-Path $staging "shots"
    New-Item -ItemType Directory -Force -Path $runOutput | Out-Null
    Write-Warning (("The example could not write {0}; capturing from a staged copy in {1}. " +
        "Clear the low-integrity label on the build tree to capture in place.") -f $Output, $staging)
}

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

function Capture-Shot
{
    param([string] $Name, [string[]] $ExtraArguments)

    $target = Join-Path $runOutput ($Name + ".png")
    $arguments = @("--capture-shot", $target) + $ExtraArguments
    Invoke-CaptureCommand -Exe $runExe -Arguments $arguments -ExpectedPath $target | Out-Null
    if ($staging) {
        Copy-Item -Path $target -Destination (Join-Path $Output ($Name + ".png")) -Force
    }
    Write-Host ("  {0}.png" -f $Name)
}

$count = 0
try {
    foreach ($themeEntry in $themes) {
        foreach ($tab in $tabs) {
            Capture-Shot -Name ("mainwindow-{0}-{1}" -f $tab.Name, $themeEntry.Suffix) -ExtraArguments @(
                "--capture-shot-theme", "$($themeEntry.Value)",
                "--capture-shot-tab", "$($tab.Index)",
                "--capture-shot-size", $Size
            )
            $count++
        }
        # The contextual tabs only exist while a context category is shown.
        Capture-Shot -Name ("mainwindow-context-{0}" -f $themeEntry.Suffix) -ExtraArguments @(
            "--capture-shot-theme", "$($themeEntry.Value)",
            "--capture-shot-tab", "3",
            "--capture-shot-context",
            "--capture-shot-size", $Size
        )
        $count++
        # The application button backstage (the slide-in animation is awaited by the example).
        Capture-Shot -Name ("mainwindow-backstage-{0}" -f $themeEntry.Suffix) -ExtraArguments @(
            "--capture-shot-theme", "$($themeEntry.Value)",
            "--capture-shot-backstage",
            "--capture-shot-size", $Size
        )
        $count++
    }
} finally {
    if ($staging) {
        Remove-Item $staging -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ("captured {0} screenshots into {1}" -f $count, $Output) -ForegroundColor Green
