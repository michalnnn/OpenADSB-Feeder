param([string]$BuildDirectory = 'build/windows-core', [string]$Configuration = 'Release')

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
if (-not (Test-Path -LiteralPath (Join-Path $buildPath 'CTestTestfile.cmake'))) {
    throw 'CTest configuration is missing. Run scripts/windows/configure-core.ps1 first.'
}
$ctest = Get-Command ctest -ErrorAction SilentlyContinue
if (-not $ctest) { throw 'CTest is missing. Install CMake and run scripts/windows/check-toolchain.ps1.' }

$registeredTestsOutput = & $ctest.Source --test-dir $buildPath --show-only=json-v1 2>&1
$registeredTestsExitCode = $LASTEXITCODE
if ($registeredTestsExitCode -ne 0) {
    throw "CTest could not enumerate registered tests (exit code $registeredTestsExitCode): $registeredTestsOutput"
}
try {
    $registeredTests = ($registeredTestsOutput | Out-String) | ConvertFrom-Json -ErrorAction Stop
} catch {
    throw "CTest returned invalid JSON while enumerating registered tests: $($_.Exception.Message)"
}
if (-not $registeredTests.tests -or $registeredTests.tests.Count -eq 0) {
    throw 'No tests are registered in this CTest build directory. Refusing to report an empty test run as successful.'
}

& $ctest.Source --test-dir $buildPath --build-config $Configuration --output-on-failure --verbose
if ($LASTEXITCODE -ne 0) { throw "CTest failed with exit code $LASTEXITCODE" }
