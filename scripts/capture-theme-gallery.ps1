<#
.SYNOPSIS
    Render every SARibbon theme of MainWindowExample into one stacked PNG.

.DESCRIPTION
    One-command theme contact sheet:
      1. locates (or builds) the newest MainWindowExample.exe build
      2. puts the matching Qt runtime on PATH
      3. runs `MainWindowExample --capture-themes <Output> --capture-width <Width>`

    The example itself creates one window, switches through every built-in theme and
    stacks the captured ribbon headers, so every row shares identical geometry.

    The capture is verified: the previous PNG is removed first, the example's exit code is
    checked and the script fails when nothing was written, so a broken capture cannot leave
    last run's sheet in place. It also refuses to run when the executable predates the
    example/icon sources.

.PARAMETER Output
    Destination PNG. Defaults to docs/assets/screenshot/theme-gallery.png.

.PARAMETER Width
    Row width in logical pixels (default 1720, matching capture-screens.ps1).

.PARAMETER Config
    Build configuration to run (Release by default).

.PARAMETER NoBuild
    Fail instead of building when the example executable is missing.

.PARAMETER Offscreen
    Run with the Qt offscreen platform plugin (useful for headless CI).

.PARAMETER SkipStaleCheck
    Allow an executable that is older than its sources (only useful to reproduce an old sheet).

.EXAMPLE
    .\scripts\capture-theme-gallery.ps1
    .\scripts\capture-theme-gallery.ps1 -Width 1920 -Output C:\temp\themes.png
#>
[CmdletBinding()]
param(
    [string]$Output = "",
    [int]$Width = 1720,
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Release",
    [switch]$NoBuild,
    [switch]$Offscreen,
    [switch]$SkipStaleCheck
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "capture-common.ps1")

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $repoRoot "docs\assets\screenshot\theme-gallery.png"
}
$Output = [System.IO.Path]::GetFullPath($Output)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Output) | Out-Null

$found = Find-MainWindowExample -RepoRoot $repoRoot -Config $Config
if (-not $found) {
    if ($NoBuild) { throw "MainWindowExample.exe not found. Build it first: .\scripts\build.ps1" }
    Write-Host "Configuring and building the project (first run)..." -ForegroundColor Cyan
    & (Join-Path $PSScriptRoot "build.ps1")
    if ($LASTEXITCODE -ne 0) { throw "build.ps1 failed ($LASTEXITCODE)" }
    $found = Find-MainWindowExample -RepoRoot $repoRoot -Config $Config
    if (-not $found) { throw "MainWindowExample.exe not found after build." }
}
$exe = $found.Exe.FullName
$buildDir = $found.BuildDir

if (-not $SkipStaleCheck) {
    Assert-CaptureExeFresh -Exe $exe -SourceRoots (Get-CaptureSourceRoots -RepoRoot $repoRoot) `
        -RebuildHint ("cmake --build `"{0}`" --config {1} --target MainWindowExample" -f $buildDir, $Config)
}

if (Set-QtRuntimePath -BuildDir $buildDir) {
    # Qt runtime found next to the build tree.
} else {
    Write-Warning "No Qt runtime found next to the build tree; relying on the current PATH."
}

$runExe = $exe
$target = $Output
$staging = $null
if (-not (Test-CaptureWritable -Exe $exe -ProbeDir (Split-Path -Parent $Output))) {
    $staging = New-CaptureStaging -Exe $exe
    $runExe = Join-Path $staging (Split-Path -Leaf $exe)
    $target = Join-Path $staging "theme-gallery.png"
    Write-Warning (("The example could not write {0}; capturing from a staged copy in {1}. " +
        "Clear the low-integrity label on the build tree to capture in place.") -f `
        (Split-Path -Parent $Output), $staging)
}

$arguments = @("--capture-themes", $target, "--capture-width", "$Width")
if ($Offscreen) { $arguments += @("-platform", "offscreen") }

Write-Host "Rendering theme gallery -> $Output" -ForegroundColor Cyan
try {
    Invoke-CaptureCommand -Exe $runExe -Arguments $arguments -ExpectedPath $target | Out-Null
    if ($staging) {
        Copy-Item -Path $target -Destination $Output -Force
    }
} finally {
    if ($staging) {
        Remove-Item $staging -Recurse -Force -ErrorAction SilentlyContinue
    }
}

$info = Get-Item $Output
Write-Host ("Saved {0} ({1:N1} KB)" -f $info.FullName, ($info.Length / 1KB)) -ForegroundColor Green
