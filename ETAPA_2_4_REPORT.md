# Etapa 2.4 – Android Live Receiver Completion Report

Date: 2026-12-31
Branch: `develop`
HEAD at start and end: `bdc2133`
Overall status: **PARTIALLY COMPLETE**. The Android receiver UI, JNI data path, native summaries and emulator lifecycle were implemented and exercised. A live RTL-SDR session and physical-device verification remain unavailable.

## Work completed

- **IMPLEMENTED** — Added bounded aircraft summaries in the shared C++ tracker and receiver pipeline. Summaries are ordered by recent activity and do not copy retained position history.
- **IMPLEMENTED** — Added stale aircraft expiry after 60 seconds when receiver snapshots are polled. The JNI-facing aircraft count and rows use the expired tracker state.
- **IMPLEMENTED** — Added a bounded JNI aircraft-row API (maximum 100 records) and Kotlin parsing/validation for ICAO, numeric fields and valid geographic coordinates.
- **IMPLEMENTED** — ReceiverService polls aircraft rows and publishes them with receiver state. The UI has an aircraft list and a detail view using only fields returned by the decoder.
- **IMPLEMENTED** — The map screen shows decoded valid positions only and explicitly says `MAP PROVIDER NOT CONFIGURED`; it does not imply a basemap exists.
- **IMPLEMENTED** — Demo panel remains separately labelled and does not supply receiver aircraft.
- **IMPLEMENTED** — Tests cover summary ordering/expiry, a loopback session exposing a decoded aircraft row, bounded/invalid JNI handles, and Kotlin rejection of invalid coordinate rows.

The Android JNI target uses the shared `core` CMake subdirectory and links `openadsb_core` plus `openadsb_rtl_tcp_device`. The latter links the existing rtl_tcp client. No second decoder/pipeline was added.

## Verified builds and tests

- Windows Release CMake configure: **BUILD VERIFIED**, exit 0.
- Windows Release CMake build: **BUILD VERIFIED**, exit 0.
- Windows CTest: **TESTED**, 3/3 passed. Its rtl_tcp test executable exercises finite and fragmented streams, invalid headers, disconnect/reconnect, stop during connect/reconnect backoff, pending-read cancellation, and native session lifecycle through loopback fake servers; these are software tests, not hardware tests.
- Android native Gradle build: **BUILD VERIFIED** for arm64-v8a, armeabi-v7a, x86 and x86_64.
- Android debug APK: **BUILD VERIFIED**, exit 0. APK: `app/build/outputs/apk/debug/app-debug.apk`, 14,708,369 bytes; contains `libopenadsb_native.so` for all four ABIs.
- Android JVM unit task: **NOT RUN** as a test suite; Gradle reports `testDebugUnitTest NO-SOURCE`.
- Android instrumentation: **TESTED**, final run 8/8 passed on the existing Android 17 / API 37 AVD. An earlier run exposed one JNI regression: a destroyed handle returned an empty row array instead of null. The bridge now checks the registry handle before constructing rows; the final run passed all 8 tests.
- Android lint: **TESTED**, task succeeds with 6 warnings and 0 errors.
- Project license checker: **TESTED**, exit 0.
- `git diff --check`: **TESTED**, exit 0.

The known public raw-IQ fixture replay is unchanged: 356,868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17 frames, 142 decoded messages and 1 tracked aircraft.

The local capture `captures/live-rtl-sdr-20261230-01/samples.u8iq` replayed successfully as a file, with 9,965,568 samples, 145,591 preamble candidates, 79,635 candidate frames and **0** CRC-valid DF17 frames, decoded messages or tracked aircraft. Offline replay is not a live hardware test.

## Android emulator observations

The built APK was installed and launched on `Medium_Phone_API_37.0 (AVD) - 17`. The Android notification permission prompt appeared. After accepting it on the final installed APK, package manager reported `POST_NOTIFICATIONS: granted=true`.

Three receiver start/stop cycles were exercised across the emulator run. On Start, the app entered `Reconnecting` and showed `rtl_tcp connection failed` for the default `127.0.0.1:1234`, where no rtl_tcp server was running. Android reported the service as foreground with `types=0x00000010` (`connectedDevice`). The counters stayed at zero and the UI did not report LIVE. Stop returned the UI to `Stopped` and ended foreground mode.

The Aircraft screen showed no tracked aircraft. The map screen explicitly reported no configured provider and no valid aircraft positions. No decoded-aircraft detail screen could be populated because no live IQ source was connected.

A cold emulator session briefly showed a system “System UI isn't responding” dialog. The emulator recovered after selecting Wait; subsequent app interaction, instrumentation and service checks completed. No app crash was found in the sampled logcat output. This emulator behavior is recorded as a limitation, not an application pass.

## Remaining limits

- No external rtl_tcp server was available to the Android app. Therefore live IQ arrival, Android live CRC/message counts and live aircraft UI were not verified.
- Only an emulator was attached. Physical Android device and physical RTL-SDR tests are **NOT RUN**.
- This remains network rtl_tcp support, not Android USB RTL-SDR support.
- The known fixture is useful regression evidence, but the available live capture still produces zero CRC-valid frames.
- Lint has 5 dependency-age warnings and 1 missing-icon warning. No dependency was upgraded and no branding was invented.
- Android JVM unit tests have no source set cases; behavior is covered in instrumentation/native tests where listed.

## Change and Git safety

The exact Etapa 2.4 change inventory follows below. Earlier Etapa 2.0–2.3 dirty files were preserved. No reset, checkout, clean, commit, push or license acceptance was performed. Current branch remains `develop`; HEAD remains `bdc2133`.

## Files changed or created in Etapa 2.4

Source and test files:

- `app/src/androidTest/java/org/openadsb/feeder/NativeBridgeTest.kt`
- `app/src/main/cpp/native_bridge.cpp`
- `app/src/main/cpp/native_receiver_session.cpp`
- `app/src/main/cpp/native_receiver_session.hpp`
- `app/src/main/java/org/openadsb/feeder/MainActivity.kt`
- `app/src/main/java/org/openadsb/feeder/NativeBridge.kt`
- `app/src/main/java/org/openadsb/feeder/ReceiverModels.kt`
- `app/src/main/java/org/openadsb/feeder/ReceiverService.kt`
- `core/include/openadsb/aircraft_tracker.hpp`
- `core/include/openadsb/receiver_pipeline.hpp`
- `core/src/aircraft_tracker.cpp`
- `core/src/receiver_pipeline.cpp`
- `tests/core/rtl_tcp_client_tests.cpp`
- `tests/core/station_location_tests.cpp`

Reports created:

- `ETAPA_2_4_REPORT.md`
- `ETAPA_2_4_COMPLETION_MATRIX.md`
- `ETAPA_2_4_BUILD_VERIFICATION.md`
- `ETAPA_2_4_ANDROID_RUNTIME_REPORT.md`
- `ETAPA_2_4_HARDWARE_VERIFICATION.md`
- `ETAPA_2_4_SECURITY_LICENSE_AUDIT.md`
- `ETAPA_2_4_REMAINING_WORK.md`

The repository also contains pre-existing dirty changes from Etapas 2.0–2.3. They were preserved and are not attributed to Etapa 2.4 solely because they appear in the overall `git status`.
