# Windows build

## Current machine

The recorded inventory found Visual Studio Community 2026, but not its MSVC C++ tools, a Windows SDK, CMake, or CTest. Qt 6, JDK 17, Android SDK, Gradle and the Gradle Wrapper are also unavailable. `winget.exe` resolves from the WindowsApps alias, but it could not start in this sandbox (Windows returned access denied). No installer was run and no license was accepted. See [WINDOWS_TOOLCHAIN_REPORT.md](WINDOWS_TOOLCHAIN_REPORT.md) for the exact inspection result.

## Install the missing C++ components

1. Open **Visual Studio Installer** from the Start menu.
2. Select **Modify** for **Visual Studio Community 2026**.
3. Select the **Desktop development with C++** workload. Ensure the installer selects the MSVC x64/x86 compiler and libraries, a Windows 11 SDK, and **C++ CMake tools for Windows**.
4. Review and accept any installer terms in the normal Visual Studio Installer dialog. The repository scripts do not install components or accept terms.
5. Launch **Developer PowerShell for VS 2026** from Start. Check that `cl`, `cmake` and `ctest` resolve there. CMake 3.22.1 or later is required by the root project; CTest is shipped with CMake. If the installed CMake is older, install a compatible release using the official CMake installer and its normal license dialog.

Ninja is optional; the scripts use the Visual Studio generator selected by CMake. Qt is not needed for the portable core build. To build the optional desktop target, install a Qt 6.2+ package that includes the Qt Widgets development files under terms you have reviewed, then set `Qt6_DIR` to the directory containing `Qt6Config.cmake`. No Qt installer or license is automated here.

## Build and test the portable core

From the repository root in Developer PowerShell:

```powershell
.\scripts\windows\check-toolchain.ps1
.\scripts\windows\configure-core.ps1
.\scripts\windows\build-core.ps1
.\scripts\windows\test-core.ps1
```

The scripts stop on a missing tool or nonzero exit code. They do not delete build directories. CMake output is kept in `build/windows-core`; CTest writes its log under `build/windows-core/Testing/Temporary/`.

## Optional Qt desktop build

After installing Qt and reviewing its terms, set `Qt6_DIR` in the current PowerShell session to the Qt Widgets CMake package directory, then run:

```powershell
$env:Qt6_DIR = 'C:\path\to\Qt\lib\cmake\Qt6'
.\scripts\windows\build-qt.ps1
```

The Qt script only configures and builds. It never installs Qt or changes system environment variables. A successful core build does not verify the Qt application.

## Android builds

Android is separate from the MSVC core path. The current project configuration requires JDK 17, Android Gradle Plugin 8.7.3, Gradle 8.9, Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 and Android SDK CMake 3.22.1. The repository currently has no Gradle Wrapper.

1. Install Eclipse Temurin JDK 17 from [Eclipse Adoptium](https://adoptium.net/temurin/releases/?version=17), reviewing the installer terms yourself. Set `JAVA_HOME` to its install directory and add `%JAVA_HOME%\bin` to the user PATH.
2. Install the stable Android Studio release from [developer.android.com/studio](https://developer.android.com/studio). Open **Tools > SDK Manager** and choose a single Android SDK location. Under **SDK Platforms**, select **Android 15 / API 35**. Under **SDK Tools**, select **Android SDK Build-Tools 34.0.0**, **Android SDK Command-line Tools (latest)**, **Android SDK Platform-Tools**, **NDK (Side by side) 27.0.12077973**, and **CMake 3.22.1**. Review any displayed Android SDK agreements and accept them manually in the official SDK Manager before applying the selection. Do not pipe answers to `sdkmanager --licenses` or suppress a license error.
3. Set both `ANDROID_HOME` and `ANDROID_SDK_ROOT` to the selected SDK directory. Add `%ANDROID_HOME%\platform-tools` to the user PATH. Verify `platforms\android-35\android.jar`, `build-tools\34.0.0\aapt.exe`, `ndk\27.0.12077973\source.properties`, and `cmake\3.22.1\bin\cmake.exe` exist.
4. Install the official Gradle 8.9 binary distribution from [Gradle releases](https://gradle.org/releases/), review its Apache-2.0 terms and add its `bin` directory to PATH. No Gradle Wrapper is present, so a verified system Gradle 8.9 is required for a local build.
5. In a new PowerShell, run `java -version`, `javac -version`, `gradle --version`, `adb version` and `& "$env:ANDROID_HOME\cmake\3.22.1\bin\cmake.exe" --version`. Then run the Android commands in `BUILDING.md`. A connected device or emulator is required for instrumented tests; it is not needed for APK/native assembly.

This guide does not install Android components or accept SDK licenses. SDK Manager may show separate package licenses; stop and review them before accepting. A failed install must remain a failure until the missing package or manually reviewed license is resolved.
