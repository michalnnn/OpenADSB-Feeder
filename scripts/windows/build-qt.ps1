param([string]$BuildDirectory = 'build/windows-qt', [string]$Configuration = 'Release')

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$buildPath = if ([System.IO.Path]::IsPathRooted($BuildDirectory)) {
    [System.IO.Path]::GetFullPath($BuildDirectory)
} else {
    [System.IO.Path]::GetFullPath((Join-Path $repoRoot $BuildDirectory))
}
$rootPrefix = $repoRoot.TrimEnd([System.IO.Path]::DirectorySeparatorChar) + [System.IO.Path]::DirectorySeparatorChar
if (-not $buildPath.StartsWith($rootPrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Build directory must remain inside the repository: $buildPath"
}
if (-not $env:Qt6_DIR -and -not $env:CMAKE_PREFIX_PATH) {
    throw 'Qt6_DIR or CMAKE_PREFIX_PATH must point to an existing Qt 6 development installation. This script does not install Qt or accept licenses.'
}
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) { throw 'CMake is missing. Install the C++ CMake tools first.' }

& $cmake.Source -S $repoRoot -B $buildPath -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON
if ($LASTEXITCODE -ne 0) { throw "Qt CMake configure failed with exit code $LASTEXITCODE" }
& $cmake.Source --build $buildPath --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { throw "Qt desktop build failed with exit code $LASTEXITCODE" }
