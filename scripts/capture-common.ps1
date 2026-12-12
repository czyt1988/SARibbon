<#
.SYNOPSIS
    Shared helpers for the screenshot capture scripts.

.DESCRIPTION
    The capture scripts (capture-screens.ps1, capture-theme-gallery.ps1 and
    capture-theme-strips.ps1) locate a built MainWindowExample, put the matching Qt runtime on
    PATH and then trust the PNG it writes. These helpers keep that trust honest:

      * Find-MainWindowExample      - the newest built example across the throw-away build trees
      * Set-QtRuntimePath           - Qt bin/ from the build tree's CMake cache
      * Assert-CaptureExeFresh      - refuse to shoot a binary that predates its sources
      * Invoke-CaptureCommand       - run the example and fail when it did not write the PNG
      * New-CaptureStaging          - run a copy from %TEMP% when the build tree cannot write
                                      outside of itself (Windows low-integrity label)

    A capture that fails used to be invisible: the scripts only checked that the target file
    existed, so a stale PNG from an earlier run made a failed capture look successful.
#>

# Newest MainWindowExample.exe under build* trees, plus the build tree it came from.
function Find-MainWindowExample
{
    param(
        [Parameter(Mandatory)] [string] $RepoRoot,
        [Parameter(Mandatory)] [string] $Config
    )

    $buildRoots = @(Join-Path $RepoRoot "build") +
        @(Get-ChildItem -Path $RepoRoot -Directory -Filter "build*" -ErrorAction SilentlyContinue |
            ForEach-Object { $_.FullName })
    $configLeaf = "\\$([regex]::Escape($Config))\\"
    $best = $null
    foreach ($root in $buildRoots) {
        if (-not (Test-Path $root)) { continue }
        $direct = Join-Path $root "bin\$Config\MainWindowExample.exe"
        $candidates = @()
        if (Test-Path $direct) { $candidates += $direct }
        $candidates += @(Get-ChildItem -Path $root -Recurse -Depth 4 -Filter "MainWindowExample.exe" `
                -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match $configLeaf } |
            ForEach-Object { $_.FullName })
        foreach ($candidate in $candidates) {
            $item = Get-Item $candidate -ErrorAction SilentlyContinue
            if ($null -eq $item) { continue }
            # -ge so the most specific build root wins for the same binary (build vs build/<tree>).
            if (($null -eq $best) -or ($item.LastWriteTime -ge $best.Exe.LastWriteTime)) {
                $best = @{
                    Exe      = $item
                    BuildDir = (Resolve-BuildRoot -Path $item.FullName -RepoRoot $RepoRoot)
                }
            }
        }
    }
    return $best
}

# The build tree is the closest ancestor of the executable that owns a CMakeCache.txt.
function Resolve-BuildRoot
{
    param([string] $Path, [string] $RepoRoot)

    $repoFull = (Get-Item $RepoRoot).FullName
    $dir = Split-Path -Parent $Path
    while ($dir -and ($dir.Length -ge $repoFull.Length)) {
        if (Test-Path (Join-Path $dir "CMakeCache.txt")) { return $dir }
        $parent = Split-Path -Parent $dir
        if (-not $parent -or ($parent -eq $dir)) { break }
        $dir = $parent
    }
    return (Split-Path -Parent $Path)
}

# Put the Qt runtime that built the example on PATH; a plain build tree has no deployed Qt DLLs.
function Set-QtRuntimePath
{
    param([string] $BuildDir)

    $qtBin = $null
    $cachePath = Join-Path $BuildDir "CMakeCache.txt"
    if (Test-Path $cachePath) {
        $prefixLine = (Select-String -Path $cachePath -Pattern "^CMAKE_PREFIX_PATH[^=]*=(.+)$" |
            Select-Object -First 1)
        if ($prefixLine) {
            $prefix = ($prefixLine.Matches[0].Groups[1].Value -split ";")[0]
            if ($prefix) { $qtBin = Join-Path $prefix "bin" }
        }
        if (-not $qtBin) {
            $moduleLine = (Select-String -Path $cachePath -Pattern "^Qt[56](Core|Gui)_DIR[^=]*=(.+)$" |
                Select-Object -First 1)
            if ($moduleLine) {
                # .../lib/cmake/Qt6Core -> prefix of the Qt installation
                $qtBin = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $moduleLine.Matches[0].Groups[2].Value))
                $qtBin = Join-Path $qtBin "bin"
            }
        }
    }
    if ($qtBin -and (Test-Path $qtBin)) {
        $env:PATH = "$qtBin;$env:PATH"
        return $qtBin
    }
    return $null
}

# Source trees that end up inside the captured binary: the example compiles its own sources and
# icon resources, the ribbon library is linked from src/SARibbonBar.
function Get-CaptureSourceRoots
{
    param([string] $RepoRoot)
    return @{
        Example = @(Join-Path $RepoRoot "example\MainWindowExample")
        Library = @(Join-Path $RepoRoot "src\SARibbonBar")
    }
}

function Get-NewestSource
{
    param([string[]] $Roots)

    $extensions = @(".cpp", ".h", ".qrc", ".qss", ".svg", ".png", ".ico", ".ts", ".qm")
    $newest = $null
    foreach ($root in $Roots) {
        if (-not (Test-Path $root)) { continue }
        Get-ChildItem -Path $root -Recurse -File -ErrorAction SilentlyContinue |
            Where-Object {
                ($extensions -contains $_.Extension.ToLowerInvariant()) -and
                ($_.FullName -notmatch "\\3rdparty\\")
            } |
            ForEach-Object {
                if (($null -eq $newest) -or ($_.LastWriteTime -gt $newest.LastWriteTime)) { $newest = $_ }
            }
    }
    return $newest
}

function Assert-CaptureExeFresh
{
    param(
        [Parameter(Mandatory)] [string] $Exe,
        [Parameter(Mandatory)] [hashtable] $SourceRoots,
        [Parameter(Mandatory)] [string] $RebuildHint
    )

    $binaries = @(@{ Item = (Get-Item $Exe); Roots = $SourceRoots.Example; What = "example" })
    $siblingDll = Join-Path (Split-Path -Parent $Exe) "SARibbonBar.dll"
    if (Test-Path $siblingDll) {
        $binaries += @{ Item = (Get-Item $siblingDll); Roots = $SourceRoots.Library; What = "library" }
    }
    foreach ($binary in $binaries) {
        $newest = Get-NewestSource -Roots $binary.Roots
        if (($null -eq $newest) -or ($newest.LastWriteTime -le $binary.Item.LastWriteTime)) { continue }
        throw ("{0} ({1:yyyy-MM-dd HH:mm:ss}) is older than {2} ({3:yyyy-MM-dd HH:mm:ss}); " +
            "the capture would show stale {4} content.`nRebuild first: {5}`n" +
            "Pass -SkipStaleCheck only when the old binary is intentional.") -f
            $binary.Item.Name, $binary.Item.LastWriteTime, $newest.FullName, $newest.LastWriteTime,
            $binary.What, $RebuildHint
    }
}

# Run the example and turn "it did not write the file it was asked to" into a hard error.
function Invoke-CaptureCommand
{
    param(
        [Parameter(Mandatory)] [string] $Exe,
        [string[]] $Arguments = @(),
        [Parameter(Mandatory)] [string] $ExpectedPath
    )

    if (Test-Path $ExpectedPath) { Remove-Item $ExpectedPath -Force }
    # Native stderr with $ErrorActionPreference = 'Stop' aborts inside the pipeline; collect the
    # tool output instead so the failure can be reported together with the exit code.
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $toolOutput = (& $Exe @Arguments 2>&1 | Out-String).Trim()
    $exitCode = $LASTEXITCODE
    $ErrorActionPreference = $previous

    $written = (Test-Path $ExpectedPath) -and ((Get-Item $ExpectedPath).Length -gt 0)
    if (($exitCode -ne 0) -or (-not $written)) {
        $hint = ""
        if ($toolOutput -match "Cannot open device for writing|Access is denied|拒绝访问") {
            $hint = "`nThe process could not write the destination. On Windows this happens when the " +
                "build tree carries a low-integrity label (its executables then run at low integrity " +
                "and may only write inside that tree)."
        }
        throw ("capture failed (exit {0}): {1}`n{2}{3}" -f $exitCode, $ExpectedPath, $toolOutput, $hint)
    }
    return $toolOutput
}

# A build tree whose files carry a Windows low-integrity label produces low-integrity processes:
# they can only write inside that tree. Copy the example (and its deployed DLLs/translations) to
# %TEMP% so the capture runs from a normal directory again.
function New-CaptureStaging
{
    param([Parameter(Mandatory)] [string] $Exe)

    $staging = Join-Path ([System.IO.Path]::GetTempPath()) ("saribbon-capture-" + [guid]::NewGuid().ToString("N"))
    New-Item -ItemType Directory -Force -Path $staging | Out-Null
    Copy-Item -Path $Exe -Destination $staging -Force
    Get-ChildItem -Path (Split-Path -Parent $Exe) -File -ErrorAction SilentlyContinue |
        Where-Object { @(".dll", ".qm", ".conf") -contains $_.Extension.ToLowerInvariant() } |
        Copy-Item -Destination $staging -Force
    return $staging
}

# Can the example write a PNG into $ProbeDir? Cheap 800x600 shot, removed again.
function Test-CaptureWritable
{
    param([Parameter(Mandatory)] [string] $Exe, [Parameter(Mandatory)] [string] $ProbeDir)

    $probe = Join-Path $ProbeDir ("write-probe-{0}.png" -f [guid]::NewGuid().ToString("N"))
    try {
        Invoke-CaptureCommand -Exe $Exe -ExpectedPath $probe -Arguments @(
            "--capture-shot", $probe,
            "--capture-shot-tab", "0",
            "--capture-shot-size", "800x600"
        ) | Out-Null
        return $true
    } catch {
        return $false
    } finally {
        Remove-Item $probe -Force -ErrorAction SilentlyContinue
    }
}
