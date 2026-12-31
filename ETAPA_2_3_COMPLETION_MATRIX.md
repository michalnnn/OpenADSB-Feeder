# Etapa 2.3 – completion matrix

| ID | Požadavek | Stav | Konkrétní důkaz |
|---|---|---|---|
| RCV-01 | JNI opaque handle a odmítnutí neplatných handle | IMPLEMENTED | `native_receiver_session.cpp` používá monotónní tokeny; JNI vrací failure/null pro neplatné tokeny. |
| RCV-02 | Session používá stávající SDR a ADS-B core | IMPLEMENTED | Session vlastní `RtlTcpDevice` a `ReceiverPipeline`; app CMake linkuje `openadsb_rtl_tcp_device` a `openadsb_core`. |
| RCV-03 | IQ zpracování zůstává bounded a bez přenosu bufferů do UI | IMPLEMENTED | Worker čte maximálně 4096 komplexních vzorků na iteraci; JNI vrací pevný snapshot 10 hodnot. |
| RCV-04 | Kotlin/JNI jména a symboly | BUILD VERIFIED | Gradle `compileDebugKotlin` a `compileDebugAndroidTestKotlin` proběhly; NDK build vytvořil `.so` a `llvm-nm` ukázal devět exportů `NativeBridge`. |
| RCV-05 | Foreground service, StateFlow, start/stop/cleanup | IMPLEMENTED | `ReceiverService.kt` používá FGS, IO coroutine, lifecycle/native mutex a explicitní stop/destroy. Android runtime NOT RUN. |
| RCV-06 | Reconnect a skutečná diagnostika | TESTED | C++ worker nastavuje Connecting/Streaming/Reconnecting/Error a čítače z `ReceiverPipeline`; loopback reconnect i STOP během reconnect backoffu prošly v CTest. |
| RCV-07 | UI skutečného receiveru a samostatný DEMO | IMPLEMENTED | Dashboard zobrazuje RTL-TCP host/port, stav/chybu a skutečné čítače, demo zůstává oddělené. |
| RCV-08 | Ochrana před falešným LIVE | IMPLEMENTED | `hasFreshIq` vyžaduje streaming, spojení, přijaté vzorky a stáří do 2 s. |
| RCV-09 | Windows Release C++ build | BUILD VERIFIED | CMake configure a Release build skončily exit 0. |
| RCV-10 | Windows CTest a fixture | TESTED | CTest exit 0, 3/3; fixture 356868 samples, 728 preambles, 207 candidates, 142 CRC-valid DF17, 142 decoded, 1 aircraft. |
| RCV-11 | Android NDK native all-target build | BUILD VERIFIED | CMake configure `arm64-v8a`/API 26 exit 0; all-target build exit 0 včetně JNI. |
| RCV-12 | Android JNI target | BUILD VERIFIED | `openadsb_native` target exit 0; devět symbolů ověřeno přes NDK `llvm-nm`. |
| RCV-13 | Android JNI instrumentation test source | BUILD VERIFIED | `compileDebugAndroidTestKotlin` exit 0; test zdroj se přeložil, běh na zařízení chybí. |
| RCV-14 | Android debug APK | BUILD VERIFIED | `assembleDebug` exit 0; APK obsahuje native `.so` pro arm64-v8a, armeabi-v7a, x86 a x86_64. |
| RCV-15 | Android JVM unit tests | NOT RUN | `testDebugUnitTest` exit 0, ale Gradle uvedl `NO-SOURCE`; žádný JVM unit test nebyl proveden. |
| RCV-16 | Android lint | TESTED | `lintDebug` exit 0; 6 warningů, 0 errors: 5 GradleDependency, 1 MissingApplicationIcon. |
| RCV-17 | Android zařízení ověření | NOT RUN | `adb devices -l` neukázal připojené zařízení; APK nebylo instalováno ani spuštěno. |
| RCV-18 | Fyzický RTL-SDR na Androidu | NOT RUN | Nebyl spuštěn Android runtime ani fyzický SDR test. |
| RCV-19 | MIT/BSD fixture licence | TESTED | `scripts/check-licenses.sh` exit 0; licence a notice nemají diff. |
| RCV-20 | Whitespace kontrola | TESTED | `git diff --check` exit 0. |
| RCV-21 | Linux/macOS/Qt build | NOT RUN | Lokální běh těchto platforem nebyl dostupný. |

## Celkové rozhodnutí

Nativní session, Kotlin zdroje a APK jsou sestavené; instrumentační test zdroj se přeložil. Etapa 2.3 není runtimeově dokončená: `connectedDebugAndroidTest`, instalace/spuštění APK, FGS/notification flow a receiver chování čekají na Android zařízení. Wrapper v projektu chybí, ale místní Gradle 8.9 build umožnil ověřit APK.
