# Etapa 1.2 — Build environment and real test execution

## Stav

| Oblast | Stav | Výsledek |
|---|---|---|
| MSVC | BLOCKED | Visual Studio Community 2026 18.13.12514.329 existuje, ale MSVC C++ Tools workload/component není nainstalovaný. `cl.exe` chybí. |
| Windows SDK | BLOCKED | Windows Kits registry root ani SDK include adresáře nebyly nalezeny. |
| CMake / CTest | BLOCKED | CMake ani CTest nejsou na PATH; Visual Studio CMake komponenta chybí. |
| WSL alternativa | BLOCKED | `wsl --status` a `wsl --list --quiet` vrací `Wsl/E_ACCESSDENIED`. |
| C++ CI matice | IMPLEMENTED LOCALLY / NOT RUN | Pracovní kopie workflow má Ubuntu, Windows a macOS job; tyto změny nejsou v `HEAD`. Bez publikace změny nemůže GitHub Actions sestavit tuto pracovní kopii. |
| OpenADSB C++ build | NOT RUN | Není dostupný lokální C++ toolchain ani CMake. |
| OpenADSB CTest + `modes1.bin` | IMPLEMENTED / NOT RUN | Projektový test nyní vypisuje počty bloků, preambule, slicovaných kandidátů, CRC-valid DF17, zpráv a aircraft; spustit jej nebylo možné. |
| Nezávislé známé vektory | IMPLEMENTED / NOT RUN | Testový zdroj kontroluje KLM1023, parity bajty a známou CPR pozici; assertions nebyly vykonány. |
| Surface CPR / velocity | NOT STARTED | Podmínka úspěšného sestavení a testů zatím nebyla splněna. |

## Přesná kontrola prostředí

- `vswhere -all -products '*' -format json` našel Visual Studio Community 2026, verzi `18.13.12514.329`, cestu `C:\Program Files\Microsoft Visual Studio\18\Community`.
- `vswhere -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64` vrátil prázdný výsledek. `VC\Tools\MSVC` neexistuje.
- `vswhere -requires Microsoft.VisualStudio.Component.VC.CMake.Project` vrátil prázdný výsledek. Visual Studio CMake binárka nebyla nalezena.
- `HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots` neposkytl `KitsRoot10`; `C:\Program Files (x86)\Windows Kits\10\Include` ani `C:\Program Files\Windows Kits\10\Include` neexistují. Windows SDK tedy není dostupné.
- `Get-Command cl,cmake,ctest,ninja` nenalezl žádný z nástrojů. `git version 2.56.1.windows.2` je dostupný. `gh` CLI chybí.
- WSL launcher je přítomen, ale dotazy na stav/distribuce skončily chybou `Wsl/E_ACCESSDENIED`; linuxový build přes WSL nebyl možný.
- Nebyl spuštěn žádný instalátor, nepřijímal jsem licence a neměnil jsem systémové oprávnění.

## Workflow a CMake

V pracovní kopii `.github/workflows/android.yml` je `core-tests` matice pro `ubuntu-latest`, `windows-latest` a `macos-latest`. Konfiguruje `cmake -S . -B build/core -DBUILD_TESTING=ON`, sestavuje Release a volá CTest. CTest nyní běží s `--verbose`, aby výstup testu obsahoval souhrn replay fixture. Root CMake cílí na C++17 a core test dostává zdrojovou cestu k `tests/core/fixtures`.

`git show HEAD:.github/workflows/android.yml`, `origin/develop` ani `origin/main` neobsahují `core-tests`; matice je pouze lokální pracovní změna. `gh` CLI není dostupné a přímé ověření vzdáleného GitHub Actions běhu nebylo možné. Bez push/PR nelze spustit vzdálenou matici s touto kopií. Její úspěch proto není tvrzen.

## Projektový test IQ fixture

`tests/core/station_location_tests.cpp` používá skutečný `ReceiverPipeline` OpenADSB nad souborem `tests/core/fixtures/dump1090-modes1.bin`; žádný pomocný dekodér není součástí tohoto testu. Výstup bude obsahovat:

```text
modes1.bin: accepted_iq_blocks=... preamble_candidates=... candidate_frames=... crc_valid_df17_frames=... decoded_messages=... tracked_aircraft=...
```

`candidate_frames` jsou kandidáti, u kterých preambule prošla a podařilo se slicovat všech 112 PPM bitů. `crc_valid_df17_frames` jsou zprávy předané z dekodéru. Vzhledem k tomu, že `ReceiverPipeline` vydává pouze DF17 s platným explicitním CRC, `decoded_messages` se musí s tímto počtem shodovat. Test zároveň kontroluje, že tracker vrátí aspoň jedno letadlo. Skutečné počty zatím nejsou známy, protože test nešlo zkompilovat.

Fixture má ověřenou délku 713 736 bajtů a SHA-256 `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094`. BSD-3-Clause text zůstává vedle souboru v `tests/core/fixtures/BSD-3-Clause-LICENSE.txt`.

V nezávislých zdrojových assertions už jsou referenční hodnoty: callsign `KLM1023`, DF17 parity `0x576098`, airborne CPR parities `0x2863A7` a `0x692AD6`, poloha `52.2572021484375, 3.91937255859375` a Q-bit altitude `38000 ft`. Jsou převzaté z [The 1090 MHz Riddle](https://mode-s.org/1090mhz/content/ads-b/2-identification.html) a [ADS-B Decoding Guide](https://raw.githubusercontent.com/lyusupov/ADSB-Out/master/documents/adsb-decode-guide.pdf). Assertions nebyly spuštěny.

## Jak odstranit blokaci

1. Otevři **Visual Studio Installer** a u Visual Studio Community 2026 zvol **Modify**.
2. Nainstaluj workload **Desktop development with C++** včetně MSVC x64/x86 build tools, Windows 11 SDK a C++ CMake tools. Potvrď podmínky instalátoru jen v jeho standardním dialogu.
3. Otevři **Developer PowerShell for VS 2026** a ověř `cl`, `cmake` a `ctest`. Projektové CMake vyžaduje minimálně 3.22.1; pokud Visual Studio nenainstaluje tuto verzi, použij oficiální CMake instalátor 3.22.1+ a ponech CTest dodaný s CMake.
4. V kořenové složce spusť:

```powershell
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release --parallel
ctest --test-dir build/core --build-config Release --output-on-failure --verbose
```

Po této změně může GitHub Actions matice běžet až po publikování workflow změny v běžném review procesu. Linux a macOS testy zde lokálně dostupné nejsou. Nic nebylo commitnuto ani pushnuto.

## Změny této etapy

- `core/include/openadsb/iq_demodulator.hpp`, `core/src/iq_demodulator.cpp`: kumulativní statistiky preambule, slicovaných kandidátů a CRC-valid DF17.
- `core/include/openadsb/receiver_pipeline.hpp`, `core/src/receiver_pipeline.cpp`: přístup k těmto počtům z projektové pipeline.
- `tests/core/station_location_tests.cpp`: kontrola počítadel na syntetickém validním i nevalidním CRC vstupu, počty z fixture replay a čitelný výstup.
- `.github/workflows/android.yml`: CTest verbose output pro fixture souhrn.
- `tests/core/README.md`, `docs/CORE_API.md`: přesný význam počítadel.

MIT licence zůstává zachována. BSD-3-Clause notice a license file fixture zůstávají v `tests/core/fixtures`.

`git diff --check` skončil s exit code 0; Git pouze upozornil na budoucí převod LF na CRLF. Přímé porovnání `git diff -- LICENSE` potvrdilo nezměněnou projektovou MIT licenci.
