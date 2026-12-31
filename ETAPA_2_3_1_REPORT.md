# Etapa 2.3.1 – Android build and device verification

## Výsledek

- **BUILD VERIFIED** — Gradle 8.9 `assembleDebug` succeeded; Kotlin and JNI C++ compiled.
- **BUILD VERIFIED** — Android instrumentation test Kotlin source compiled; no test ran on device.
- **TESTED** — `lintDebug` exit 0 with 6 warnings and 0 errors.
- **NOT RUN** — JVM unit tests: task completed `NO-SOURCE`.
- **NOT RUN** — connected instrumentation tests, APK install/launch, notification prompt, foreground-service runtime, repeated UI start/stop, disconnect UI.
- **NOT RUN** — physical RTL-SDR verification.

## Prostředí (nalezené, bez instalací)

- Windows 11 x64.
- Eclipse Temurin JDK 17.0.21.1: `C:\Program Files\Eclipse Adoptium\jdk-17.0.21.10002-hotspot\bin\java.exe`. `JAVA_HOME` v procesu nebylo nastaveno; Gradle použil tento JDK jako Launcher JVM.
- Gradle 8.9: `C:\Gradle\gradle-8.9\bin\gradle.bat`.
- Android SDK: `C:\Users\uzivatel\AppData\Local\Android\Sdk`; `local.properties` odkazuje na tuto cestu. `ANDROID_HOME` a `ANDROID_SDK_ROOT` nebyly nastaveny.
- Android Platform 35 revision 2; Build Tools 34.0.0; NDK 27.0.12077973; Android CMake 3.22.1.
- ADB 1.0.41 / version 37.0.3-16887417. `adb devices -l` vypsalo jen hlavičku seznamu bez zařízení.
- AGP 8.7.3, Kotlin 2.0.21, compileSdk 35, minSdk 26, targetSdk 35.
- Projektový `gradlew.bat` a `gradle\wrapper\gradle-wrapper.jar` chybí. Build byl spuštěn přes už instalovaný Gradle; wrapper nebyl vytvořen.
- Android SDK obsahuje licenční soubory `android-sdk-license` a `android-sdk-preview-license`. Žádný příkaz k přijetí licencí nebyl spuštěn.

## Provedené buildy a kontroly

1. `& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon assembleDebug` — **exit 0**, `BUILD SUCCESSFUL`. Kotlin kompilace i nativní CMake target proběhly pro arm64-v8a, armeabi-v7a, x86 a x86_64.
2. `& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon testDebugUnitTest` — **exit 0**, ale `:app:testDebugUnitTest NO-SOURCE`; žádný JVM unit test nebyl proveden.
3. `& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon lintDebug` — **exit 0**.
4. `& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon :app:compileDebugAndroidTestKotlin :app:externalNativeBuildDebug` — **exit 0**.
5. Finální opakování `& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon assembleDebug testDebugUnitTest compileDebugAndroidTestKotlin lintDebug` — **exit 0**, `BUILD SUCCESSFUL`.
6. APK ZIP a `aapt dump badging` kontrola — APK obsahuje JNI `.so` pro všechny čtyři ABI; metadata hlásí compileSdk 35, minSdk 26 a targetSdk 35 a potvrzují FGS/network/notification permissions.

Při Gradle běhu se objevilo upozornění, že SDK processing tool rozpoznává Android SDK XML pouze do verze 3, ale narazil na verzi 4. Build přesto uspěl.

## APK

- Cesta: `C:\Users\uzivatel\Documents\OpenADSB-Feeder\app\build\outputs\apk\debug\app-debug.apk`
- Velikost po finálním sestavení: 11,985,427 bytes.
- JNI knihovny v APK:
  - `lib/arm64-v8a/libopenadsb_native.so`
  - `lib/armeabi-v7a/libopenadsb_native.so`
  - `lib/x86/libopenadsb_native.so`
  - `lib/x86_64/libopenadsb_native.so`

## Lint

Finální XML report: `app/build/reports/lint-results-debug.xml`.

- 6 warnings, 0 errors.
- 5 × `GradleDependency`: Compose BOM, activity-compose, lifecycle-runtime-ktx, AndroidX test runner a test ext JUnit. Závislosti nebyly bez compatibility/licence auditu změněny.
- 1 × `MissingApplicationIcon`: v `app/src/main/res` není existující artwork. Ikona nebyla vymyšlena ani warning potlačen.
- Dvě Etapou 2.3 zavedené redundantní podmínky SDK O byly odstraněny, protože `minSdk=26`. Finální opakovaný build a lint prošly.

## Zařízení a runtime

`adb devices -l` nemá připojené zařízení. Proto nebyl spuštěn `connectedDebugAndroidTest`, APK nebylo instalováno ani spuštěno, nebylo ověřeno Android 13+ oprávnění notifikací ani start/stop `connectedDevice` foreground service. Nebyl ověřen výpadek rtl_tcp v UI a nebyl připojen fyzický SDR. Samotné sestavení APK není device/runtime verifikace.

## Licence a Git

- `bash scripts/check-licenses.sh` z projektového pracovního adresáře: exit 0, `Project MIT license and BSD-3-Clause fixture notices verified.`
- Nebyly instalovány nástroje ani přijaty licence.
- MIT a BSD-3-Clause notice zůstaly zachované.
- Žádný commit ani push nebyl proveden.
- Pracovní větev zůstala `develop`, HEAD `bdc2133`; všechny dřívější změny zůstaly zachované.

## Změny této navazující etapy

- `app/src/main/java/org/openadsb/feeder/MainActivity.kt` — `minSdk=26` činí kontrolu API O redundantní; pro start FGS se vždy používá `startForegroundService`.
- `app/src/main/java/org/openadsb/feeder/ReceiverService.kt` — odstraněna redundantní kontrola, která API 26 notification channel přeskočila jen na verzích pod minSdk.
- Aktualizovány reporty `ETAPA_2_3_REPORT.md`, `ETAPA_2_3_COMPLETION_MATRIX.md`, `ETAPA_2_3_BUILD_VERIFICATION.md`, `ETAPA_2_3_ANDROID_RUNTIME_REPORT.md` a přidán tento report.

Etapa 2.3 zůstává runtimeově otevřená do připojení Android zařízení a ověření aplikace/service na něm.
