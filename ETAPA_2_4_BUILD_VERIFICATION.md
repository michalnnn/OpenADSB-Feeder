# Etapa 2.4 Build Verification

Date: 2026-12-31
Working directory: `C:\Users\uzivatel\Documents\OpenADSB-Feeder`
Branch / HEAD: `develop` / `bdc2133`

## Toolchain observed

- Windows 11 x64.
- Temurin OpenJDK and javac: 17.0.21.1.
- Gradle: 8.9, invoked from `C:\Gradle\gradle-8.9\bin\gradle.bat`.
- Android Gradle Plugin: 8.7.3; Kotlin Gradle plugin: 2.0.21 (project configuration).
- Android SDK: `C:\Users\uzivatel\AppData\Local\Android\Sdk`; API 35 platform and Build Tools 34.0.0 present.
- Android NDK: 27.0.12077973.
- Android CMake: 3.22.1.
- ADB: SDK Platform Tools under the SDK path.
- Host CMake: 4.3.1-msvc1 from the installed Visual Studio 18 Community CMake component. It was not on the shell PATH; no tool was installed.
- Gradle Wrapper files are absent; installed Gradle 8.9 was used directly.
- `JAVA_HOME`, `ANDROID_HOME` and `ANDROID_SDK_ROOT` were unset in this shell. Gradle used the current Temurin JDK; project `local.properties` points to the installed SDK.

## Windows CMake

Commands run:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --version
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' -S . -B .\build-windows-etapa-1-9 -DCMAKE_BUILD_TYPE=Release
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build .\build-windows-etapa-1-9 --config Release --parallel 8
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir .\build-windows-etapa-1-9 -C Release --output-on-failure
```

- CMake configure: exit 0.
- Release build: exit 0; built core, rtl_tcp client/device, tests and probe.
- CTest: exit 0, 3/3 passed. The rtl_tcp executable test includes loopback cases for fragmented/invalid streams, peer disconnect and reconnect, stop during connect and reconnect backoff, pending-read cancellation and native-session lifecycle.
- CMake noted that `CMAKE_BUILD_TYPE` is unused by this Visual Studio multi-config generator; Release was selected by `--config Release`. This was a non-fatal warning.

## Android Gradle and JNI

Exact command:

```powershell
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon --console=plain :app:externalNativeBuildDebug :app:assembleDebug :app:testDebugUnitTest :app:connectedDebugAndroidTest :app:lintDebug
```

Result: exit 0, `BUILD SUCCESSFUL in 40s`, 83 actionable tasks (11 executed, 72 up-to-date).

- `:app:externalNativeBuildDebug`: completed CMake configure/build for arm64-v8a, armeabi-v7a, x86 and x86_64.
- `:app:assembleDebug`: completed; APK at `C:\Users\uzivatel\Documents\OpenADSB-Feeder\app\build\outputs\apk\debug\app-debug.apk`, 14,708,369 bytes.
- APK ZIP contains `libopenadsb_native.so` for all four ABIs.
- `:app:testDebugUnitTest`: `NO-SOURCE`; no JVM unit tests were executed.
- `:app:connectedDebugAndroidTest`: 8 tests finished on `Medium_Phone_API_37.0 (AVD) - 17`, 8 passed, 0 failed. An earlier attempt failed 1 test because a destroyed JNI handle returned an empty array instead of null; a registry-handle guard corrected that case before the final run. XML: `app/build/outputs/androidTest-results/connected/debug/TEST-Medium_Phone_API_37.0(AVD) - 17-_app-.xml`.
- `:app:lintDebug`: exit 0; 6 warnings, 0 errors.
- Non-fatal Gradle SDK warning: installed SDK XML is version 4 while this build tooling parser reports support through version 3.

Lint warnings: 5 `GradleDependency` recommendations (Compose BOM, activity-compose, lifecycle-runtime-ktx, test runner and test ext junit) and 1 `MissingApplicationIcon`. Dependency changes were intentionally not made; no suitable project icon artwork was found.

## IQ replay

Public real-IQ fixture command:

```powershell
.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\tests\core\fixtures\dump1090-modes1.bin
```

Exit 0. Output: `accepted_iq_blocks=11 processed_iq_samples=356868 preamble_candidates=728 candidate_frames=207 crc_valid_df17_frames=142 decoded_messages=142 tracked_aircraft=1`.

The initially attempted filename `tests/core/fixtures/modes1.bin` does not exist in this checkout and the probe correctly rejected it (exit 8). The repository's actual, licensed fixture is `dump1090-modes1.bin`; the corrected command above and registered CTest fixture passed.

Local capture command:

```powershell
.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\captures\live-rtl-sdr-20261230-01\samples.u8iq
```

Exit 0. Output: 305 accepted blocks, 9,965,568 samples, 145,591 preamble candidates, 79,635 candidate frames, 0 CRC-valid DF17, 0 decoded messages and 0 tracked aircraft.

## Repository checks

- `& 'C:\Program Files\Git\bin\bash.exe' scripts/check-licenses.sh`: exit 0; output states project MIT license and BSD-3-Clause fixture notices verified.
- `git diff --check`: exit 0. Git emitted line-ending conversion advisories for existing LF files; no whitespace error was reported.
- MIT `LICENSE`, `LICENSES.md` and `tests/core/fixtures/NOTICE.md` were not modified by this stage.

## Not run

- Linux, macOS and Qt builds: not available in this local Windows session and not run.
- Physical Android phone and physical RTL-SDR: not run.
- No SDK package installation or license acceptance was performed.
## Release candidate rebuild after version bump

After app versionName changed to 0.1.0-alpha.1, the full Gradle command listed above was rerun on 2026-12-31. It exited 0, rebuilt native targets for all four ABIs, assembled the APK, ran 8/8 instrumentation tests and completed lint with 6 warnings and 0 errors. The current APK is 12,166,337 bytes with SHA-256 B2219A920033BD18B4B0299DBC5233EA1660C11A6139713679F20ECBCCB8D8C0; aapt reports versionCode 1 and versionName 0.1.0-alpha.1. This release-candidate artifact supersedes the earlier stage snapshot size recorded above.
