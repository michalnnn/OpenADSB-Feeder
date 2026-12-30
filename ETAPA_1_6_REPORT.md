# OpenADSB Feeder – Etapa 1.6: Android build, JNI a multiplatformní core

## Stav

- **IMPLEMENTED** – zdrojové zapojení Android JNI do sdíleného C++ core je přítomné. Upravena kontrola JNI receiver parametru a bezpečné chybové vrácení při selhání volání nativního validátoru.
- **IMPLEMENTED** – regresní instrumentation test pro nedostupnou JNI knihovnu je přidaný. Testovací zdroj nebylo možné sestavit ani spustit bez Android toolchainu.
- **IMPLEMENTED** – Android CI nyní vedle APK/JNI buildu spouští Gradle unit-test a lint tasky a sestavuje APK instrumentačních testů. Remote CI nebylo spuštěno.
- **BUILD VERIFIED** – Windows Release x64 sdílený C++ core a testovací target sestaveny přes MSVC.
- **TESTED** – Windows CTest: 1/1 testovací program prošel a skutečně přehrál `modes1.bin` přes OpenADSB receiver pipeline.
- **NOT RUN** – Android APK, Android JNI/NDK build, Gradle test/lint tasky, Android instrumentation APK a testy na zařízení.
- **DEVICE VERIFIED** – **NOT RUN**.
- **HARDWARE VERIFIED** – **NOT RUN**.
- **BLOCKED** – lokální Android build blokuje chybějící JDK 17, Gradle 8.9, Android SDK, Android NDK, Android CMake a ADB. Nebyly instalovány nástroje ani přijaty licence.

Etapa je **částečně dokončena**: statická kontrola Android/JNI integrace a Windows C++ ověření jsou hotové, ale požadovaný Android build a runtime testy nemohly proběhnout.

## Převzetí pracovního stromu

- Větev při převzetí i na konci: `develop`.
- Pracovní strom již obsahoval velké množství necommitnutých změn z etap 0–1.5. Všechny zůstaly zachovány; nebyl použit `reset`, `clean`, `checkout`, `restore` ani změna větve.
- Tracked soubory `app/src/main/cpp/native_bridge.cpp`, Android Gradle konfigurace, `app/src/main/cpp/CMakeLists.txt` a `.github/workflows/android.yml` obsahují změny z dřívějších etap. Etapa 1.6 upravila JNI receiver parametry a přidala Android kontrolní tasky do workflow.
- `StationLocationRepository.kt` a `StationLocationRepositoryTest.kt` jsou netrackované soubory, které už v pracovním stromu existovaly při zahájení Etapy 1.6. Git proto neukazuje jejich původní diff proti projektu. V rámci Etapy 1.6 byl do repository doplněn injektovatelný validator, chybové ošetření a do testu regresní případ.
- Ostatní zdrojové soubory a dokumenty z předchozích etap nebyly v této etapě resetovány ani mazány.

## Inventář nástrojů

| Nástroj / komponenta | Zjištění |
|---|---|
| JDK 17 / `java` / `javac` | `Get-Command java,javac` je nenalezl; `JAVA_HOME` není nastaven. |
| Gradle 8.9 | příkaz `gradle` nenalezen; Gradle 8.9 wrapper cache nebyla přítomna. |
| Gradle Wrapper | `gradlew.bat`, `gradle/wrapper/gradle-wrapper.jar` a `gradle-wrapper.properties` neexistují. |
| Android Studio / SDK | standardní cesty `C:\Program Files\Android\Android Studio`, `C:\Users\uzivatel\AppData\Local\Programs\Android Studio` a `%LOCALAPPDATA%\Android\Sdk` nebyly nalezeny; `ANDROID_HOME` a `ANDROID_SDK_ROOT` nejsou nastaveny. |
| SDK Platform 35 / Build Tools 34.0.0 | nebyly lokálně dostupné. |
| Android NDK 27.0.12077973 | nebyl lokálně dostupný. |
| Android CMake 3.22.1 | nebyl lokálně dostupný. Hostitelský Visual Studio CMake je 4.3.1-msvc1; nejde o připnutou Android SDK komponentu. |
| ADB / zařízení / emulátor | `adb` nenalezen; počet zařízení proto nelze zjistit. |
| Hostitelský C++ toolchain | Visual Studio 18 2026, MSVC 19.52.37032, MSBuild 18.13.2, Windows SDK 10.0.26100.0, CMake/CTest 4.3.1-msvc1. Git 2.56.1.windows.2. |

Konfigurace Androidu požaduje AGP 8.7.3, Kotlin 2.0.21, Gradle 8.9, JDK 17, compile/target SDK 35, min SDK 26, NDK 27.0.12077973 a Android CMake 3.22.1. Java i Kotlin bytecode cíle jsou nastavené na 17. Projekt nemá explicitní `abiFilters`; obsah APK pro konkrétní ABI nelze potvrdit bez sestaveného artefaktu.

## JNI a společný core

Statickou kontrolou zdrojů bylo ověřeno:

1. `NativeBridge` je Kotlin `object` a jeho `external` metody jsou instance metody. JNI druhý parametr je proto `jobject`; deklarace v `native_bridge.cpp` tomu odpovídají.
2. Názvy exported JNI symbolů odpovídají balíčku `org.openadsb.feeder.NativeBridge` a metodám `nativeSelfTest` a `nativeValidateStation`.
3. JNI mapuje Kotlin `Boolean` na `jboolean` a vrací `JNI_TRUE` / `JNI_FALSE`. Validaci staničních souřadnic deleguje na `openadsb::validate`.
4. `app/src/main/cpp/CMakeLists.txt` přidává workspace `core` adresář a linkuje `openadsb_native` na target `openadsb_core`. Core CMake definuje stejné C++ zdroje, které používá Windows host build, včetně station validation, DF17, CPR, trackeru a IQ pipeline. Na Androidu je target C++17 a core je PIC.
5. NDK konfigurace v Gradle připíná NDK 27.0.12077973; Android CMake cestu připíná na 3.22.1.

To dokládá **source-level** použití stejného core, nikoli úspěšný Android cross-build ani JNI runtime. Android ABI balení, načtení `libopenadsb_native.so` a volání JNI nebylo možné v této etapě spustit.

### Ošetření chyby JNI

`StationLocationRepository` obaluje volání shared-core validátoru. Při `LinkageError` (například `UnsatisfiedLinkError` nebo chyba inicializace knihovny) vrátí uživatelsky čitelný `StationSaveResult` a stanici neuloží; při `RuntimeException` vrací chybový výsledek také. Regresní test záměrně injektuje `UnsatisfiedLinkError` a ověřuje, že databáze zůstane bez stanice.

Test je přítomný ve zdroji, ale **NOT RUN**, protože používá Android `InstrumentationRegistry` a lokálně není SDK ani zařízení/emulátor. Existující `NativeBridgeTest` dále pokrývá marker JNI smoke testu a platné/neplatné souřadnice, ale jeho provedení nebylo možné.

## CI

Android workflow zachovává JDK 17, Gradle 8.9, explicitní SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 a CMake 3.22.1. Kontroluje dostupnost `sdkmanager`, SDK root a nainstalované cesty. Nevolá `sdkmanager --licenses`, nepřijímá licence a při chybě instalace vypíše diagnostiku. Pro úspěch na GitHub runneru je stále nutné, aby runner poskytl funkční Android command-line tools a potřebné licence už byly přijaty podle zásad správce; to v této etapě nebylo ověřeno remote během.

Přidal jsem tasky:

- `:app:testDebugUnitTest` a `:app:lintDebug`;
- `:app:assembleDebugAndroidTest` pro kompilaci instrumentation test APK.

Workflow záměrně nespouští `connectedDebugAndroidTest`, protože nepřipravuje emulátor. Android dependency nebyly přidány. Workflow změny jsou pouze staticky zkontrolovány; GitHub Actions běh nebyl vyvolán a přes `gh` není dostupný.

V projektu není složka `app/src/test`; současné automatické Android testy jsou instrumentační. Unit-test Gradle task je v CI přítomen, ale samotná existence tasku není důkazem počtu ani úspěchu unit testů.

## Skutečné příkazy a výsledky

### Windows C++ core

Použité příkazy (CMake/CTest přes Visual Studio instalaci):

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows --config Release --target ALL_BUILD
```

**PASS**, návratový kód `0`. MSBuild vytvořil/ověřil `openadsb_core.lib` a `openadsb_core_tests.exe`.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows -C Release --output-on-failure --verbose
```

**PASS**, návratový kód `0`, 1/1 testů. Běh vypsal:

```text
modes1.bin: accepted_iq_blocks=11 processed_iq_samples=356868 preamble_candidates=728 candidate_frames=207 crc_valid_df17_frames=142 decoded_messages=142 unique_icao=1 tracked_aircraft=1
All core tests passed
100% tests passed, 0 tests failed out of 1
```

Tento build je Windows x64 host build, nikoli Android NDK build.

### Android

- `Get-Command java,javac,gradle,adb,cmake,ctest,gh`: žádný z těchto příkazů nebyl v běžném PATH nalezen. Visual Studio CMake/CTest byly přesto použity výše jejich absolutní cestou.
- `JAVA_HOME`, `ANDROID_HOME`, `ANDROID_SDK_ROOT`: nenastavené.
- Kontroly cest pro SDK Platform, NDK, SDK CMake a Gradle Wrapper vrátily `False`.
- `assembleDebug`, `:app:externalNativeBuildDebug`, `testDebugUnitTest`, `lintDebug`, `assembleDebugAndroidTest` a `connectedDebugAndroidTest`: **NOT RUN**; chybí Gradle, JDK a Android SDK. Pro connected test navíc není dostupné ADB/zařízení/emulátor.
- APK/JNI knihovna: žádný Android artefakt nevznikl; velikost APK a obsažené ABI **NOT RUN**.
- GitHub Actions: **NOT RUN**; nemám dostupný `gh` a nic nebylo posláno na GitHub.

### Statické kontroly

PowerShell kontroly JNI/CMake řetězců potvrdily receiver `jobject`, symbol names, sdílené `openadsb::validate`, add-subdirectory do workspace `core` a link targetu `openadsb_core`. Tyto kontroly nejsou náhradou za compiler ani runtime test.

## Licence a scope

- MIT soubor `LICENSE` nebyl v Etapě 1.6 změněn.
- BSD-3-Clause notice a plný licenční text k `modes1.bin` zůstaly zachovány.
- Nebyly přidány Gradle/Android/C++ knihovny, SDK ani GPL/proprietární komponenty.
- Nebyl vytvořen commit ani proveden push.

## Co blokuje první funkční alfa verzi

1. Instalace a verifikace JDK 17, Gradle 8.9 a připnutých Android SDK/NDK/CMake komponent (bez automatického přijímání licencí).
2. Úspěšný `assembleDebug` a `:app:externalNativeBuildDebug`, kontrola skutečného APK a ABI obsahu.
3. Android test run na emulátoru nebo fyzickém zařízení; včetně instrumentation testu JNI a station persistence.
4. Zařízení/USB permission/open/close/reconnect lifecycle a skutečný Android SDR backend.
5. Oddělené rozhodnutí a licenční audit SDR backendu. Současný dashboard a START/STOP zůstávají výslovně demo; není to receiver.
6. Žádné SDR/USB příjmové funkce nebyly implementovány ani vydávány za hotové.

### Doporučený další krok

Nejdřív spusťte Android workflow na runneru, kde jsou dostupné Android SDK command-line tools a požadovaná SDK license state je spravována explicitně. Pak získejte APK/JNI build, lint a kompilaci instrumentation APK. Následně připojte schválený emulátor/telefon a proveďte `connectedDebugAndroidTest`. Teprve po těchto výsledcích označte Android JNI jako **BUILD VERIFIED** nebo **DEVICE VERIFIED**.

## Soubory změněné v této etapě

- `.github/workflows/android.yml` – unit-test/lint tasky a kompilace instrumentation APK.
- `app/src/main/cpp/native_bridge.cpp` – Kotlin object instance metodám odpovídá `jobject` JNI receiver.
- `app/src/main/java/org/openadsb/feeder/StationLocationRepository.kt` – injektovatelná core validace a bezpečný výsledek při chybě JNI.
- `app/src/androidTest/java/org/openadsb/feeder/StationLocationRepositoryTest.kt` – regresní test native-link failure.
- `README.md`, `BUILDING.md`, `docs/PLATFORM_SUPPORT.md` – opraven aktuální stav ověření a CI scope.
- `ETAPA_1_6_REPORT.md`, `ETAPA_1_6_COMPLETION_MATRIX.md` – výsledky této etapy.

Nebyla měněna Gradle konfigurace/dependencies, `NativeBridge.kt`, Android CMake targety, USB architektura ani licence. Tyto soubory byly zkontrolovány a zůstávají v pracovním stromu podle stavu z předchozích etap.

## Dodatečné Android ověření – 2026-12-30

Tato část doplňuje a nahrazuje pouze dřívější Android stav `NOT RUN` / `BLOCKED`; výše uvedený text popisuje původní běh Etapy 1.6.

- **BUILD VERIFIED** – `assembleDebug` proběhl úspěšně s JDK 17.0.21.1, Gradle 8.9, AGP 8.7.3, SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 a CMake 3.22.1. CMake sestavil ABI `arm64-v8a`, `armeabi-v7a`, `x86` a `x86_64`.
- **TESTED** – `connectedDebugAndroidTest` dokončil 5/5 testů, bez selhání, chyb a přeskočených testů.
- **DEVICE VERIFIED** – instrumentační testy proběhly na lokálním AVD `sdk_gphone64_x86_64 - 17`; fyzické zařízení nebylo připojeno.
- **HARDWARE VERIFIED** – **NOT RUN**; SDR zařízení ani USB příjem nebyly testovány.
- **LINT** – `lintDebug` skončil úspěšně s 0 chybami a 6 upozorněními: pět doporučení novějších AndroidX verzí a chybějící ikona. Upozornění `DataExtractionRules` bylo odstraněno pravidly pro starší i Android 12+ verze.
- `android:allowBackup="false"` zůstalo zachováno. Nebyly instalovány SDK komponenty, přijaty licence, měněny závislosti ani licence projektu.
- Gradle při buildu vypsal neblokující upozornění, že jeho parser SDK XML podporuje do verze 3, zatímco nainstalovaný SDK metadata soubor používá verzi 4.

Výsledky jsou doloženy čerstvým XML test reportem v `app/build/outputs/androidTest-results/connected/debug/TEST-sdk_gphone64_x86_64 - 17-_app-.xml` a Lint reporty v `app/build/reports/lint-results-debug.*`.
