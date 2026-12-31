# Etapa 2.3 – Android runtime integrace

## Audit a plán před změnami zdrojů

Audit pracovního stromu: branch develop, HEAD bdc2133. Necommitnuté změny Etap 2.0–2.2 zůstávají zachovány.

### Zjištěný stav

- ReceiverService je pouze nepřipojitelný placeholder Service. Nemá foreground notification, worker, JNI handle ani stavový kanál.
- NativeBridge načítá openadsb_native při inicializaci objektu a nabízí jen station validation a smoke test. JNI nemá receiver API ani ochranu pro chyby při vytvoření runtime session.
- native_bridge.cpp nevolá RtlTcpDevice ani ReceiverPipeline, přestože Android CMake target linkuje SDR adapter.
- RtlTcpClient je synchronní; připojení/identifikační hlavička má timeout a IQ read je omezen na 64 KiB. RtlTcpDevice používá read timeout 100 ms, blokuje pouze worker volající readSamples a umí requestStop.
- ReceiverPipeline je single-owner/serialized API. Jeho demodulatorStatistics a aircraftSnapshot jsou zdrojem dekodérových statistik. Celé IQ bloky nesmí být kopírovány přes JNI.
- MainActivity má pouze lokální DEMO toggle. UI výslovně neoznačuje demo jako živý příjem.
- Manifest deklaruje obecné FOREGROUND_SERVICE, ale služba nemá typ, notification channel ani INTERNET permission. Pro Android 14+ je při target SDK 35 nutný deklarovaný FGS typ a odpovídající permission.

### Plán implementace

1. Přidat JNI nezávislou C++ receiver-session registry s monotónními opaque handle tokeny. Session worker bude vlastnit RtlTcpDevice i ReceiverPipeline, zpracovávat omezené IQ bloky, udržovat skutečné počty a reconnectovat s backoffem. Žádné IQ bloky nepůjdou do Kotlinu.
2. Přidat JNI create/configure/start/stop/destroy/snapshot/error wrappery. Neplatné handle odmítnout; zachytit všechny C++ výjimky uvnitř JNI; zabránit use-after-free přes mutexovaný registry/shared ownership.
3. Rozšířit ReceiverService o foreground notification, StateFlow stavu a IO worker. Explicitní STOP musí zrušit čtení, uklidit session a zastavit foreground service. Chybný server zůstane jako viditelná reconnect/error diagnostika, nikoli LIVE.
4. Přidat Android síťové/FGS deklarace pro explicitní externí rtl_tcp TCP připojení, localhost jako výchozí adresu a Compose skutečný receiver panel vedle nezměněného DEMO panelu. LIVE/RECEIVING zobrazit jen při nedávno přijatých IQ datech.
5. Přidat host C++ loopback regresní testy handle/config/start-stop/cancel/disconnect/reconnect a Android instrumentation zdrojové testy JNI. Poté spustit dostupný Windows Release/CTest, fixture replay, Android NDK all-target/JNI, license check a diff check. APK/device/HW výsledky uvést jen při skutečném spuštění.

Foreground service typ connectedDevice odpovídá službě komunikující s externím zařízením přes síť; Android dokumentace požaduje typ a jeho specifické permission pro target SDK 34+. Notification permission POST_NOTIFICATIONS bude požádána před startem, aby uživatel měl viditelný stav. Přímé USB, vlastní server, GPL/proprietární SDK a falešná data nejsou součástí tohoto plánu.

## Provedení a aktuální runtime stav

### IMPLEMENTED

- Přidána JNI nezávislá `ReceiverSessionRegistry` s monotónními opaque handle tokeny. Session vlastní `RtlTcpDevice` a `ReceiverPipeline`; worker předává do core maximálně 4096 komplexních vzorků na čtení.
- JNI implementuje create/configure/start/stop/destroy/snapshot/error. JNI metody zachytí C++ výjimky a snapshot je pevné pole deseti hodnot; žádný IQ buffer nepřechází přes JNI.
- `ReceiverService` spouští síťovou práci na `Dispatchers.IO`, publikuje `StateFlow`, sériově řídí lifecycle/native mutex a má stop/destroy cleanup. Session reconnectuje na straně C++.
- Dashboard zobrazuje externí rtl_tcp endpoint, skutečné čítače a diagnostiku. Default je `127.0.0.1:1234`; demo zůstává oddělené. LIVE závisí na skutečném streamu, spojení, přijatých vzorcích a čerstvosti do 2 sekund.
- Přidán Android JNI instrumentation test source. Není spuštěný.
- Při nezískatelném JNI snapshotu UI přejde do ERROR, aby neuchovalo předchozí live stav.

### BUILD VERIFIED / TESTED

- Windows Release CMake build: exit 0. Windows CTest: exit 0, 3/3 testy; fixture replay 356868 samples, 728 preamble kandidátů, 207 rámců, 142 CRC-valid DF17, 142 decoded zpráv, 1 aircraft.
- Android NDK configure pro `arm64-v8a`, API 26 a all-target build: exit 0. `openadsb_native` target: exit 0.
- `llvm-nm` potvrdil exporty všech devíti JNI metod.
- Gradle 8.9 `assembleDebug`: exit 0; `compileDebugKotlin` a native CMake build proběhly pro čtyři ABI. APK ověřeno na cestě `app/build/outputs/apk/debug/app-debug.apk`.
- `compileDebugAndroidTestKotlin` a `:app:externalNativeBuildDebug`: exit 0; test zdroj i explicitní native task se přeložily.
- Finální `lintDebug`: exit 0, 6 warningů a 0 errors. Odstraněny dvě lintem doložené redundantní podmínky SDK_INT pro API O (minSdk je 26); závislosti ani licence se nezměnily.
- `scripts/check-licenses.sh`: exit 0. `git diff --check`: exit 0.
- Přidán a spuštěn loopback test pro STOP během reconnect backoffu; celý `openadsb_rtl_tcp_tests` zůstal zelený.
- Přesné příkazy a plné výsledky viz [ETAPA_2_3_BUILD_VERIFICATION.md](ETAPA_2_3_BUILD_VERIFICATION.md).

### NOT RUN / BLOCKED

- Android JVM unit testy: Gradle task exit 0, ale `NO-SOURCE`; žádný JVM unit test nebyl proveden.
- `connectedDebugAndroidTest`, instalace/spuštění APK, Android device runtime a notification permission dialog: NOT RUN, ADB nevrátil zařízení.
- FGS start/stop, opakovaný UI Start/Stop, server disconnect UI a skutečný rtl_tcp server na Androidu: NOT RUN.
- Fyzický SDR na Androidu: NOT RUN.
- Linux, macOS a Qt build: NOT RUN.

Gradle 8.9 je instalován v `C:\Gradle\gradle-8.9`; projektový wrapper chybí. Build proběhl bez instalace nástrojů a bez přijímání SDK licencí.

### Bezpečnostní životní cyklus

Kotlin chrání native handle mutexem a synchronizuje start/stop přes lifecycle mutex. Běžný STOP zruší monitor, zavolá native stop/destroy na IO a odstraní foreground notification. Worker nereportuje LIVE pouze podle TCP connected stavu. Hard kill procesu/OS zůstává závislý na běžném ukončení Android procesu; zařízení runtime nebyl k dispozici.
