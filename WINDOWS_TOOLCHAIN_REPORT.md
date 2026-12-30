# Windows toolchain report

## Inventory observed

- Windows: `Microsoft Windows [Version 10.0.26300.10253]`; architecture `AMD64`.
- `C:` free space at check: 367.88 GB.
- Visual Studio Community 2026 `18.13.12514.329` at `C:\Program Files\Microsoft Visual Studio\18\Community`.
- `vswhere` found no `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` component and no `VC\Tools\MSVC` directory. `cl` is not on PATH.
- `vswhere` found no Visual Studio CMake component. Standalone `cmake` and `ctest` are not on PATH.
- Windows SDK: no `KitsRoot10` registry root and neither common Windows Kits 10 `Include` path exists.
- Ninja, Qt `qmake`/`qtpaths6`, Java/Javac, Gradle, ADB, Android Studio and default Android SDK are not available in the checked shell/paths.
- `JAVA_HOME`, `ANDROID_HOME` and `ANDROID_SDK_ROOT` are empty. `gradlew.bat` is absent.
- `git` is available at `C:\Program Files\Git\cmd\git.exe`.
- `Get-CimInstance Win32_OperatingSystem` was denied by the sandbox; `cmd /c ver` supplied the OS version above.

## Commands actually run

- `cmd /c ver`
- `Get-Command cl,clang++,g++,cmake,ctest,ninja,java,javac,gradle,adb`
- `vswhere -latest -products '*' -format json`
- `vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`
- `vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`
- `scripts/windows/check-toolchain.ps1` — exited 1 with the expected missing-tool diagnostics.
- `scripts/windows/configure-core.ps1`, `build-core.ps1`, `test-core.ps1` and `build-qt.ps1` — each exited 1 at its guard; no build directory was created.
- PowerShell parser check for five Windows scripts — all passed.

## Installation path to remove the block

1. Open Visual Studio Installer, choose **Modify** for Visual Studio Community 2026 and select **Desktop development with C++**.
2. Ensure MSVC x64/x86 tools and a Windows 11 SDK are selected. Add **C++ CMake tools for Windows** or install official CMake 3.22.1 or later with its standard installer. Review installer terms in the normal UI.
3. Open **Developer PowerShell for VS 2026** and run `scripts/windows/check-toolchain.ps1`.
4. Configure/build/test using the commands in `WINDOWS_BUILD.md`.

No component was installed, no elevated operation was attempted and no license was accepted.

## Etapa 1.4 recheck — 2026-12-30 UTC

- `cmd /c ver`: Windows `10.0.26300.10253`; process architecture `AMD64`; PowerShell `7.7.0`; C: free space `366.51 GB` at this recheck.
- Visual Studio remains `18.13.12514.329` at `C:\Program Files\Microsoft Visual Studio\18\Community`. `vswhere` found no MSVC x64/x86, Windows 11 SDK, Windows 10 SDK or Visual Studio CMake component.
- `cl`, `cmake`, `ctest`, Ninja, Qt tools, Java/Javac, Gradle and ADB remain unavailable. `git` is present. `winget.exe` resolves to the WindowsApps alias, but `winget --version` could not start: Windows returned “The system cannot access the file.” No package install was attempted.
- `scripts/windows/check-toolchain.ps1` ran under PowerShell 7 with exit code 1 and listed missing MSVC, Windows SDK, CMake and CTest. The configure/build/test/Qt scripts also ran and exited 1 at their intended missing-prerequisite guards. PowerShell parser checks passed for all five scripts.
- The SDK inventory script now checks the exact Platform 35, Build Tools 34.0.0, NDK 27.0.12077973, CMake 3.22.1, command-line tools and ADB paths when an SDK root exists. No SDK root was present, so those components remain unavailable here.
- `git diff --check` completed with exit code 0; Git printed only its LF-to-CRLF conversion notices. No build directory was created.

The exact manual Android environment setup is in [WINDOWS_BUILD.md](WINDOWS_BUILD.md). Installation remains a user action because this stage prohibits installs and automatic license acceptance.

