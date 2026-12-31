# Etapa 2.3 – Android runtime integrace sdíleného SDR receiveru

## Stav

- **IMPLEMENTED** — JNI session, Kotlin `ReceiverService`, UI panel a diagnostika pro externí `rtl_tcp`.
- **BUILD VERIFIED** — Windows Release C++ build, Android NDK native all-target build i debug APK.
- **TESTED** — Windows CTest 3/3 a Android lint task; Android unit test task má `NO-SOURCE`.
- **NOT RUN** — Android instrumentation runtime a runtime na telefonu.
- **NOT RUN** — Fyzický RTL-SDR test v Android aplikaci.

## Implementováno

Session vlastní `RtlTcpDevice` a stávající `ReceiverPipeline`. JNI nabízí create/configure/start/stop/destroy/snapshot/error přes monotónní opaque tokeny, ne raw pointery. C++ výjimky jsou zachyceny v JNI. Session čte omezené bloky po 4096 komplexních IQ vzorcích, převádí U8 IQ a do Kotlinu předává pouze stav a počty.

`ReceiverService` spouští JNI práci mimo main thread, publikuje `StateFlow`, řídí jeden handle a provádí stop/destroy. Při výpadku TCP session nativní worker reconnectuje s backoffem. Dashboard zobrazuje stav, chybu a čítače pipeline. `LIVE · IQ RECEIVED` vyžaduje stream, aktivní spojení, přijaté vzorky a stáří posledního vzorku nejvýše 2 sekundy. Demo ovládání zůstává samostatné a negeneruje data.

Výchozí TCP endpoint je `127.0.0.1:1234`; aplikace rtl_tcp server nespouští a nepovoluje přímé USB příjem. Manifest deklaruje síťová oprávnění a FGS typ `connectedDevice`; na Androidu 13+ aplikace před startem vyžádá oprávnění k notifikacím.

## Skutečné ověření

- Windows configure: exit 0.
- Windows Release build: exit 0.
- Windows CTest: exit 0, 3/3 testy prošly. Přidaný loopback regresní test ověřuje STOP během reconnect backoffu; celý `openadsb_rtl_tcp_tests` prošel.
- Fixture `dump1090-modes1.bin`: 356868 vzorků, 728 preamble kandidátů, 207 kandidátních rámců, 142 CRC-valid DF17, 142 dekódovaných zpráv a 1 sledované letadlo.
- Android NDK configure pro `arm64-v8a`, API 26: exit 0.
- Android NDK all-target build: exit 0, vznikla `libopenadsb_native.so`.
- Explicitní target `openadsb_native`: exit 0; Ninja uvedl `no work to do`.
- `llvm-nm` zobrazil exporty všech devíti `NativeBridge` JNI metod.
- Gradle 8.9 `assembleDebug`: exit 0; `compileDebugKotlin` proběhl a APK obsahuje JNI knihovnu pro čtyři ABI.
- `compileDebugAndroidTestKotlin` a `:app:externalNativeBuildDebug`: exit 0.
- `testDebugUnitTest`: exit 0, ale Gradle uvedl `NO-SOURCE`; žádný JVM unit test nebyl proveden.
- `lintDebug`: exit 0, 6 warningů, 0 errors.
- `scripts/check-licenses.sh`: exit 0; `git diff --check`: exit 0.

Přesné příkazy jsou v [ETAPA_2_3_BUILD_VERIFICATION.md](ETAPA_2_3_BUILD_VERIFICATION.md).

## Omezení

Gradle 8.9 je dostupný v `C:\Gradle\gradle-8.9`, ale wrapper v projektu chybí. APK a Kotlin kompilace jsou nyní ověřeny přes instalovaný Gradle. `testDebugUnitTest` neměl žádné zdrojové testy. `adb devices -l` neukázalo zařízení, proto nebyly provedeny instrumentation runtime testy, instalace/spuštění APK, FGS/notification flow, odpojený server ani fyzický hardware. Linux/macOS/Qt nebyly spuštěny.

## Změněné soubory Etapy 2.3

- `app/src/main/AndroidManifest.xml`
- `app/src/main/cpp/CMakeLists.txt`
- `app/src/main/cpp/native_bridge.cpp`
- `app/src/main/cpp/native_receiver_session.cpp`
- `app/src/main/cpp/native_receiver_session.hpp`
- `app/src/main/java/org/openadsb/feeder/MainActivity.kt`
- `app/src/main/java/org/openadsb/feeder/NativeBridge.kt`
- `app/src/main/java/org/openadsb/feeder/ReceiverModels.kt`
- `app/src/main/java/org/openadsb/feeder/ReceiverService.kt`
- `app/src/androidTest/java/org/openadsb/feeder/NativeBridgeTest.kt`
- `core/CMakeLists.txt`
- `core/include/openadsb/receiver_pipeline.hpp`
- `core/src/receiver_pipeline.cpp`
- `tests/core/rtl_tcp_client_tests.cpp`
- `ETAPA_2_3_ANDROID_RUNTIME_REPORT.md`
- `ETAPA_2_3_REPORT.md`
- `ETAPA_2_3_COMPLETION_MATRIX.md`
- `ETAPA_2_3_BUILD_VERIFICATION.md`
- `ETAPA_2_3_SECURITY_LICENSE_AUDIT.md`

Předchozí necommitnuté změny etap 2.0–2.2 zůstaly zachované. Neproběhl commit ani push.
