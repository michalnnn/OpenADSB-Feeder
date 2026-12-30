# Etapa 1.4 — Execution checklist

Stav k **2026-12-30 UTC**. Použité stavy jsou přesně: `IMPLEMENTED`, `BUILD VERIFIED`, `TESTED`, `HARDWARE VERIFIED`, `PLANNED`, `BLOCKED`, `NOT RUN`.

## Baseline

- Branch `develop`, HEAD `f006328`.
- Pracovní strom už před Etapou 1.4 obsahoval změny z předchozích etap; nic nebylo resetováno ani odstraněno.
- Windows verze `10.0.26300.10253`, AMD64, PowerShell `7.7.0`, C: volné `366.51 GB`.
- Visual Studio Community `18.13.12514.329`; MSVC, Windows SDK, CMake/CTest, JDK/Gradle/Android SDK/ADB a Qt chybí. `winget.exe` alias existuje, ale proces se nepodařilo spustit.
- MIT licence a BSD fixture zůstaly zachovány. Žádná licence nebyla přijata, nic nebylo nainstalováno, commitnuto ani pushnuto.

## Úkoly

| ID | Úkol | Stav | Soubory | Metoda a skutečný výsledek | Blokátor | Další krok |
|---|---|---|---|---|---|---|
| V01 | Uložit Git a pracovní baseline | TESTED | tento checklist | `git branch --show-current`, `git rev-parse --short HEAD`, `git status --short`: `develop`, `f006328`; předchozí změny zůstaly zachované | Žádný | Před uzavřením zopakovat stav |
| V02 | Individuálně zmapovat 118 požadavků Etapy 1.3 | IMPLEMENTED | `ETAPA_1_3_COMPLETION_MATRIX.md`, zdroj/testy, nová matrix | Znovu zkontrolovány ID, podkladový důkaz, existence testu, běh testu, gap a další krok; nová matrix má 118 unikátních ID | Build závislé požadavky nelze runtime ověřit | Matrix aktualizovat podle budoucích skutečných běhů |
| V03 | Zkontrolovat Windows nástroje a verze | TESTED | `WINDOWS_BUILD.md`, `WINDOWS_TOOLCHAIN_REPORT.md` | `cmd /c ver`, PowerShell inventory, `vswhere`, SDK registry/path; přesné hodnoty uvedeny v BUILD reportu | Nástroje nejsou nainstalované; `winget --version` proces se nespustil | Uživatel doplní MSVC/SDK/CMake/JDK/Android SDK podle build guide |
| V04 | Auditovat pět Windows skriptů | TESTED | `scripts/windows/*.ps1` | AST parser: všech pět bez syntax chyb. `pwsh -NoLogo -NoProfile -File ...` skripty: exit 1 s očekávanými chybami (chybí toolchain/konfigurace/Qt). `test-core.ps1` navíc odmítne prázdný CTest seznam | Build cestu/CTest JSON guard nešlo dosáhnout bez CTest konfigurace | Po instalaci CMake znovu spusťte a ověřte nový zero-tests guard |
| V05 | Audit CMake/C++ core a pokus o build | BLOCKED | `CMakeLists.txt`, `core/**`, `sdr/**`, `tests/core/**` | Source review; doplněna regression assertion pro IQ consumed-tail. Configure/build/CTest NOT RUN; `cmake`, `ctest`, `cl` chybí | Bez C++ toolchainu nelze ověřit kompilaci ani runtime | Spustit CMake configure, build a CTest po ruční instalaci toolchainu |
| V06 | Ověřit DF17/CPR/altitude/TC19 | BLOCKED | `core/src/modes.cpp`, `core/src/cpr.cpp`, `core/src/aircraft_tracker.cpp`, `tests/core/station_location_tests.cpp` | Porovnáno s publikovanými mode-s.org referencemi; dAlt opraven na 3,125 ft a surface CPR southern-hemisphere NL bug opraven; obě regrese jsou ve zdroji, testy NOT RUN | C++ build není dostupný | Ověřit CTest s nezávislými vektory po instalaci toolchainu |
| V07 | IQ pipeline a skutečný `modes1.bin` replay | BLOCKED | `core/src/iq_demodulator.cpp`, `tests/core/station_location_tests.cpp`, fixture/notice | SHA-256 a velikost fixture ověřeny; replay přes projektový `ReceiverPipeline` NOT RUN; všechny runtime countery unknown | Chybí CMake/CTest/compiler | Spustit `openadsb_core_tests` a zapsat `modes1.bin:` výstup |
| V08 | Tracker lifecycle, historie, pořadí a limity | BLOCKED | `core/src/aircraft_tracker.cpp`, testy | Staticky zkontrolovány stale/out-of-order/capacity/history a validace; regression assertions existují, CTest NOT RUN | Chybí C++ toolchain | Spustit testy a opravit případné runtime failures |
| V09 | SDR contract a hardware rozlišení | BLOCKED | `sdr/**`, test double, `SDR_SUPPORT.md` | Interface a test double reviewed; žádný produkční backend/USB FD handling ani hardware test | Licence, backend implementace a fyzický hardware | Nejprve licenční rozhodnutí a samostatný návrh backendu |
| V10 | Android/JNI/SQLite audit a build | BLOCKED | `app/**`, Gradle, native CMake | Sources reviewed; UI výslovně neukazuje live data; gradle/JNI/APK/instrumentation NOT RUN | JDK, Gradle, SDK/NDK/CMake i zařízení chybí | Projít ruční Android setup v `WINDOWS_BUILD.md`, potom sestavit a testovat |
| V11 | Qt shell a desktop build | BLOCKED | `desktop/qt/**`, CMake | UI/core replay source reviewed; Qt/CMake/compiler/build smoke test NOT RUN | Qt 6 není nainstalované; jeho licence neodsouhlasena | Uživatel zvolí Qt balíček/licenci, pak build a UI smoke test |
| V12 | CI workflow a hosted artefakty | BLOCKED | `.github/workflows/android.yml`, report | Workflow staticky zkontrolován; SDK syntax/env, fail propagation a artifact paths reviewed. Hosted CI NOT RUN | Bez publikace změn nelze workflow spustit | Po uživatelově publikování workflow ověřit všechny jobs |
| V13 | Licence a bezpečnost | TESTED | `LICENSE`, `LICENSES.md`, fixture, workflow | MIT diff clean; fixture SHA/notice sedí; omezený token/private-key pattern scan bez shody; binární/keystore extensions nenalezeny | Neexistuje úplný secret scanner/SBOM | Před veřejnou distribucí případně schválit a spustit scanner/SBOM |
| V14 | Klasifikovat a bezpečně opravit nalezené chyby | IMPLEMENTED | `core/src/iq_demodulator.cpp`, `core/src/cpr.cpp`, `core/src/aircraft_tracker.cpp`, `tests/core/station_location_tests.cpp`, `scripts/windows/test-core.ps1` | MEDIUM: southern CPR longitude NL podle hemisféry; MEDIUM: dAlt 3,150 → 3,125 ft. LOW: optional guard, consumed-tail fix a empty-CTest guard. Regrese jsou přidány; build/test NOT RUN | Toolchain chybí | Po skutečném build/test opravit další prokázané chyby |
| V15 | Vytvořit 9 reportů Etapy 1.4 | IMPLEMENTED | `ETAPA_1_4_REPORT.md` a osm dalších požadovaných souborů | Všech 9 požadovaných souborů existuje; reporty oddělují source, static review, test, build a hardware evidence | Runtime výsledky čekají na toolchain | Znovu aktualizovat po prvním skutečném build/test běhu |
| V16 | Závěrečný Git/license/diff/matrix audit | TESTED | checklist, matrix, reporty, `LICENSE`, fixture | 118 unikátních IDs; všechny statusy v povoleném slovníku; 9/9 reportů; full text-file whitespace scan čistý; `git diff --check` exit 0; MIT clean; fixture SHA shoda | Build/runtime blokátory zůstávají | Po instalaci toolchainu znovu provést build/test a aktualizovat evidence |

## Skutečné příkazy Etapy 1.4

| Datum UTC | Příkaz | Exit | Výsledek |
|---|---|---:|---|
| 2026-12-30 | `pwsh -NoLogo -NoProfile -File scripts/windows/check-toolchain.ps1` | 1 | Missing-tool diagnózy; očekávané selhání, žádný build |
| 2026-12-30 | `pwsh -NoLogo -NoProfile -File scripts/windows/configure-core.ps1` | 1 | CMake missing guard |
| 2026-12-30 | `pwsh -NoLogo -NoProfile -File scripts/windows/build-core.ps1` | 1 | build directory not configured |
| 2026-12-30 | `pwsh -NoLogo -NoProfile -File scripts/windows/test-core.ps1` | 1 | CTest configuration missing |
| 2026-12-30 | `pwsh -NoLogo -NoProfile -File scripts/windows/build-qt.ps1` | 1 | Qt6_DIR/CMAKE_PREFIX_PATH missing |
| 2026-12-30 | PowerShell AST parse všech `scripts/windows/*.ps1` | 0 | Pět skriptů bez syntaktických chyb |
| 2026-12-30 | `rg -n '[\t ]+$' --hidden --glob '!.git/**' --glob '!tests/core/fixtures/*.bin' --glob '*.md' --glob '*.cpp' --glob '*.hpp' --glob '*.ps1' --glob '*.yml' --glob '*.kts' --glob '*.kt' --glob '*.sh' --glob '*.txt' --glob '*.cmake' .` | `rg` 1; wrapper 0 | `rg` nenašel trailing whitespace; kód 1 znamená očekávaný výsledek „bez shody“ |
| 2026-12-30 | Matrix/report integrity check | 0 | 118 unikátních IDs, povolené stavy a 9/9 požadovaných reportů |
| 2026-12-30 | `git diff --check` | 0 | Bez whitespace chyb; pouze line-ending notices |

Etapa 1.4 nemá úspěšný CMake build, CTest, Android build, Qt build ani CI běh. Test source není důkazem runtime úspěchu.

