$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path

$checks = [System.Collections.Generic.List[object]]::new()
function Add-Check {
    param([string]$Name, [bool]$Available, [string]$Detail, [bool]$Required = $false)
    $script:checks.Add([pscustomobject]@{
        Name = $Name
        Status = if ($Available) { 'AVAILABLE' } else { if ($Required) { 'BLOCKED' } else { 'OPTIONAL' } }
        Detail = $Detail
    })
}

foreach ($toolName in @('cl', 'cmake', 'ctest', 'ninja', 'qmake', 'qtpaths6', 'java', 'javac', 'gradle', 'adb', 'git')) {
    $tool = Get-Command $toolName -ErrorAction SilentlyContinue
    $required = $toolName -in @('cl', 'cmake', 'ctest')
    Add-Check -Name $toolName -Available ($null -ne $tool) `
        -Detail $(if ($tool) { $tool.Source } else { 'Not found on PATH in this shell' }) `
        -Required $required
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsInstance = $null
if (Test-Path -LiteralPath $vswhere) {
    $instancePath = & $vswhere -latest -products '*' -property installationPath
    if ($LASTEXITCODE -eq 0 -and $instancePath) { $vsInstance = $instancePath.Trim() }
}
Add-Check -Name 'Visual Studio instance' -Available ($null -ne $vsInstance) `
    -Detail $(if ($vsInstance) { $vsInstance } else { 'vswhere found no complete installation' })

$vcComponent = $false
$cmakeComponent = $false
if (Test-Path -LiteralPath $vswhere) {
    $vcResult = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $vcComponent = ($LASTEXITCODE -eq 0 -and $vcResult)
    $cmakeResult = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
    $cmakeComponent = ($LASTEXITCODE -eq 0 -and $cmakeResult)
}
Add-Check -Name 'Visual Studio MSVC x64/x86 component' -Available $vcComponent `
    -Detail $(if ($vcComponent) { $vcResult.Trim() } else { 'Missing; add Desktop development with C++ / MSVC tools' }) -Required $true
Add-Check -Name 'Visual Studio CMake component' -Available $cmakeComponent `
    -Detail $(if ($cmakeComponent) { $cmakeResult.Trim() } else { 'Missing; add C++ CMake tools for Windows' })

$sdkRoot = $null
foreach ($registryPath in @(
        'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots',
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots')) {
    $sdk = Get-ItemProperty -LiteralPath $registryPath -ErrorAction SilentlyContinue
    if ($sdk -and $sdk.PSObject.Properties['KitsRoot10'] -and $sdk.KitsRoot10 -and
        (Test-Path -LiteralPath $sdk.KitsRoot10)) {
        $sdkRoot = $sdk.KitsRoot10
        break
    }
}
Add-Check -Name 'Windows 10/11 SDK' -Available ($null -ne $sdkRoot) `
    -Detail $(if ($sdkRoot) { $sdkRoot } else { 'No KitsRoot10 registry entry or SDK directory found' }) -Required $true

if (Get-Command cmake -ErrorAction SilentlyContinue) {
    $cmakeVersionText = (& cmake --version 2>&1 | Select-Object -First 1)
    if ($LASTEXITCODE -ne 0) { throw "cmake --version failed: $cmakeVersionText" }
    $cmakeMatch = [regex]::Match($cmakeVersionText, '(\d+\.\d+\.\d+)')
    $cmakeVersion = if ($cmakeMatch.Success) { [version]$cmakeMatch.Groups[1].Value } else { [version]'0.0.0' }
    Add-Check -Name 'CMake >= 3.22.1' -Available ($cmakeVersion -ge [version]'3.22.1') `
        -Detail $cmakeVersionText -Required $true
}

$java = Get-Command java -ErrorAction SilentlyContinue
if ($java) {
    $javaVersionText = (& $java.Source -version 2>&1 | Out-String).Trim()
    if ($LASTEXITCODE -ne 0) { throw "java -version failed: $javaVersionText" }
    $javaMatch = [regex]::Match($javaVersionText, 'version\s+"(?<version>[^\"]+)"')
    $javaMajor = if ($javaMatch.Success) { ($javaMatch.Groups['version'].Value -split '\.')[0] } else { '' }
    Add-Check -Name 'JDK 17' -Available ($javaMajor -eq '17' -and (Get-Command javac -ErrorAction SilentlyContinue)) `
        -Detail $(if ($javaVersionText) { $javaVersionText -replace '[\r\n]+', ' ' } else { 'java/javac version unavailable' })
} else {
    Add-Check -Name 'JDK 17' -Available $false -Detail 'Java/JDK not found on PATH'
}

$androidSdkRoot = if ($env:ANDROID_HOME) { $env:ANDROID_HOME } elseif ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$androidSdkExists = Test-Path -LiteralPath $androidSdkRoot
Add-Check -Name 'Android SDK root' -Available $androidSdkExists `
    -Detail $(if ($androidSdkExists) { $androidSdkRoot } else { 'ANDROID_HOME/ANDROID_SDK_ROOT and default SDK directory are missing' })
if ($androidSdkExists) {
    Add-Check -Name 'Android SDK Platform 35' -Available (Test-Path -LiteralPath (Join-Path $androidSdkRoot 'platforms\android-35\android.jar')) `
        -Detail (Join-Path $androidSdkRoot 'platforms\android-35')
    $buildToolsPath = Join-Path $androidSdkRoot 'build-tools\34.0.0'
    Add-Check -Name 'Android Build Tools 34.0.0' `
        -Available (Test-Path -LiteralPath (Join-Path $buildToolsPath 'aapt.exe')) `
        -Detail $buildToolsPath
    $ndkPath = Join-Path $androidSdkRoot 'ndk\27.0.12077973'
    $ndkPropertiesPath = Join-Path $ndkPath 'source.properties'
    $ndkRevisionMatch = if (Test-Path -LiteralPath $ndkPropertiesPath) {
        Select-String -LiteralPath $ndkPropertiesPath -Pattern '^Pkg\.Revision\s*=\s*(.+)$' | Select-Object -First 1
    } else { $null }
    $ndkRevision = if ($ndkRevisionMatch) { $ndkRevisionMatch.Matches.Groups[1].Value.Trim() } else { 'Not installed or revision unknown' }
    Add-Check -Name 'Android NDK 27.0.12077973' `
        -Available ($ndkRevision -eq '27.0.12077973') `
        -Detail $(if ($ndkRevision) { "$ndkPath (revision $ndkRevision)" } else { $ndkPath })
    $androidCmakePath = Join-Path $androidSdkRoot 'cmake\3.22.1\bin\cmake.exe'
    Add-Check -Name 'Android SDK CMake 3.22.1' `
        -Available (Test-Path -LiteralPath $androidCmakePath) `
        -Detail $androidCmakePath
    $sdkmanagerPath = Join-Path $androidSdkRoot 'cmdline-tools\latest\bin\sdkmanager.bat'
    Add-Check -Name 'Android SDK Command-line Tools' `
        -Available (Test-Path -LiteralPath $sdkmanagerPath) `
        -Detail $sdkmanagerPath
    $sdkAdbPath = Join-Path $androidSdkRoot 'platform-tools\adb.exe'
    Add-Check -Name 'Android SDK Platform Tools / ADB' `
        -Available (Test-Path -LiteralPath $sdkAdbPath) `
        -Detail $sdkAdbPath
}

$wrapper = Join-Path $repoRoot 'gradlew.bat'
Add-Check -Name 'Gradle Wrapper' -Available (Test-Path -LiteralPath $wrapper) `
    -Detail $(if (Test-Path -LiteralPath $wrapper) { $wrapper } else { 'gradlew.bat is absent' })

$qtConfig = $null
if ($env:Qt6_DIR -and (Test-Path -LiteralPath (Join-Path $env:Qt6_DIR 'Qt6Config.cmake'))) {
    $qtConfig = Join-Path $env:Qt6_DIR 'Qt6Config.cmake'
}
Add-Check -Name 'Qt 6 CMake package' -Available ($null -ne $qtConfig) `
    -Detail $(if ($qtConfig) { $qtConfig } else { 'Qt6_DIR does not point to Qt6Config.cmake' })

$checks | Format-Table -AutoSize -Wrap
$blocked = @($checks | Where-Object { $_.Status -eq 'BLOCKED' })
if ($blocked.Count -gt 0) {
    Write-Error 'Windows C++ toolchain is incomplete. See BLOCKED rows above and WINDOWS_BUILD.md.'
    exit 1
}
Write-Output 'Required Windows C++ tools are available.'
