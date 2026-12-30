# Test results

Statuses use only `IMPLEMENTED`, `BUILD VERIFIED`, `TESTED`, `HARDWARE VERIFIED`, `PLANNED`, `BLOCKED` and `NOT RUN`. Source presence is not reported as a passing test.

| Test/check | Status | Exact command | Result / reason |
|---|---|---|---|
| CMake configure (portable core) | NOT RUN | `cmake -S . -B build/core -DBUILD_TESTING=ON` | CMake is not installed/available in the local Windows PATH |
| C++ compile | NOT RUN | `cmake --build build/core --config Release --parallel` | CMake and a C++ compiler are unavailable |
| CTest | NOT RUN | `ctest --test-dir build/core --build-config Release --output-on-failure` | CTest and the build output do not exist |
| Station validation/geodesics test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Assertions cover valid/boundary/invalid coordinates, distance and cardinal bearing; executable not built |
| DF17 CRC/field test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Known DF17 vectors, ICAO/type/callsign, Q-bit altitude, metric M-bit rejection, raw CPR fields and single-bit CRC failure assertions; executable not built |
| Global airborne CPR test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Known even/odd reference pair, raw fields, age limit and out-of-range rejection; executable not built |
| Aircraft tracker test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | CPR resolution, bounded history/capacity, out-of-order rejection and stale expiry; executable not built |
| IQ conversion, 2 MS/s DF17 demodulation and receiver pipeline test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Unsigned IQ conversion, every frame split boundary, two frames in one block, sample timestamps, discontinuity reset, uniform background rejection, malformed/non-finite/overflowing input rejection, CRC rejection and tracker forwarding; executable not built |
| Demodulator counter regression source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Confirms one valid sliced synthetic DF17 and one invalid-CRC candidate are counted distinctly; C++ test not run |
| Surface CPR, TC19 velocity and tracker regression source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Published north surface pair, new southern hemisphere NL regression, TC19 vectors and tracker range checks; C++ test not run |
| SDR contract test double source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Exercises enumeration, unknown ID, device lifecycle, bounded sample read and metadata through the interface; it is not a hardware backend and C++ test not run |
| Public real IQ fixture replay test source | IMPLEMENTED | Runs as `openadsb_core_tests` after CMake build | Replays `tests/core/fixtures/dump1090-modes1.bin` in 64 KiB blocks; source prints all required replay counters, including unique decoded ICAO addresses. BSD-3-Clause notice included; C++ test not run |
| Android debug/native build | NOT RUN | `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug` | JDK, Gradle and Android SDK unavailable locally |
| Android instrumented tests | NOT RUN | `gradle connectedDebugAndroidTest` | JDK/Gradle/SDK and device/emulator unavailable |
| JNI core validation test source | IMPLEMENTED | `gradle connectedDebugAndroidTest` | Valid and out-of-range station cases asserted; test APK/device not run |
| SQLite station repository test source | IMPLEMENTED | `gradle connectedDebugAndroidTest` | Unconfirmed/invalid saves rejected; manual confirmed station saved/reloaded; not run |
| GitHub C++ CI job | IMPLEMENTED | `.github/workflows/android.yml` core-tests matrix; remote run requires publishing the working-tree workflow change | `HEAD`, `origin/develop` and `origin/main` do not contain this C++ job; no PR/push was performed |
| License notice and fixture hash CI check | IMPLEMENTED | `bash scripts/check-licenses.sh` in `license-notices` job | Script verifies project MIT header, BSD-3-Clause text, attribution and fixture hash; workflow is local and was not run |
| `git diff --check` | TESTED | `git diff --check` | No whitespace errors; LF-to-CRLF conversion warnings only |
| Full text-file trailing whitespace scan | TESTED | `rg -n '[\t ]+$' --hidden --glob '!.git/**' --glob '!tests/core/fixtures/*.bin' --glob '*.md' --glob '*.cpp' --glob '*.hpp' --glob '*.ps1' --glob '*.yml' --glob '*.kts' --glob '*.kt' --glob '*.sh' --glob '*.txt' --glob '*.cmake' .` | `rg` exit 1 means no matching trailing whitespace; the PowerShell wrapper returned 0 for this expected no-match result |
| MIT/BSD notice and fixture integrity | TESTED | PowerShell inspection plus `Get-FileHash -Algorithm SHA256` | MIT header, attribution, three BSD clauses and documented fixture SHA-256 all matched |
| Windows PowerShell script syntax | TESTED | `[System.Management.Automation.Language.Parser]::ParseFile(...)` over `scripts/windows/*.ps1` | All five Windows scripts parsed with zero syntax errors |
| Windows toolchain/configure/build/test/Qt guards | TESTED | `scripts/windows/check-toolchain.ps1`, `configure-core.ps1`, `build-core.ps1`, `test-core.ps1`, `build-qt.ps1` | Expected exit code 1 with missing-component diagnostics; no Windows build directories created |
| License check script execution in local Windows shell | BLOCKED | `bash scripts/check-licenses.sh` using the Git for Windows Bash executable | Git Bash failed during MSYS initialization with `NtCreateDirectoryObject ... 0xC0000022` before the script ran; license files and fixture SHA-256 were separately inspected in PowerShell |
| Changed/new-file trailing-whitespace scan | TESTED | PowerShell scan over `git diff --name-only` plus `git ls-files --others --exclude-standard` | No trailing whitespace found across 75 changed/new text files |
| Checklist/completion matrix coverage | TESTED | PowerShell extraction of checklist IDs and completion matrix rows | All 118 IDs from A–O are present exactly once; checklist states use the allowed vocabulary |
| Known credential-pattern scan | TESTED | `rg -l -i` for private-key headers, common GitHub token prefixes and AWS access-key IDs across the repository | No matching files; this is a limited pattern scan, not a general secret scanner |
| Generated binary/keystore scan | TESTED | PowerShell recursive scan for APK/AAB/native binaries/keystores | No matching artifacts found |
| SDR hardware receive | NOT RUN | N/A | No concrete SDR backend or connected device |

## Environment inventory

The host returned `Microsoft Windows [Version 10.0.26300.10253]`, architecture `AMD64`, and `C:` free space was 367.88 GB at this check. Visual Studio Community 2026 `18.13.12514.329` is installed, but `vswhere` reports that the MSVC x86/x64 tools and Visual Studio CMake components are missing. The Windows SDK registry root and common SDK include directories are absent. `cmake`, `ctest`, `cl`, `clang++`, `g++`, `java`, `javac`, `gradle`, and `adb` are unavailable from this workspace. Android Studio/SDK are absent and `JAVA_HOME`, `ANDROID_HOME`, and `ANDROID_SDK_ROOT` are empty. `Get-CimInstance Win32_OperatingSystem` was denied by the sandbox; `cmd /c ver` provided the Windows version above. No installation or license acceptance was attempted.

Global CPR (including the new southern hemisphere case), synthetic IQ/tracker cases, metric-altitude/velocity range regressions and the public real-IQ replay case are present in the C++ test source. They remain `IMPLEMENTED`, not `TESTED`, because the local machine still has no CMake or C++ compiler. The optional Qt shell and raw IQ file-replay path are source-only and have not been configured or launched. `app/build.gradle.kts` pins NDK 27.0.12077973 to match the Android CI component installation.

## Etapa 1.4 checks — 2026-12-30 UTC

| Check | Status | Exact command | Exit / result |
|---|---|---|---|
| Windows toolchain inventory | TESTED | `cmd /c ver`; `Get-Command winget,java,javac,gradle,adb,cmake,ctest,ninja,cl,git,qmake,qtpaths6`; `vswhere` component queries | Inventory completed. VS Community exists but MSVC/Windows SDK are absent. `winget.exe` resolves but `winget --version` could not start (Windows access denied). |
| PowerShell parser | TESTED | `[System.Management.Automation.Language.Parser]::ParseFile(...)` over `scripts/windows/*.ps1` | Exit 0; all five scripts parsed without syntax errors. |
| Windows script missing-tool guards | TESTED | `pwsh -NoLogo -NoProfile -File scripts/windows/check-toolchain.ps1` and same for `configure-core.ps1`, `build-core.ps1`, `test-core.ps1`, `build-qt.ps1` | Exit 1 for each, with expected missing MSVC/SDK/CMake/CTest/Qt or unconfigured build diagnostics. These are guard checks, not builds or CTest. |
| C++ configure/build/CTest and real fixture replay | NOT RUN | `cmake -S . -B build/core -DBUILD_TESTING=ON`; `cmake --build build/core --config Release --parallel`; `ctest --test-dir build/core --build-config Release --output-on-failure --verbose` | CMake, CTest and a C++ compiler are absent. No project test executed; `modes1.bin` counters remain unknown. |
| Android build/JNI/tests | NOT RUN | `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug`; `gradle connectedDebugAndroidTest` | JDK, Gradle and Android SDK are absent; no Android device/emulator is connected. |
| Qt desktop build | NOT RUN | `cmake -S . -B build/windows-qt -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON` | Qt 6, CMake and compiler are absent. |
| Workflow/static source review | IMPLEMENTED | Read `.github/workflows/android.yml`, Gradle files and CMake files; official runner/SDK docs inspected | Exact project versions and job failure propagation reviewed. GitHub-hosted workflow was not run or published. |
| Limited secret/artifact scans | TESTED | `rg -n --hidden --glob '!.git/**' --glob '!tests/core/fixtures/*.bin' '(-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----|gh[pousr]_[A-Za-z0-9]{20,}|AKIA[0-9A-Z]{16})' .`; extension scan with `rg --files` | No known-pattern matches and no APK/native binary/keystore extensions found. This is not a comprehensive secret scan. |
| Etapa 1.4 whitespace | TESTED | `git diff --check` | Exit 0; only LF-to-CRLF notices. |

The Etapa 1.4 source corrections are present but their C++ regression assertions have not run. No build or test in this section is reported as passed unless the exact check above actually ran.
