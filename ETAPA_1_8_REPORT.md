# Etapa 1.8 – RTL_TCP protocol experiment

## Výsledek

Přidal jsem malý vlastní C++17 TCP client pro základní Osmocom `rtl_tcp` wire dialect. Nepoužívá `librtlsdr`, GPL zdroj, third-party network library ani DLL/EXE. Připojuje se na `127.0.0.1:1234` jako výchozí volbu, načte pevnou `RTL0` hlavičku, umí poslat frekvenci/sample rate/gain/AGC příkazy a dodá celé U8 I/Q bloky volajícímu. Není to produkční SDR backend: neimplementuje `ISdrDevice`, není připojený k UI/service a neumí zjistit, zda server hardware konfiguraci skutečně přijal.

## Provedené změny

- Přidán `openadsb_rtl_tcp_client` do `sdr/CMakeLists.txt` a nový [`RtlTcpClient.hpp`](sdr/include/openadsb/sdr/RtlTcpClient.hpp) / [`RtlTcpClient.cpp`](sdr/src/RtlTcpClient.cpp).
- Client skládá i rozdělenou 12B hlavičku, ověřuje `RTL0`, dekóduje dva BE uint32, posílá 5B příkazy a zachovává lichý koncový byte mezi krátkými socket read operacemi.
- Read je omezen 64 KiB, scratch buffer 8 KiB, timeout nejvýše 30 s. `requestStop()` může požádat o zrušení čekajícího readu; `close()` zůstává worker-thread operací.
- Přidán loopback fake-server test [`rtl_tcp_client_tests.cpp`](tests/core/rtl_tcp_client_tests.cpp) a registrace druhého CTest v `core/CMakeLists.txt`. Test forwarduje U8 IQ do existujícího core.
- Přidán explicitně opt-in diagnostický program `openadsb_rtl_tcp_probe --connect-loopback <port> <seconds>`; bez argumentu nic nespouští ani se nepřipojuje.
- Doplněn `tests/core/README.md` a čtyři report/protocol/security dokumenty.

## Protokol ověřený proti zdroji

Byl přečten upstream [Osmocom `src/rtl_tcp.c`](https://github.com/osmocom/rtl-sdr/blob/master/src/rtl_tcp.c). Zdroj potvrzuje `dongle_info_t` se 4B magic `RTL0`, `tuner_type` BE u32 a `tuner_gain_count` BE u32, dohromady 12B; packed command struct je 1B opcode + 4B parameter, big-endian při interpretaci. Samostatný komunitní soubor `protocol_rtl_tcp.txt` tvrdí 3B command, což je v rozporu s upstream strukturou, a není použit jako autorita.

V základním upstream dialectu jsou `0x01` frequency Hz, `0x02` sample rate Hz, `0x03` tuner auto/manual gain mode, `0x04` gain v desetinách dB a `0x08` RTL2832 AGC. Sample data jsou průběžné interleaved unsigned I/Q byte pairs bez TCP/framing hranic, timestampu či sekvenčního čísla. Server neposílá command ACK. Default server port je 1234 a upstream výchozí listen address `127.0.0.1`; obojí lze změnit server argumenty. Server defaultuje na 2.048 MS/s, zatímco tento ADS-B core očekává 2.000 MS/s, takže klient posílá explicitní rate command.

Úplný popis a rozdíly oproti přímému USB jsou v [RTL_TCP_PROTOCOL_NOTES.md](RTL_TCP_PROTOCOL_NOTES.md). Licenční nejistota a bezpečnostní hranice jsou v [RTL_TCP_LICENSE_AND_SECURITY_REVIEW.md](RTL_TCP_LICENSE_AND_SECURITY_REVIEW.md).

## Build a testy

Finální spuštěné příkazy (PowerShell; exit code `0`):

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows --config Release --target ALL_BUILD
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows -C Release --output-on-failure --verbose
```

Výsledek: `100% tests passed, 0 tests failed out of 2`. Následné `ctest --repeat until-fail:3` také dokončilo všechny 3 běhy obou testů bez selhání. `openadsb_core_tests` zachoval replay výsledek: 11 IQ bloků, 356868 vzorků, 728 preamble kandidátů, 207 candidate frames, 142 CRC-valid DF17, 142 decoded messages a 1 tracked aircraft. `openadsb_rtl_tcp_tests` vypsal `All rtl_tcp protocol/client tests passed`.

TCP test vytvořil 240 sample syntetické PPM modulace známého DF17 `8D4840D6202CC371C32CE0576098`, rozdělil serverové zápisy, přijal je clientem, předal po více bounded blocích do `ReceiverPipeline` a ověřil ICAO `4840D6`, callsign `KLM1023` a právě jednu CRC-valid dekódovanou zprávu. Toto je test syntetického IQ přes loopback fake server, nikoli skutečný rádiový IQ capture.

První build pokus narazil na Windows `min` makro v testu; přidal jsem `NOMINMAX` pouze před Winsock include a finální Release build/CTest pak prošly.

## Hardware a dostupnost

`rtl_tcp.exe` nebyl v PATH, ale read-only kontrola našla existující soubor `C:\Users\uzivatel\Downloads\RTL-SDR-Blog-Official\x64\rtl_tcp.exe` (SHA-256 `265D519E479A2BC5F0B18D2B36B4180F2C249E1D2A01AD4F4B3E4F8955B09541`). Metadata FileVersion/ProductVersion jsou prázdná. Port 1234 byl před testem volný a nenašel se běžící `rtl_tcp`, `rtl_test` ani `rtl_adsb`.

Spustil jsem tento již přítomný EXE bez instalace, skrytě, s `-a 127.0.0.1 -p 1234 -f 1090000000 -s 2000000`. Proces okamžitě skončil a do stderr napsal `No supported devices found.` Probe se proto nepřipojil a skutečné IQ nebylo přečteno. `Get-PnpDevice -PresentOnly` po pokusu nevrátil zařízení `VID_0BDA&PID_2838`; port po ukončení procesu nezůstal naslouchat. **HARDWARE VERIFIED = NOT RUN / BLOCKED pro OpenADSB client** kvůli nedostupnému zařízení v tomto běhu. To nevyvrací dřívější uživatelem hlášený vendor-tool test; pouze jej tento experiment nereprodukoval.

## Licence, bezpečnost a limity

MIT `LICENSE` a BSD-3-Clause fixture notices zůstávají zachovány. Žádná knihovna, firmware, SDK ani binární soubor nebyly přidány. Externí RTL-SDR server sám zůstává GPL-2.0; procesní oddělení ani vlastní TCP klient nezaručuje právní kompatibilitu. Před distribucí je nutné licenční posouzení konkrétního helper release a způsobu jeho poskytování.

Výchozí spojení je localhost. Protokol nemá auth/TLS, ACK, version field, sample timestamp ani packet loss signal; explicitní remote host je risk. Client je synchronní a musí běžet ve worker threadu. Host lookup (`getaddrinfo`) je synchronní; stop flag jej nemůže přerušit. Po EOF caller resetuje `ReceiverPipeline` stream a ručně zahájí nový connect/configure cyklus.

## Další produkční kroky

1. Nechat licenční boundary a přesný helper release posoudit před distribucí; nepřibalovat helper.
2. Ověřit protokol proti skutečnému kompatibilnímu `rtl_tcp` procesu, včetně V4L Lite, gain/AGC a server-specific dialectu.
3. Zabalit client do worker implementace `ISdrDevice` s explicitní state machine, reconnect/backoff, queue/drop metrikami a správným `ReceiverPipeline::resetStream()` při gapu.
4. Připojit queued status/data do Qt/Android bez blokování UI; Android USB není součástí tohoto TCP experimentu.
5. Zachytit skutečné raw IQ a independently ověřit konkrétní CRC-valid ADS-B zprávy.

