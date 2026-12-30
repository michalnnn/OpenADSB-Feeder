# Etapa 1.1 — Build, validation and real data report

## Stav

| Oblast | Stav | Výsledek |
|---|---|---|
| DF17 dekodér | IMPLEMENTED | Opraveno chybné použití Q-bit vzorce při nastaveném M bitu. |
| CPR a tracker | IMPLEMENTED | Airborne globální CPR, časové omezení páru a omezený tracker jsou v kódu; jejich testy zde nešlo spustit. |
| IQ pipeline | IMPLEMENTED | Streaming unsigned 8-bit I/Q cesta, kontrola CRC, zpracování navazujících bloků a reset při mezeře jsou v kódu. |
| Referenční testy | IMPLEMENTED / NOT RUN | Zdrojové testy používají publikované DF17/CPR příklady a nově také veřejný IQ záznam. C++ testovací binárka nebyla sestavena ani spuštěna. |
| C++ core build | NOT RUN | Chybí CMake i C++ kompilátor. |
| Qt desktop build | NOT RUN | Chybí Qt 6, CMake i C++ kompilátor. |
| Android build a JNI | NOT RUN | Chybí JDK, Android SDK, Gradle i Gradle Wrapper. |
| Android instrumentační testy | NOT RUN | ADB, zařízení a emulátor nejsou dostupné. |
| SDR hardware | NOT IMPLEMENTED / NOT VERIFIED | V projektu není skutečný SDR backend; nebyl předstírán příjem z hardwaru. |

## Co se změnilo

- `core/src/modes.cpp`: dekodér altitude pole nově aplikuje 25ft Q-bit vzorec pouze při `M=0` a `Q=1`. Při nastaveném M bitu se metrické kódování nevydává jako výška ve stopách.
- `tests/core/station_location_tests.cpp`: přidán regresní DF17 případ s M bitem a doplněn replay veřejného IQ fixture po 64KiB blocích. Test požaduje dokumentovanou délku záznamu, přijaté IQ bloky, alespoň jeden CRC-valid DF17 rámec a alespoň jedno sledované letadlo.
- `core/CMakeLists.txt`: testovací target dostává cestu k fixture v `tests/core/fixtures`.
- `app/build.gradle.kts`: NDK je připnuté na `27.0.12077973`, což odpovídá komponentě instalované Android CI; Gradle tak nebude vybírat jinou lokálně přítomnou verzi.
- `tests/core/README.md`: popisuje oddělené syntetické IQ vektory, veřejný reálný záznam a stav, že C++ test zatím neběžel.
- `tests/core/fixtures/dump1090-modes1.bin`: schválený veřejný IQ záznam z `antirez/dump1090/testfiles/modes1.bin`.
- `tests/core/fixtures/BSD-3-Clause-LICENSE.txt` a `tests/core/fixtures/NOTICE.md`: zachovávají třetí straně příslušnou BSD-3-Clause licenci a její podmínky. Toto upozornění platí pouze pro fixture; projektová MIT licence zůstává beze změny.
- `app/src/main/java/org/openadsb/feeder/MainActivity.kt`: dashboard nyní přesněji uvádí, že část DF17 dekodéru a trackeru existuje ve společném jádře, ale Android k nim ještě nepřipojuje vstup přijímače.

## IQ fixture a licence

Fixture je unsigned 8-bit interleaved I/Q, 713 736 bajtů; test zachovává bloky sudé délky. SHA-256:

```text
3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094
```

Upstream README uvádí záznam jako testovací soubor a původní repozitář poskytuje BSD-3-Clause licenci. Její text je uložen vedle fixture. Zdroj: [antirez/dump1090 README](https://github.com/antirez/dump1090/blob/master/README), [upstream LICENSE](https://github.com/antirez/dump1090/blob/master/LICENSE). Fixture lze použít k reprodukovatelnému testu; přidaný C++ test ale nebyl spuštěn. Předběžný skript, který zrcadlil základní slicer a CRC logiku, našel ve fixture 142 kandidátů DF17 s platným CRC. To je pouze diagnostický výsledek skriptu, nikoli výsledek projektu ani ověřený C++ test.

Nezávislé ručně zapsané reference zůstávají v testu: callsign a DF17 vektor z [The 1090 MHz Riddle](https://mode-s.org/1090mhz/content/ads-b/2-identification.html) a airborne CPR dvojice/pozice z [ADS-B Decoding Guide](https://raw.githubusercontent.com/lyusupov/ADSB-Out/master/documents/adsb-decode-guide.pdf). Jejich assertions jsou přítomné, ale nebyly zde provedeny.

## Audit kódu a omezení

- IQ cesta v současnosti předpokládá přesně 2 MS/s, unsigned 8-bit I/Q nebo již normalizované komplexní vzorky. Udržuje neúplný konec rámce mezi navazujícími bloky, zahazuje buffer při mezeře v sample indexu a odmítá nečíselné vzorky či přetečení indexu.
- Demodulátor používá pevné vzorkování preambule a PPM pulzů. Nemá obnovu hodin, nosné, resampling, automatické řízení zisku ani testy proti různým přijímačům a šumovým podmínkám. Výsledky nelze vydávat za ověření produkční citlivosti.
- DF17 dekodér ověřuje explicitní CRC, volací znak TC 1–4, Q-bit barometrickou výšku a raw airborne CPR TC 9–18. Surface CPR, velocity, širší Mode S/DF18 a další altitude formy zůstávají nepodporované.
- CPR vyžaduje správně označenou sudou a lichou airborne zprávu, 17bitová pole a rozdíl časů nejvýše 10 sekund. Tracker omezuje počet letadel a historii poloh, odmítá neplatné a starší zprávy a vyžaduje synchronizaci volajícího při sdílení mezi vlákny.
- Qt aplikace podporuje lokální replay capture souboru a zobrazení dat trackeru; nejde o živý přijímač. Qt build nebyl dostupný k ověření.
- Veškerá kontrola algoritmů v této etapě je zatím revize zdrojového kódu a přítomnost regresních testů. Bez kompilace nelze potvrdit, že C++ změny sestaví nebo že assertions projdou.

## Dostupné prostředí a skutečné kontroly

- `cmd /c ver` → `Microsoft Windows [Version 10.0.26300.10253]`; `PROCESSOR_ARCHITECTURE=AMD64`.
- Volné místo na systémovém disku při kontrole: přibližně 369,15 GB.
- `Get-Command`: Git dostupný (`git version 2.56.1.windows.2`). Visual Studio Community 2026 18.13.12514.329 je nainstalované, ale `vswhere` nepotvrdil komponenty `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` ani `Microsoft.VisualStudio.Component.VC.CMake.Project`; `VC\Tools\MSVC` a integrovaný CMake chybí. Samostatný CMake, CTest, MSVC `cl`, `clang++`, `g++`, Ninja, Qt `qmake`/`qtpaths`, Java/Javac, Gradle a ADB nebyly na PATH.
- Kontrola běžných instalačních cest nenalezla Android SDK, Android Studio, Eclipse Adoptium JDK, CMake ani Qt. `JAVA_HOME`, `ANDROID_HOME` a `ANDROID_SDK_ROOT` jsou prázdné.
- V projektu není `gradlew.bat` ani `gradle/wrapper/gradle-wrapper.properties`. Android Gradle konfigurace požaduje compile/target SDK 35, AGP 8.7.3, Kotlin 2.0.21 a CMake 3.22.1. CI workflow pinne Build Tools 34.0.0 a NDK 27.0.12077973 a nastavuje Gradle 8.9; lokálně dostupnost těchto komponent potvrzena nebyla.
- `git diff --check` → PASS (exit code 0). Git zobrazil upozornění na převod LF na CRLF pro existující pracovní soubory; žádná whitespace chyba nebyla hlášena.
- `Get-FileHash -Algorithm SHA256 tests/core/fixtures/dump1090-modes1.bin` → shoda s hashem výše.
- Pokus o `winget --version` nebylo možné provést: Windows nemohl spustit alias `winget.exe` v tomto sandboxovaném prostředí. Žádná instalace nebyla provedena a žádná licence nebyla přijata.

### Build a test příkazy

Následující příkazy nebyly spuštěny, protože odpovídající nástroje chybí:

```powershell
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release --parallel
ctest --test-dir build/core --build-config Release --output-on-failure
cmake -S . -B build/qt -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON
cmake --build build/qt --config Release --parallel
gradle --no-daemon assembleDebug :app:externalNativeBuildDebug
adb devices -l
```

Stav všech sestavení a testů je **NOT RUN**, nikoli PASS. Nebyl připojen Android/JNI výsledek a nebyla provedena hardware verifikace.

## Překážky pro další ověření

Pro C++ a Qt ověření je potřeba dostupný CMake a Windows C++ toolchain (například MSVC Build Tools); pro Qt navíc Qt 6.2+ Widgets. Pro Android je potřeba JDK 17, Android SDK/command-line tools, platform 35, Build Tools 34.0.0, NDK 27.0.12077973, CMake 3.22.1, Gradle 8.9 a funkční wrapper nebo systémový Gradle. Instrumentační testy potřebují ADB a zařízení/emulátor. V této etapě nebylo nic z toho instalováno.

Další kroky po zpřístupnění toolchainu: spustit CTest včetně fixture testu, opravit případné nalezené regresní chyby, sestavit Qt target a Android/JNI target. Surface CPR, velocity a SDR backend zůstávají další implementační práce; zatím nebyly přidány jako neověřená rozšíření.
