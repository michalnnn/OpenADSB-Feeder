# Etapa 1.6 – matice dokončení

| Požadavek | Stav | Evidence / zbývající práce |
|---|---|---|
| Zachovat větev `develop` a dosavadní změny | **IMPLEMENTED** | Větev zůstala `develop`; žádné reset/clean/restore/commit/push nebyly provedeny. |
| Audit Android Gradle, SDK, NDK, CMake, ABI | **IMPLEMENTED** / **BLOCKED** | AGP 8.7.3, Kotlin 2.0.21, Gradle 8.9, JDK 17, SDK 35, NDK 27.0.12077973 a CMake 3.22.1 zdrojově ověřeny; lokální toolchain chybí. APK ABI nelze zjistit. |
| Android debug APK | **NOT RUN** | Gradle/JDK/Android SDK nejsou dostupné. APK nevzniklo. |
| Android JNI/NDK build | **NOT RUN** | NDK a Android CMake 3.22.1 nejsou dostupné. |
| JNI symbol names a typy parametrů | **IMPLEMENTED** | Statická kontrola odpovídá Kotlin `object` instance metodám (`jobject`) a symbolům; runtime JNI test nebyl proveden. |
| Volání stejného shared C++ core | **IMPLEMENTED** | Android CMake přidává workspace `core` a linkuje `openadsb_native` na `openadsb_core`. Android kompilace zatím neověřena. |
| Bezpečný error path při chybě JNI | **IMPLEMENTED** | Repository mapuje `LinkageError`/`RuntimeException` na save error a neukládá řádek. |
| Regresní instrumentation test chyby JNI | **IMPLEMENTED** | Test source injektuje `UnsatisfiedLinkError`; **NOT RUN** bez Android SDK/runneru. |
| Platné/neplatné JNI souřadnice a smoke test | **IMPLEMENTED** | Existující `NativeBridgeTest`; **NOT RUN**. |
| Station repository persistence/invalid input testy | **IMPLEMENTED** | Instrumentation source existuje; **NOT RUN**. |
| JVM unit testy | **NOT RUN** | `app/src/test` neexistuje. CI spouští `testDebugUnitTest`, ale zde nebylo možné ověřit Gradle výsledek. |
| Android lint | **NOT RUN** | CI spouští `lintDebug`; lokálně Gradle/SDK chybí. |
| Instrumentation APK kompilace v CI | **IMPLEMENTED** | Přidán `:app:assembleDebugAndroidTest`; workflow běh nebyl spuštěn. |
| Instrumentation runtime | **BLOCKED** / **NOT RUN** | ADB, zařízení a emulátor nejsou dostupné; workflow záměrně nespouští `connectedDebugAndroidTest`. |
| Gradle Wrapper | **BLOCKED** | `gradlew.bat` ani wrapper JAR/properties nejsou přítomné a není dostupný Gradle 8.9 k vytvoření wrapperu. CI dál používá setup-gradle action s Gradle 8.9. |
| Windows C++ core build | **BUILD VERIFIED** | MSVC Release x64 `ALL_BUILD`, exit 0. |
| Windows CTest + skutečný IQ fixture | **TESTED** | 1/1 CTest prošel; replay: 11 bloků, 356868 vzorků, 728 preamble kandidátů, 207 rámců, 142 valid DF17, 142 decoded, 1 aircraft. |
| GitHub Actions výsledek | **NOT RUN** | Workflow změněn, ale remote běh nebyl vyvolán. Předpokladem SDK instalace zůstává funkční `sdkmanager` a spravovaný stav licencí; workflow je automaticky nepřijímá. |
| `DEVICE VERIFIED` | **NOT RUN** | Žádné Android zařízení/emulátor. |
| `HARDWARE VERIFIED` | **NOT RUN** | SDR/USB backend ani hardware příjem nejsou implementované/ověřené. |
| MIT a fixture BSD-3-Clause licence | **IMPLEMENTED** | License soubory a notice zachovány; žádná nová knihovna nebyla přidána. |

## Celkový stav

Etapa 1.6 je **částečně dokončena**. Windows C++ core je sestaven a otestován, Android/JNI integrace prošla statickým review a CI dostalo chybějící build/test tasky. APK, Android NDK build a Android runtime zůstávají **NOT RUN** kvůli chybějícímu toolchainu a zařízení.
