#Requires -Version 5.1
<#
.SYNOPSIS
    Regenerate the SARibbon amalgamated distribution (src/SARibbon.h + src/SARibbon.cpp).

.DESCRIPTION
    Same pipeline as tools/Amalgamate.sh, for Windows PowerShell:

      1. tools/gen_qrc.py runs Qt's rcc on src/SARibbonBar/SARibbonResource.qrc and
         refreshes tools/qrc_SARibbonResource_Datas.cpp and ..._version3.cpp.
         The resource snapshot no longer has to be copied by hand.
      2. Amalgamate.exe merges all headers/sources according to tools/amalgamate/.

    Qt is located automatically (build*/CMakeCache.txt, PATH, common Qt install
    roots); use -QtBin to point at a specific Qt bin directory.

.PARAMETER QtBin
    Qt bin directory or Qt installation prefix passed to gen_qrc.py, e.g.
    "D:\Qt\6.7.3\msvc2019_64".

.PARAMETER SkipResources
    Reuse the committed resource snapshot and only run Amalgamate.exe.

.PARAMETER Pause
    Wait for Enter before exiting (useful when started by double-click).

.EXAMPLE
    pwsh -File tools/Amalgamate.ps1

.EXAMPLE
    pwsh -File tools/Amalgamate.ps1 -QtBin "D:\Qt\6.7.3\msvc2019_64"
#>
[CmdletBinding()]
param(
    [string]$QtBin = '',
    [switch]$SkipResources,
    [switch]$Pause
)

$ErrorActionPreference = 'Stop'

$RepoRoot = Split-Path -Parent $PSScriptRoot
$AmalgamateExe = Join-Path $PSScriptRoot 'Amalgamate.exe'
$TemplateDir = Join-Path $PSScriptRoot 'amalgamate'
$SrcDir = Join-Path $RepoRoot 'src'

function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host "==> $Text" -ForegroundColor Cyan
}

# Normalize generated output: drop absolute repo paths that may leak into comments,
# then force CRLF (the repo checks out .cpp/.h with eol=crlf) and UTF-8 without BOM.
function Finalize-AmalgamFile([string]$Path) {
    $text = [System.IO.File]::ReadAllText($Path, [System.Text.Encoding]::UTF8)
    $repoPosix = ($RepoRoot -replace '\\', '/') + '/'
    $text = $text.Replace($repoPosix, '').Replace($RepoRoot + '\', '')
    $text = ($text -replace "`r`n", "`n") -replace "`r", "`n"
    $text = $text -replace "`n", "`r`n"
    $utf8 = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $text, $utf8)
}

function Resolve-Python {
    $python = $null
    $extra = @()
    foreach ($name in @('python', 'python3')) {
        $command = Get-Command $name -ErrorAction SilentlyContinue
        if ($command) {
            $python = $command.Source
            break
        }
    }
    if (-not $python) {
        $launcher = Get-Command 'py' -ErrorAction SilentlyContinue
        if ($launcher) {
            $python = $launcher.Source
            $extra = @('-3')
        }
    }
    if (-not $python) {
        throw 'Python 3 not found. Install Python or use -SkipResources.'
    }
    return @{ Exe = $python; Extra = $extra }
}

function Invoke-Amalgamate([string]$Template, [string]$Output) {
    Write-Step ('amalgamate ' + (Split-Path -Leaf $Output))

    # Write to a fresh temp file first: Amalgamate returns 1 when the output is
    # byte-identical to the existing file, so a new path guarantees that a
    # non-zero exit code means a real failure. Replace the artifact only on success.
    $tmpOut = [System.IO.Path]::GetTempFileName()
    Remove-Item -Force $tmpOut -ErrorAction SilentlyContinue

    $arguments = @(
        '-i', (Join-Path $SrcDir 'SARibbonBar'),
        '-i', (Join-Path $SrcDir 'SARibbonBar/colorWidgets'),
        '-w', '*.cpp;*.h;*.hpp',
        '-s',
        $Template,
        $tmpOut
    )
    & $AmalgamateExe @arguments
    if ($LASTEXITCODE -ne 0) {
        Remove-Item -Force $tmpOut -ErrorAction SilentlyContinue
        throw "Amalgamate failed: $(Split-Path -Leaf $Template)"
    }
    if (-not (Test-Path $tmpOut) -or (Get-Item $tmpOut).Length -eq 0) {
        throw 'Amalgamate produced an empty file.'
    }

    Move-Item -Force $tmpOut $Output
    Finalize-AmalgamFile $Output
}

if (-not (Test-Path $AmalgamateExe)) {
    throw "Missing $AmalgamateExe"
}

if (-not $SkipResources) {
    Write-Step 'regenerate embedded resource snapshot (rcc)'
    $python = Resolve-Python
    $genArgs = @((Join-Path $PSScriptRoot 'gen_qrc.py'))
    if ($QtBin) {
        $genArgs += @('--qt-bin', $QtBin)
    }
    $pythonExtra = $python.Extra
    & $python.Exe @pythonExtra @genArgs
    if ($LASTEXITCODE -ne 0) {
        throw 'Failed to regenerate the embedded resource snapshot.'
    }
}
else {
    Write-Step 'skip embedded resource snapshot (-SkipResources)'
}

Invoke-Amalgamate (Join-Path $TemplateDir 'SARibbonAmalgamTemplate.h') (Join-Path $SrcDir 'SARibbon.h')
Invoke-Amalgamate (Join-Path $TemplateDir 'SARibbonAmalgamTemplate.cpp') (Join-Path $SrcDir 'SARibbon.cpp')

Write-Step 'result'
foreach ($file in @('SARibbon.h', 'SARibbon.cpp')) {
    $path = Join-Path $SrcDir $file
    if (-not (Test-Path $path)) {
        throw "Missing output file: $path"
    }
    $size = [math]::Round((Get-Item $path).Length / 1KB)
    Write-Host ("    src/{0}  ({1} KB)" -f $file, $size)
}
Write-Host ''
Write-Host 'Done. src/SARibbon.h and src/SARibbon.cpp are generated - do not edit them by hand.' -ForegroundColor Green

if ($Pause) {
    Read-Host 'Press Enter to exit' | Out-Null
}
