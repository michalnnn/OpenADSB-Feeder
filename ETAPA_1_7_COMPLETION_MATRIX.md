# Etapa 1.7 – matice dokončení

| Požadavek | Stav | Výsledek / zbývá |
|---|---|---|
| Pracovní větev a zachování stromu | `TESTED` | Aktivní větev `develop`; žádná destruktivní Git operace, commit ani push. |
| SDR abstrakce | `IMPLEMENTED` | `ISdrBackend`, `ISdrDevice`, konfigurace, stav, chyby a sample block existují; nejde o produkční backend. |
| Fake SDR lifecycle | `IMPLEMENTED`, `TESTED` | Testy pokrývají invalid config, start/stop, opakování, krátký blok, vyčerpání, close/reopen. |
| RTL-SDR Blog V4L Lite v vendor nástrojích | `HARDWARE VERIFIED` (uživatelem hlášeno) | Uživatel uvádí WinUSB `0BDA:2838`, stream přes `rtl_test.exe` a rámce přes `rtl_adsb.exe`; v tomto běhu nereprodukováno. |
| Přímý RTL-SDR backend v OpenADSB | `BLOCKED` | Backend chybí; běžné RTL-SDR knihovny jsou GPL-2.0, čeká se na licenční rozhodnutí. |
| Externí `rtl_tcp` a klient | `PLANNED` | Popsáno v architektuře; klient ani fake-server testy nejsou implementovány. |
| U8 IQ převod a core pipeline | `IMPLEMENTED`, `TESTED` | Projektový replay CTest přijal 11 bloků, zpracoval 356868 vzorků a dekódoval DF17. |
| DF17 CRC / CPR / tracker | `IMPLEMENTED`, `TESTED` | Pokryto core test suite a replay fixture. Rámce z uživatelova zařízení ověřeny nebyly. |
| Veřejný IQ fixture | `TESTED` | `dump1090-modes1.bin`: 142 CRC-valid DF17 rámců, 1 sledované ICAO letadlo; BSD-3-Clause notice zachován. |
| Windows C++ core | `BUILD VERIFIED` | MSVC/Visual Studio 18.13.2, Release `ALL_BUILD` úspěšný. |
| CTest | `TESTED` | 1 registrovaný test prošel; `100% tests passed, 0 tests failed`. |
| IQ split/discontinuity | `TESTED` | Core testy zahrnují dělení bloků a skok sample indexu; ne simulují reálné USB/socket odpojení. |
| Zrušení blokujícího čtení | `PLANNED` | API komentář cancellation požaduje, ale fake neblokuje a test nedokládá bezpečné zrušení/join. |
| Odpojení a znovupřipojení zařízení | `NOT RUN` | Produkční backend ani hotplug test neexistují. |
| Qt desktop build | `NOT RUN` | Qt SDK/qmake nenalezen; CMake cache má desktop target vypnutý. |
| Android build / JNI / USB | `NOT RUN` | V této etapě nebyl spuštěn. Současný JNI nepřijímá SDR/FD data. |
| JNI používá sdílené core | `IMPLEMENTED` | Android CMake připojuje stejné `openadsb_core` zdroje; JNI je smoke/station validation, ne SDR. V této etapě nebyl build ověřen. |
| MIT a BSD fixture licenční text | `IMPLEMENTED` | MIT licence zachována; BSD-3-Clause notice/licence fixture zachovány. |
| SDR license audit | `IMPLEMENTED` | Samostatný audit vytvořen; SDR závislost nebyla přidána. |
| Android USB FD lifecycle | `PLANNED` | Nutné výslovné vlastnictví connection/FD, cancellation a pořadí close; současná aplikace nic z toho nedělá. |

## Výsledek etapy

> Audit, návrh a ověření core/replay jsou hotové. Hardwarové propojení OpenADSB s RTL-SDR hotové není. Přímý GPL backend je `BLOCKED` do licenčního rozhodnutí; Qt a Android živý příjem zůstávají `NOT RUN` / `PLANNED`.

