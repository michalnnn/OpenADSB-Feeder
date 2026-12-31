# Etapa 2.4 Android Runtime Report

## Runtime target

- Existing AVD: `Medium_Phone_API_37.0`, Android 17 / API 37, x86_64 emulator.
- ADB device: `emulator-5554`, state `device`.
- This is an emulator, not a physical phone.

## Results

- APK install: `adb install -r app/build/outputs/apk/debug/app-debug.apk` — exit 0.
- Activity start: `adb shell am start -n org.openadsb.feeder/.MainActivity` — exit 0.
- Dashboard appeared and showed separate `DEMO MODE` and `External RTL-TCP receiver` sections.
- Android 13+ notification permission prompt appeared on Start. After tapping Allow on the final installed APK, `dumpsys package org.openadsb.feeder` showed `android.permission.POST_NOTIFICATIONS: granted=true`.
- Start created a foreground service. `dumpsys activity services org.openadsb.feeder` showed `isForeground=true`, notification ID 4109 and `types=0x00000010` (connectedDevice).
- No rtl_tcp server was listening at `127.0.0.1:1234`. The UI showed `Reconnecting` and `rtl_tcp connection failed`. IQ block/sample counters remained zero. No LIVE status appeared.
- Stop returned the screen to `Stopped`; the service no longer appeared as foreground. The Activity may retain its bound service connection, so this is not a claim that the entire app process was killed.
- Start/Stop was repeated across three emulator cycles. No app fatal exception appeared in the sampled logcat checks.
- Aircraft screen showed `No aircraft records are currently tracked by the receiver pipeline.`
- Map screen showed `MAP PROVIDER NOT CONFIGURED` and `No valid aircraft positions are currently available.`
- Android instrumentation report: 8 tests, 8 passed, 0 failures.

## Instrumented test cases

1. `receiverSessionRejectsInvalidHandlesAndCleansUpRepeatedly`
2. `aircraftRowsAreBoundedAndEmptyBeforeIqArrives`
3. `nativeCoreLocationLinkSelfTestReturnsMarker`
4. `aircraftParserShowsOnlyValidDecodedCoordinates`
5. `nativeCoreValidatesStationCoordinates`
6. `manualStationPersistsAndLoadsAsUserVerified`
7. `nativeCoreLinkFailureReturnsAnErrorWithoutSaving`
8. `manualSaveRequiresExplicitConfirmationAndValidCoordinates`

## Limits

No external rtl_tcp process was connected. The emulator's `127.0.0.1` is the emulator itself; a host-side server would need an explicitly configured reachable endpoint. No live IQ, CRC-valid messages or aircraft were observed in the Android UI. A physical phone and SDR were not tested.

During the emulator's initial cold run, System UI briefly displayed “System UI isn't responding.” It recovered after Wait. Later APK install, launch, permission, service and screen checks completed. This transient emulator issue is noted; it is not reported as an app crash.
