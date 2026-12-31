# ETAPA 2.0 - Build verification

## Host and tools found

- Windows host reports build target Windows 10.0.26300; Visual Studio 18 Community 2026 toolchain is installed.
- CMake: 4.3.1-msvc1.
- MSVC: 19.52.37032.
- Windows SDK selected by CMake: 10.0.26100.0.
- C++ standard: C++17.
- JDK: Temurin 17.0.21.1.
- Android SDK: Platform 35 and Build Tools 34.0.0 are installed; NDK 27.0.12077973 and Android CMake 3.22.1 are installed.
- Android Studio is installed. Gradle 8.9 and Gradle Wrapper files are missing. SDK adb 37.0.3 exists, but no device is attached.
- Qt 6/qmake is not installed. Linux and macOS runners were not used locally.

## Commands actually run

Build output was kept outside the repository in the writable directory C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2.

    cmake -S C:\Users\uzivatel\Documents\OpenADSB-Feeder -B C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2 -DBUILD_TESTING=ON

Result: exit 0. CMake identified MSVC 19.52.37032, selected Windows SDK 10.0.26100.0, configured and generated successfully.

    cmake --build C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2 --config Release --parallel 1

Result: exit 0. Built openadsb_core, openadsb_rtl_tcp_client, openadsb_rtl_tcp_device, openadsb_rtl_tcp_probe, openadsb_core_tests and openadsb_rtl_tcp_tests.

    ctest --test-dir C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2 -C Release --output-on-failure --verbose

Result: exit 0, 100% passed, 0 of 3 tests failed. Total test time 4.45 seconds. Tests were openadsb_core_tests, openadsb_rtl_tcp_tests and openadsb_rtl_tcp_probe_fixture.

The rtl_tcp regression also ran directly after the final lifecycle-test correction and printed: All rtl_tcp protocol/client tests passed.

## Replay evidence

The CTest fixture output was 356868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17 frames, 142 decoded messages and 1 tracked aircraft.

The exact live capture command was run with the newly built project executable:

    openadsb_rtl_tcp_probe.exe --replay-u8iq C:\Users\uzivatel\Documents\OpenADSB-Feeder\captures\live-rtl-sdr-20261230-01\samples.u8iq

Exit 0 means the file was accepted and replayed; it does not mean ADS-B messages were decoded. Output: 9965568 samples, 145591 preamble candidates, 79635 candidate frames, 0 CRC-valid DF17, 0 messages and 0 aircraft.

## NOT RUN / BLOCKED

- Android assembleDebug, native Android build, JVM tests, lint and instrumentation: NOT RUN because Gradle 8.9 and a Gradle Wrapper are unavailable. No SDK licenses were accepted.
- Instrumentation on device: NOT RUN; adb lists no connected device.
- Qt desktop: NOT RUN; Qt 6 Widgets package is absent.
- Linux/macOS build and CTest: NOT RUN locally. The repository workflow has a three-OS C++ matrix, but no hosted run was initiated.
- Android/Qt distribution artifacts: NOT RUN.
## Follow-up run after adapter recovery regression

The adapter was changed to recover from the `Error` state after a peer disconnect, and a loopback regression was added. These exact commands were run again:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build 'C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2' --config Release --parallel 1
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir 'C:\Users\uzivatel\Documents\apka na sdr flyghradar24\build-etapa-2-0-r2' -C Release --output-on-failure --verbose
```

Build exit: **0**. CTest exit: **0**, **3/3 passed**, total **4.55 s** on the final rerun. `openadsb_rtl_tcp_tests` passed in 4.44 s and includes the new disconnect/reconnect test. Fixture replay again produced 356868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17, 142 decoded messages and one tracked aircraft.

The license script was then run as `bash scripts/check-licenses.sh`; it printed `Project MIT license and BSD-3-Clause fixture notices verified.` and exited **0**. Git Bash initially failed inside the restricted run with `NtCreateDirectoryObject ... 0xC0000022`; the same read-only verification succeeded when rerun with the authorized standard execution context.