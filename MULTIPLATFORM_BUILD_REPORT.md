# Multiplatform build report

No platform build was reported as passing in this work.

| Target | Status | Evidence / blocker |
|---|---|---|
| Windows C++17 core and CTest | BLOCKED | Visual Studio exists, but MSVC x64/x86, Windows SDK, CMake and CTest are missing. Windows configure guard exited 1 before creating a build directory. |
| Linux C++17 core and CTest | NOT RUN | Host is Windows. WSL returned `Wsl/E_ACCESSDENIED`; the local GitHub Actions workflow is not published. |
| macOS C++17 core and CTest | NOT RUN | No macOS host or hosted CI run is available without publishing the workflow. |
| Qt desktop | BLOCKED | Qt 6, CMake and a compiler are unavailable. No Qt package was installed and no license was accepted. |
| Android APK / JNI | NOT RUN | JDK 17, Android SDK, Gradle 8.9, pinned NDK/CMake and Gradle Wrapper are unavailable locally. |
| Android instrumentation | NOT RUN | No Android SDK/ADB or device/emulator is available. |

## Prepared CI commands

The local, uncommitted `.github/workflows/android.yml` has a C++ matrix for Ubuntu, Windows and macOS. It runs:

```text
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release --parallel
ctest --test-dir build/core --build-config Release --output-on-failure --verbose --output-junit build/core/ctest-report.xml
```

The workflow also checks the project and fixture notices, checks changed-file whitespace, uploads CTest JUnit XML and keeps the existing Android APK upload. None of these workflow jobs have run. CI is not evidence of a build until the workflow is published and a run finishes successfully.

## Next steps

Use the normal pull request/review process to publish the prepared workflow, then address actual runner errors. For Windows, follow `WINDOWS_BUILD.md` and `WINDOWS_TOOLCHAIN_REPORT.md`. No installation, license acceptance, commit or push was done here.

