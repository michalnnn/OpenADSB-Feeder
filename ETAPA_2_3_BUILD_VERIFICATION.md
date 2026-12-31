# Etapa 2.3 – build verification

## Prostředí zjištěné bez instalace

- JDK: Eclipse Temurin `17.0.21.1`, executable `C:\Program Files\Eclipse Adoptium\jdk-17.0.21.10002-hotspot\bin\java.exe`. `JAVA_HOME` v procesu nebylo nastaveno; Gradle vybral tento JDK jako Launcher JVM.
- Gradle: `C:\Gradle\gradle-8.9\bin\gradle.bat`, verze 8.9. Projektový `gradlew.bat` ani `gradle\wrapper\gradle-wrapper.jar` neexistují.
- Android SDK: `C:\Users\uzivatel\AppData\Local\Android\Sdk`; Platform 35 revision 2 existuje. `local.properties` uvádí `sdk.dir` na tuto cestu; `ANDROID_HOME` a `ANDROID_SDK_ROOT` v procesu nejsou nastaveny.
- Build Tools 34.0.0 existují (`source.properties` 34.0.0); v SDK jsou navíc 36.0.0 a 38.0.0-rc2.
- Android NDK 27.0.12077973 a Android CMake 3.22.1 existují.
- ADB 1.0.41, version `37.0.3-16887417`; `adb devices -l` vypsalo pouze `List of devices attached`, bez zařízení.
- SDK license složka obsahuje `android-sdk-license` a `android-sdk-preview-license`. Jejich obsah nebyl změněn; žádná licence nebyla automaticky přijata.
- Gradle konfigurace: AGP 8.7.3, Kotlin 2.0.21, compileSdk 35, minSdk 26, targetSdk 35.

## Windows Release configure/build/CTest

Příkaz (exit codes z posledního opakování):

```powershell
$cmake='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ctest='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe'
& $cmake -S . -B build-windows-etapa-1-9 -DBUILD_TESTING=ON
& $cmake --build build-windows-etapa-1-9 --config Release --parallel 1
& $ctest --test-dir build-windows-etapa-1-9 -C Release --output-on-failure --verbose
```

Výsledky:

- Configure: **exit 0**.
- Release build: **exit 0**.
- CTest: **exit 0**, 3/3 testy passed (core, rtl_tcp/client/session tests, fixture probe).
- Fixture probe: `accepted_iq_blocks=11`, `processed_iq_samples=356868`, `preamble_candidates=728`, `candidate_frames=207`, `crc_valid_df17_frames=142`, `decoded_messages=142`, `tracked_aircraft=1`.
- Loopback C++ test binary uvádí `All rtl_tcp protocol/client tests passed`; zahrnuje native session handle/pipeline, odpojení/reconnect, stop během připojování a nově stop během reconnect backoffu.

## Android NDK CMake/all-target/JNI

Opravený příkaz předává cestu toolchainu a Ninja přes citované PowerShell argumenty:

```powershell
$cmake='C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\cmake.exe'
$ninja='C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\ninja.exe'
$toolchain='C:\Users\uzivatel\AppData\Local\Android\Sdk\ndk\27.0.12077973\build\cmake\android.toolchain.cmake'
$build='build-windows-etapa-1-9\android-native-etapa-2-3'
& $cmake -S app/src/main/cpp -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_shared
& $cmake --build $build --parallel 1
& $cmake --build $build --target openadsb_native --parallel 1
```

- Configure: **exit 0**.
- All targets: **exit 0**; native app shared library linked.
- Explicit `openadsb_native`: **exit 0**, on final repeat Ninja reported `no work to do`.
- `llvm-nm -D --defined-only build-windows-etapa-1-9/android-native-etapa-2-3/libopenadsb_native.so`: **exit 0**; listed `nativeSelfTest`, `nativeValidateStation`, `nativeCreateSession`, `nativeConfigureSession`, `nativeStartSession`, `nativeStopSession`, `nativeDestroySession`, `nativeGetSnapshot`, `nativeGetLastError`.

Předchozí pokus s nequoted `-D` hodnotami skončil exit 1, protože CMake dostalo doslovný `$toolchain` a `$ninja`. Opravený příkaz výše byl proveden a configure/build uspěly.

## Android Gradle APK, Kotlin, instrumentation-source compile a lint

Gradle byl spuštěn přímo z existující instalace 8.9; nebyl generován wrapper:

```powershell
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon assembleDebug
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon testDebugUnitTest
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon lintDebug
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon :app:compileDebugAndroidTestKotlin :app:externalNativeBuildDebug
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon assembleDebug testDebugUnitTest compileDebugAndroidTestKotlin lintDebug
```

Výsledky:

- První `assembleDebug`: **exit 0**, `BUILD SUCCESSFUL`, včetně `compileDebugKotlin` a CMake native build pro arm64-v8a, armeabi-v7a, x86 a x86_64.
- `testDebugUnitTest`: **exit 0**, Gradle task `NO-SOURCE`; nebyly nalezeny ani spuštěny JVM unit testy.
- `lintDebug`: **exit 0**, finální report má **6 warnings, 0 errors**.
- `compileDebugAndroidTestKotlin` + `externalNativeBuildDebug`: **exit 0**. Instrumentační zdroje se přeložily; testy se na zařízení nespustily.
- Finální opakování `assembleDebug testDebugUnitTest compileDebugAndroidTestKotlin lintDebug`: **exit 0**.
- Dvě Etapou 2.3 přidané redundantní podmínky pro Android O byly odstraněny (`minSdk=26`); počet lint warningů se změnil z 8 na 6. Nebyly změněny závislosti ani licence.
- Zbývajících 6 varování: 5 `GradleDependency` (Compose BOM, activity-compose, lifecycle-runtime-ktx, test runner, test ext JUnit) a 1 `MissingApplicationIcon`. V `app/src/main/res` nejsou artwork assets; žádná ikona nebyla vymyšlena. Závislosti nebyly upgradowány.
- Gradle během SDK modelu vypsal upozornění, že tool neumí XML SDK verze 4 (umí do 3); build přesto skončil úspěšně.

### Výstupní APK

- Cesta: `app/build/outputs/apk/debug/app-debug.apk`.
- Velikost: 11,985,427 bytes (po finálním sestavení).
- `aapt dump badging`: application `org.openadsb.feeder`, compile SDK 35, min SDK 26, target SDK 35.
- `aapt dump badging` also showed `FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_CONNECTED_DEVICE`, `INTERNET`, `CHANGE_NETWORK_STATE` and `POST_NOTIFICATIONS` permissions.
- ZIP kontrola potvrdila `libopenadsb_native.so` pro `arm64-v8a`, `armeabi-v7a`, `x86` a `x86_64`.
- APK je debug/debuggable build; nebylo instalováno na zařízení.

## Licence, diff a neprovedené kontroly

- `bash scripts/check-licenses.sh` z projektového pracovního adresáře: **exit 0**, výstup `Project MIT license and BSD-3-Clause fixture notices verified.`
- `git diff --check`: **exit 0**. Git vypsal pouze upozornění na LF→CRLF při budoucím Git zápisu, bez whitespace chyb.
- Android `connectedDebugAndroidTest`, instalace/spuštění aplikace, notification permission dialog, FGS start/stop, opakovaný Start/Stop a server disconnect UI: **NOT RUN** — `adb devices -l` neukázalo telefon ani emulator.
- Android FGS runtime, skutečný rtl_tcp endpoint a fyzický SDR: **NOT RUN**.
- Linux/macOS/Qt: **NOT RUN**.

Žádný build nevyžadoval automatické přijímání SDK licencí; žádné licence nebyly přijaty.
