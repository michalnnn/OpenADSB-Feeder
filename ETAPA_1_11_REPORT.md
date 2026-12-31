# OpenADSB Feeder – Etapa 1.11: cross-platform CI repair

## Summary

The CI failures were reproduced against commit d6fbfa006a7ece5c424c7654382771f93bd70bd2 on branch develop.

1. Whitespace failure: GitHub Actions runs git diff --check in its changed-file whitespace step. It reported 22 extra blank lines at EOF and trailing spaces on the Date line in ANDROID_LINT_CLEANUP_REPORT.md. Those formatting-only defects were removed. The license/hash script was not weakened or changed.
2. Linux/macOS compile failure: the first FakeRtlTcpServer getsockname call passed int* for addrlen. POSIX requires socklen_t*; Winsock requires int*. The test now uses a platform-specific SocketAddressLength alias. accept uses the same alias, and bind passes a value of that type. No production networking code changed.

## Status

| Item | Status | Result |
|---|---|---|
| Whitespace formatting correction | IMPLEMENTED | Removed only terminal blank lines and the two spaces after the Android report date |
| Portable test socket length type | IMPLEMENTED | int for Winsock, socklen_t for POSIX |
| Windows Release configure/build | BUILD VERIFIED | Configure and ALL_BUILD both exit code 0 |
| Windows CTest | TESTED | 3/3 tests passed |
| Exact license and fixture verification | TESTED | PASS; MIT and BSD-3-Clause fixture notices and SHA-256 verified |
| Exact local whitespace verification | TESTED | git diff --check and proposed-tree check passed |
| Linux CMake build/CTest | NOT RUN | WSL returns E_ACCESSDENIED; no native Linux compiler/container runtime found |
| macOS CMake build/CTest | NOT RUN | Current host is Windows; no macOS runner or remote execution was used |
| Android build | NOT RUN | JDK 17 and SDK components exist, but no Gradle command or Gradle Wrapper exists |
| GitHub Actions run after correction | NOT RUN | No commit or push was performed |

## Exact verification commands and results

Windows CMake configure:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' -S . -B build-windows-etapa-1-9 -G 'Visual Studio 18 2026' -DBUILD_TESTING=ON

PASS, exit code 0. Visual Studio 18 generator configured the current checkout using Windows SDK 10.0.26100.0.

Windows Release build:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows-etapa-1-9 --config Release --target ALL_BUILD --parallel

PASS, exit code 0. The output included openadsb_core, openadsb_rtl_tcp_client, openadsb_core_tests, openadsb_rtl_tcp_probe and openadsb_rtl_tcp_tests. The modified rtl_tcp_client_tests.cpp compiled.

Windows CTest:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows-etapa-1-9 --build-config Release --output-on-failure --verbose

PASS, exit code 0; 3/3 tests passed. The core test preserved the fixture result: 356868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17, 142 decoded messages and 1 tracked aircraft.

License and fixture verification, using the installed Git for Windows Bash:

    & 'C:\Program Files\Git\bin\bash.exe' scripts/check-licenses.sh

PASS, exit code 0: Project MIT license and BSD-3-Clause fixture notices verified. The script also checked the fixture hash.

Whitespace verification:

    git diff --check

PASS, exit code 0. Git printed only LF/CRLF conversion warnings from core.autocrlf; it reported no whitespace errors.

    git diff --check d6fbfa006a7ece5c424c7654382771f93bd70bd2^

PASS, exit code 0. This checks the proposed working tree against the parent of d6fbfa0, including the original commit changes and the local corrections. The historical committed range d6fbfa0^..d6fbfa0 itself still contains the original errors; it was not rewritten. A future commit containing these fixes will be the range checked by the next GitHub Actions run.

Before correction, this exact historical range check failed with 22 new blank lines at EOF and one trailing-whitespace line. After correction, the local and proposed-tree checks pass.

## Linux, macOS and Android limitations

Linux was not tested. WSL query wsl.exe --list --quiet exited 1 with Wsl/E_ACCESSDENIED. No native gcc, g++, clang, Docker or Linux CMake environment was found. Git Bash is available only as a shell and is not a Linux C++ environment.

macOS was not tested: this is a Windows host, and no macOS host or remote CI execution was available.

Android was not built. Java and javac report Temurin 17.0.21.1. The SDK selected by local.properties exists and contains API 35, NDK 27.0.12077973 and CMake 3.22.1, but gradlew.bat and gradle/wrapper/gradle-wrapper.properties are absent, Gradle is not on PATH and no cached Gradle wrapper distribution was found. No SDK licenses were accepted.

## Scope and safety

The C++ change is limited to tests/core/rtl_tcp_client_tests.cpp. Existing loopback behavior and all three Windows CTests pass. The production rtl_tcp client and socket behavior are unchanged. The fixture, BSD notice, MIT license, security checks and scripts/check-licenses.sh are unchanged.

No commit, push, branch change, dependency install or destructive cleanup was performed.

