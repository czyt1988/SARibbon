#Requires -Version 5.1
<#
.SYNOPSIS
    Regenerate the SARibbon 3.0 amalgamated products in src/.

.DESCRIPTION
    Produces four git-ignored files:
      src/SARibbonCore.h / .cpp      core module only
      src/SARibbonWidgets.h / .cpp   core + widgets (the pair most apps use)

    Amalgamate.exe merges the sources according to tools/amalgamate/. The same
    pipeline is available as tools/Amalgamate.sh for Git Bash / MSYS2 / WSL.

.PARAMETER Pause
    Wait for Enter before exiting (useful when started by double-click).

.EXAMPLE
    pwsh -File tools/Amalgamate.ps1

.EXAMPLE
    pwsh -File tools/Amalgamate.ps1 -Pause
#>
[CmdletBinding()]
param(
    [switch]$Pause
)

$ErrorActionPreference = 'Stop'

$RepoRoot = Split-Path -Parent $PSScriptRoot
$SrcDir = Join-Path $RepoRoot 'src'
$AmalgamateExe = Join-Path $PSScriptRoot 'Amalgamate.exe'
$MirrorDir = Join-Path $PSScriptRoot '_amalg_include'
$TempDir = Join-Path $SrcDir ('.amalgamate-' + [guid]::NewGuid().ToString('N'))

function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host "==> $Text" -ForegroundColor Cyan
}

function Invoke-Amalgamate([string]$Template, [string]$Output, [string[]]$IncludeDirs) {
    Write-Step ('amalgamate ' + (Split-Path -Leaf $Output))

    # A fresh temp output makes every non-zero exit code a real failure:
    # Amalgamate returns 1 when the output is byte-identical to an existing file.
    # All products are staged under $TempDir and only moved into src/ after every
    # one of them passed the sanity checks.
    $tmpOut = Join-Path $TempDir (Split-Path -Leaf $Output)
    $amalgArgs = @()
    foreach ($dir in $IncludeDirs) {
        $amalgArgs += @('-i', $dir)
    }
    $amalgArgs += @('-w', '*.cpp;*.h;*.hpp', '-s', $Template, $tmpOut)

    Push-Location $PSScriptRoot
    try {
        & $AmalgamateExe @amalgArgs
        if ($LASTEXITCODE -ne 0) {
            throw "Amalgamate failed (exit code $LASTEXITCODE): $(Split-Path -Leaf $Template)"
        }
    }
    finally {
        Pop-Location
    }
    if (-not (Test-Path $tmpOut) -or (Get-Item $tmpOut).Length -eq 0) {
        throw "Amalgamate produced an empty file: $(Split-Path -Leaf $Output)"
    }
}

# Normalize a generated file: drop absolute repo paths that may leak into
# comments, rewrite the raw <SARibbonCore/...> includes left by the cpp pass,
# force CRLF (the repository convention for .h/.cpp) and UTF-8 without BOM.
function Finalize-AmalgamFile([string]$Path) {
    $text = [System.IO.File]::ReadAllText($Path, [System.Text.Encoding]::UTF8)
    $repoPosix = ($RepoRoot -replace '\\', '/') + '/'
    $text = $text.Replace($repoPosix, '').Replace($RepoRoot + '\', '')
    $text = ($text -replace "`r`n", "`n") -replace "`r", "`n"
    $text = [regex]::Replace($text, '(?m)^#include "\.\./SARibbonWidgetsGlobal\.h".*\n', '')

    $name = Split-Path -Leaf $Path
    if ($name -eq 'SARibbonCore.cpp') {
        $text = [regex]::Replace($text, 'include <SARibbonCore/[A-Za-z0-9_]+\.(h|hpp)>', 'include "SARibbonCore.h"')
    }
    elseif ($name -eq 'SARibbonWidgets.cpp') {
        $text = [regex]::Replace($text, 'include <SARibbonCore/[A-Za-z0-9_]+\.(h|hpp)>', 'include "SARibbonWidgets.h"')
    }

    $text = $text -replace "`n", "`r`n"
    $utf8 = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $text, $utf8)
}

function Assert-Product([string]$Path, [string]$Guard) {
    if (-not (Test-Path $Path) -or (Get-Item $Path).Length -eq 0) {
        throw "Missing or empty product: $Path"
    }
    if (-not (Select-String -Path $Path -Pattern $Guard -Quiet)) {
        throw "Product $Path does not carry the expected guard $Guard"
    }
    $bad = Select-String -Path $Path -Pattern '#include "\.\./'
    if ($bad) {
        throw "Unresolved relative include left in $Path"
    }
    if ((Split-Path -Leaf $Path) -like '*.cpp' -and (Select-String -Path $Path -Pattern '<SARibbonCore/' -Quiet)) {
        throw "Unresolved <SARibbonCore/...> include left in $Path"
    }
}

if (-not (Test-Path $AmalgamateExe)) {
    throw "Missing $AmalgamateExe"
}

try {
    New-Item -ItemType Directory -Force -Path $TempDir | Out-Null

    # --- namespaced-include mirror (plan-01 S8, extended plan-03 S1) ---
    # Forwarding headers in src/widgets and cross-includes inside src/core use
    # <SARibbonCore/xxx.h>; that layout only exists in the build-tree sync dir /
    # install tree, so mirror it here.
    if (Test-Path $MirrorDir) {
        Remove-Item -Recurse -Force $MirrorDir
    }
    $mirrorCore = Join-Path $MirrorDir 'SARibbonCore'
    New-Item -ItemType Directory -Force -Path $mirrorCore | Out-Null
    Get-ChildItem -Path (Join-Path $SrcDir 'core') -Recurse -File |
        Where-Object { $_.Extension -in '.h', '.hpp' } |
        Copy-Item -Destination $mirrorCore -Force
    # SARibbonCoreConfig.h is generated into the build tree (plan-01 S4/S6.2).
    # Pick it up if a configured build tree is present.
    foreach ($buildDir in (Get-ChildItem -Path $RepoRoot -Directory -Filter 'build*' -ErrorAction SilentlyContinue)) {
        $cfg = Join-Path $buildDir.FullName 'include/SARibbonCore/SARibbonCoreConfig.h'
        if (Test-Path $cfg) {
            Copy-Item $cfg $mirrorCore -Force
            break
        }
    }

    $coreInclude = @(
        (Join-Path $SrcDir 'core'),
        $MirrorDir,
        $mirrorCore
    )
    $widgetsInclude = @(
        (Join-Path $SrcDir 'widgets'),
        (Join-Path $SrcDir 'widgets/colorWidgets'),
        (Join-Path $SrcDir 'core'),
        $MirrorDir
    )

    # --- SARibbonCore single file (core only) ---
    Invoke-Amalgamate (Join-Path $PSScriptRoot 'amalgamate/SARibbonCoreAmalgamTemplate.h') `
        (Join-Path $SrcDir 'SARibbonCore.h') $coreInclude
    Invoke-Amalgamate (Join-Path $PSScriptRoot 'amalgamate/SARibbonCoreAmalgamTemplate.cpp') `
        (Join-Path $SrcDir 'SARibbonCore.cpp') $coreInclude

    # --- SARibbonWidgets single file (core + widgets) ---
    # The .h pass needs the mirror; the .cpp pass deliberately omits it so the
    # angle includes stay raw and are rewritten to "SARibbonWidgets.h" below
    # (inlining through the mirror would duplicate Q_OBJECT headers into the
    # .cpp product and break AUTOMOC; NOTES B23).
    $widgetsCppInclude = @(
        (Join-Path $SrcDir 'widgets'),
        (Join-Path $SrcDir 'widgets/colorWidgets'),
        (Join-Path $SrcDir 'core')
    )
    Invoke-Amalgamate (Join-Path $PSScriptRoot 'amalgamate/SARibbonWidgetsAmalgamTemplate.h') `
        (Join-Path $SrcDir 'SARibbonWidgets.h') $widgetsInclude
    Invoke-Amalgamate (Join-Path $PSScriptRoot 'amalgamate/SARibbonWidgetsAmalgamTemplate.cpp') `
        (Join-Path $SrcDir 'SARibbonWidgets.cpp') $widgetsCppInclude

    foreach ($name in @('SARibbonCore.h', 'SARibbonCore.cpp', 'SARibbonWidgets.h', 'SARibbonWidgets.cpp')) {
        Finalize-AmalgamFile (Join-Path $TempDir $name)
    }

    Assert-Product (Join-Path $TempDir 'SARibbonCore.h') 'SA_RIBBON_CORE_H'
    Assert-Product (Join-Path $TempDir 'SARibbonCore.cpp') 'SA_RIBBON_CORE_STATIC'
    Assert-Product (Join-Path $TempDir 'SARibbonWidgets.h') 'SA_RIBBON_WIDGETS_H'
    Assert-Product (Join-Path $TempDir 'SARibbonWidgets.cpp') 'SA_RIBBON_CORE_STATIC'

    # Replace the old products only after every check passed.
    foreach ($name in @('SARibbonCore.h', 'SARibbonCore.cpp', 'SARibbonWidgets.h', 'SARibbonWidgets.cpp')) {
        Move-Item -Force (Join-Path $TempDir $name) (Join-Path $SrcDir $name)
    }

    Write-Step 'result'
    foreach ($name in @('SARibbonCore.h', 'SARibbonCore.cpp', 'SARibbonWidgets.h', 'SARibbonWidgets.cpp')) {
        $path = Join-Path $SrcDir $name
        Write-Host ("    src/{0,-20} {1} bytes" -f $name, (Get-Item $path).Length)
    }
    Write-Host ''
    Write-Host 'Done. The products in src/ are generated - do not edit them by hand.' -ForegroundColor Green
}
finally {
    if (Test-Path $TempDir) {
        Remove-Item -Recurse -Force $TempDir
    }
    if (Test-Path $MirrorDir) {
        Remove-Item -Recurse -Force $MirrorDir
    }
}

if ($Pause) {
    Read-Host 'Press Enter to exit' | Out-Null
}
