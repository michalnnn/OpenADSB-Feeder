# Etapa 1.6 – nezávislý audit reportů a pracovního stromu

## Souhrn

- **PASS** – reporty správně rozlišují Windows host build/test od neprovedeného Android build/runtime ověření.
- **PASS** – JNI receiver signatury a Android CMake link na společný `openadsb_core` odpovídají aktuálním zdrojům.
- **PASS** – workflow automaticky nepřijímá Android SDK licence a zachovává diagnostiku při nedostupnosti nástrojů/licencí.
- **PASS** – MIT licence se nezměnila; BSD-3-Clause notice a fixture mají shodnou referenční SHA-256.
- **WARNING** – v build adresáři zůstal starší `LastTestsFailed.log`, který ukazuje selhání z 10:23, zatímco novější `LastTest.log` z 10:59 dokládá úspěch.
- **WARNING** – samostatný dlouhodobý build console log není v workspace uložen. Úspěšný CTest log, CMake/MSBuild state a binární artefakty jsou přítomny; návratový kód `ALL_BUILD` pochází z provedení zaznamenaného v pracovním běhu.
- **NOT VERIFIED** – skutečná Android kompilace, APK/JNI ABI obsah, Gradle test/lint běh, Android instrumentation běh, zařízení a SDR hardware.
- **PASS** – nebyl nalezen žádný obsahový nesoulad reportů se zdrojovou konfigurací.
- **FAIL** – žádné zjištěné selhání auditu.

## 1. Report versus Git diff a stav stromu

**PASS** – aktuální větev je `develop`. Pracovní strom zůstává rozsáhle necommitnutý. Report správně uvádí, že změny z předchozích etap zůstaly zachované a že Etapa 1.6 upravila zejména Android workflow, JNI receiver, repository/test a stavové dokumenty.

Odpovídající změny jsou přítomné:

- tracked diff `.github/workflows/android.yml` obsahuje Gradle test/lint tasky a kompilaci instrumentation APK;
- tracked diff `native_bridge.cpp` změnil receiver `jclass` na `jobject` a obsahuje station validator;
- `StationLocationRepository.kt` a `StationLocationRepositoryTest.kt` jsou v `git status` netrackované a jejich současný obsah odpovídá popsanému validator injection, chybovému ošetření a regresnímu testu;
- `README.md`, `docs/PLATFORM_SUPPORT.md` jsou změněné; `BUILDING.md` je netrackovaný soubor.

**WARNING** – `git diff --stat` nezahrnuje netrackované soubory. Proto z čistého Git diffu nelze rekonstruovat jejich původní obsah ani nezávisle ověřit, že dva Android soubory existovaly již na začátku Etapy 1.6. Report tuto limitaci výslovně uvádí. Jejich aktuální obsah ani ostatní změny nebyly upraveny během tohoto auditu.

## 2. Windows `ALL_BUILD` a CTest důkazy

**PASS** – existuje `build-windows/x64/Release/ALL_BUILD/ALL_BUILD.tlog/ALL_BUILD.lastbuildstate`, aktualizovaný 2026-12-30 10:59:38, a oba očekávané Release artefakty:

- `openadsb_core.lib` – 1,086,618 bajtů;
- `openadsb_core_tests.exe` – 132,096 bajtů.

**PASS** – `build-windows/Testing/Temporary/LastTest.log` z 2026-12-30 10:59:38 obsahuje `Test Passed`, `All core tests passed` a 1/1 test. Obsahuje i skutečný projektový fixture replay:

```text
accepted_iq_blocks=11 processed_iq_samples=356868 preamble_candidates=728 candidate_frames=207 crc_valid_df17_frames=142 decoded_messages=142 unique_icao=1 tracked_aircraft=1
```

**WARNING** – `LastTestsFailed.log` stále obsahuje `1:openadsb_core_tests`, ale jeho čas je 10:23:57, před novějším úspěšným `LastTest.log` v 10:59:38. Jde o starší záznam, nikoli výsledek posledního běhu. Report uvádí úspěch; pro auditní stopu je vhodné tento zastaralý soubor při budoucím CTest běhu přepsat běžným testovacím procesem, nikoli ručně mazat.

## 3. Android build a test status

**PASS** – report správně označuje jako **NOT RUN** Android `assembleDebug`, `:app:externalNativeBuildDebug`, unit-test/lint tasky, `assembleDebugAndroidTest` a `connectedDebugAndroidTest`. V `app/` nebyl nalezen APK, AAR ani `libopenadsb_native.so` artefakt.

Workflow má nově nakonfigurované test/lint a instrumentation compile kroky; to je stav **IMPLEMENTED**, ne důkaz, že kroky už proběhly. Report tuto odlišnost uvádí. Instrumentační runtime krok workflow nespouští a report jej označuje jako **NOT RUN** kvůli absenci ADB/zařízení/emulátoru. `app/src/test` neexistuje; testovací zdroje jsou instrumentační.

## 4. JNI signatury

**PASS (source-level)** – Kotlin deklaruje metody jako instance metody uvnitř `object NativeBridge`, bez `@JvmStatic`. JNI druhý argument `jobject` je pro tyto instance odpovídající; názvy symbolů odpovídají `org.openadsb.feeder.NativeBridge.nativeSelfTest` a `nativeValidateStation`. Typy `Double`/`Boolean` odpovídají `jdouble`/`jboolean`, JNI bool vrací `JNI_TRUE` nebo `JNI_FALSE`.

JNI volá `openadsb::validate`; tato kontrola je statická. Kvůli chybějícímu NDK/JDK nebyl ověřen C++ překlad JNI souboru, skutečný Kotlin/JVM bytecode ani runtime `System.loadLibrary`. Report tuto hranici uvádí.

## 5. Android CMake a společný core

**PASS (source-level)** – relativní cesta z `app/src/main/cpp/CMakeLists.txt` se resolvuje na workspace `core`. CMake přidává tento adresář pomocí `add_subdirectory`, target `openadsb_native` linkuje na `openadsb_core` a `core/CMakeLists.txt` definuje sdílené zdroje station, DF17, CPR, tracker a IQ pipeline. Core deklaruje C++17 a `POSITION_INDEPENDENT_CODE ON`. Windows CMake target používá stejné `core` CMake zdroje.

**NOT VERIFIED** – Android NDK build neproběhl, takže CMake source wiring není důkazem, že se Android shared library úspěšně sestaví nebo že bude zabalena pro konkrétní ABI.

## 6. SDK licence a workflow

**PASS** – aktuální workflow nehledá ani nespouští `sdkmanager --licenses`, nepoužívá `yes`/pipe pro automatické potvrzení a výslovně hlásí neakceptované licence nebo chybu instalace. Instalaci požadovaných komponent provádí přes `sdkmanager` po kontrole SDK rootu a dostupnosti `sdkmanager`.

**WARNING / NOT VERIFIED** – workflow nebylo spuštěno na GitHub-hosted runneru. Zůstává externí předpoklad funkčního runner SDK command-line tools a akceptovaného licenčního stavu. Report tento předpoklad uvádí a nic netvrdí o skutečném CI běhu.

## 7. Licence

**PASS** – `git diff -- LICENSE` je prázdný; projektový MIT soubor se nezměnil. Fixture má aktuální SHA-256 `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094`, která odpovídá hash uvedenému v `tests/core/fixtures/NOTICE.md`. `BSD-3-Clause-LICENSE.txt` obsahuje podmínky redistribuce, omezení propagace jmény držitele/přispěvatelů i disclaimer. Notice a licenční text jsou přítomné.

Licenční kontrolní shell script je v repozitáři, ale nebyl spuštěn v tomto prostředí, protože `bash` není dostupný. Výše uvedené relevantní kontroly byly provedeny přímo přes PowerShell, Git a SHA-256.

## 8. Matice stavů

**PASS** – matice rozlišuje:

- **IMPLEMENTED** pro source-level JNI/CMake a CI konfiguraci;
- **BUILD VERIFIED** pro Windows Release x64 C++ core build, nikoli Android APK;
- **TESTED** pro Windows CTest fixture replay, nikoli Android tests;
- **DEVICE VERIFIED – NOT RUN** a **HARDWARE VERIFIED – NOT RUN**;
- **BLOCKED** pro chybějící Android toolchain a zařízení;
- **NOT RUN** pro Android buildy a testy.

Řádek kompilace instrumentation APK v CI nese **IMPLEMENTED**, protože workflow krok je zapsaný; text zároveň říká, že CI běh nebyl spuštěn. To není prezentováno jako `BUILD VERIFIED` ani `TESTED`.

## Závěr a doporučení

**Doporučení: Etapu 1.6 zatím neuzavírat jako plně dokončenou.** Reporty jsou v rozhodujících částech v souladu se zdroji a uloženými testovacími důkazy. Chybí však běh skutečného Android toolchainu: JDK 17, Gradle 8.9, SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 a Android CMake 3.22.1. Po jejich dostupnosti je nutné zaznamenat úspěch či konkrétní selhání `assembleDebug`, `:app:externalNativeBuildDebug`, `testDebugUnitTest`, `lintDebug` a `assembleDebugAndroidTest`, ověřit APK/ABI obsah a instrumentační testy spustit na zařízení nebo emulátoru.

Etapu lze považovat za dokončenou pouze v užším rozsahu statického auditu a Windows C++ ověření; Android/JNI část zůstává **NOT VERIFIED**.

## Scope auditu

Vytvořen byl pouze tento nový auditní soubor. Nebyly změněny zdrojové soubory, původní report, matice, licence, větev ani Git historie. Nebyl proveden commit ani push.
