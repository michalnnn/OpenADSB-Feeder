# Build verification report — Etapa 1.4

**Date:** 2026-12-30 UTC
**Branch / HEAD:** `develop` / `f006328`
**Result:** `BLOCKED` — no project build could be started on this Windows host.

## Project requirements found in source

| Area | Required configuration |
|---|---|
| Portable C++ | CMake 3.22.1 or newer; C++17; CTest; MSVC, GCC or Clang |
| Qt desktop | Qt 6.2+ Widgets; optional root CMake target |
| Android | JDK 17; AGP 8.7.3; Gradle 8.9; SDK Platform 35; Build Tools 34.0.0; NDK 27.0.12077973; SDK CMake 3.22.1 |
| Android JVM | Java target 17; Kotlin `JvmTarget.JVM_17` with Kotlin plugin 2.0.21 |

These versions were read from `CMakeLists.txt`, `build.gradle.kts`, `app/build.gradle.kts` and `.github/workflows/android.yml`. The Android Gradle project has no `gradlew.bat`, wrapper JAR or wrapper properties; CI installs Gradle 8.9 through `gradle/actions/setup-gradle`.

AGP 8.7 requires Gradle 8.9 according to the [official Android Gradle Plugin compatibility table](https://developer.android.com/build/releases/about-agp). The current SDK component syntax is consistent with the [Android SDK Manager documentation](https://developer.android.com/tools/sdkmanager).

## Windows host inventory

| Component | Observed value | Status |
|---|---|---|
| Windows | `10.0.26300.10253`, AMD64 | TESTED |
| PowerShell | 7.7.0 | TESTED |
| C: free space | 366.51 GB at inventory time | TESTED |
| Visual Studio | Community `18.13.12514.329`, `C:\Program Files\Microsoft Visual Studio\18\Community` | TESTED |
| MSVC x64/x86 and `cl` | `vswhere` component missing; `cl` not on PATH | BLOCKED |
| Windows SDK | No KitsRoot10 registry entry and no common Windows Kits 10 Include directory; no VS Windows 10/11 SDK component | BLOCKED |
| CMake / CTest | Not found on PATH | BLOCKED |
| Ninja / Qt 6 tools | Not found | NOT RUN / unavailable |
| JDK 17 / Gradle / ADB | `java`, `javac`, `gradle`, `adb` not found | BLOCKED |
| Android SDK | `ANDROID_HOME`, `ANDROID_SDK_ROOT` unset; default SDK directory absent | BLOCKED |
| Gradle Wrapper | `gradlew.bat` absent | BLOCKED |
| Git | Available at `C:\Program Files\Git\cmd\git.exe` | TESTED |
| winget | WindowsApps alias resolves, but `winget --version` could not start; Windows returned access denied | BLOCKED |

No package was installed, no elevated operation was requested, no SDK license was accepted and no build directory was created.

## Commands executed and results

| Command/check | Exit | Actual result |
|---|---:|---|
| `cmd /c ver` and PowerShell inventory (`Get-Command`, environment variables, disk, `vswhere`, SDK paths) | 0 | Reported the host inventory above. |
| `winget --version` | 1 | Process launch failed with “The system cannot access the file.” No installation was attempted. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/check-toolchain.ps1` | 1 | Correctly reported missing MSVC, Windows SDK, CMake and CTest. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/configure-core.ps1` | 1 | Stopped at the CMake-missing guard. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/build-core.ps1` | 1 | Stopped because `build/windows-core` is not configured. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/test-core.ps1` | 1 | Stopped because `CTestTestfile.cmake` is absent. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/build-qt.ps1` | 1 | Stopped because neither `Qt6_DIR` nor `CMAKE_PREFIX_PATH` is set. |
| PowerShell AST parse for all five `scripts/windows/*.ps1` files | 0 | All five parsed with zero syntax errors. |
| `git diff --check` | 0 | No whitespace errors; Git emitted only LF-to-CRLF notices. |

The commands below were **NOT RUN** because their executables were not available:

```text
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release --parallel
ctest --test-dir build/core --build-config Release --output-on-failure --verbose
gradle --no-daemon assembleDebug :app:externalNativeBuildDebug
gradle connectedDebugAndroidTest
```

No C++ binary, CTest result, Android APK/JNI library, Qt binary or instrumented Android test was produced. The fixture replay was not executed, so its runtime counters are unknown.

## Manual path to unblock Windows

Follow the current [Windows build guide](WINDOWS_BUILD.md). The minimum C++ action is to use Visual Studio Installer and manually select **Desktop development with C++**, the MSVC x64/x86 tools, a Windows 11 SDK and C++ CMake tools. The Android section lists the exact JDK/SDK/NDK/CMake/Gradle versions and requires the user to review SDK license prompts manually. None of those steps was performed here.

**Overall:** source configuration is present and statically reviewed; `BUILD VERIFIED` is not achieved.
