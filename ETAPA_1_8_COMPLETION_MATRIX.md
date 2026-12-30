# Etapa 1.8 – matice dokončení

| Oblast | Stav | Důkaz / zbývá |
|---|---|---|
| Audit větve a pracovního stromu | `TESTED` | Větev `develop`; rozsáhlý dřívější dirty tree zachován. |
| Protokolový formát | `IMPLEMENTED`, `TESTED` | 12B `RTL0` header, dva BE u32; command wire bytes a fragmentace ověřeny fake serverem a upstream zdrojem. |
| TCP client prototype | `IMPLEMENTED`, `BUILD VERIFIED` | Vlastní C++17 socket client, bez externí knihovny, default loopback. Není produkční `ISdrDevice`. |
| Split header / stream | `TESTED` | Fake server rozděluje header i IQ na malé zápisy; client skládá fixed header a kompletní I/Q páry. |
| Command frekvence/rate/gain/AGC | `IMPLEMENTED`, `TESTED` | Test ověřuje 5B příkazy: center 1090 MHz, sample rate 2 MHz, tuner manual gain 23.4 dB a RTL AGC on. Skutečné použití serverem není potvrzeno, protože protokol nemá ACK. |
| U8 IQ forwarding do core | `TESTED` | Syntetická modulace známého DF17 prošla přes TCP client a `ReceiverPipeline`; výsledek KLM1023 / ICAO `4840D6`. |
| CRC výsledku | `TESTED` | Core předal jednu CRC-valid DF17 zprávu ze známého syntetického IQ; žádný skutečný rádiový záznam nebyl ověřen. |
| Prázdný / chybný / useknutý stream | `TESTED` | Ověřena empty EOF, chybný magic, zkrácená 12B hlavička a disconnect s lichým posledním I bajtem. |
| Klientské zavření, STOP a reconnect | `TESTED` | Peer dostane EOF po close; atomické `requestStop()` zruší pending bounded read; nová session přijme čerstvý pár. |
| Buffer/length bounds | `IMPLEMENTED`, `TESTED` | Pevná hlavička; read 2..65536 even bytes; 8 KiB scratch; timeout do 30 s. |
| Diagnostický live probe | `IMPLEMENTED`, `BUILD VERIFIED` | Explicitní `--connect-loopback`; sestaven. Nebyl spuštěn, protože server skončil před přijetím klienta. |
| Windows Release | `BUILD VERIFIED` | `ALL_BUILD` úspěšný, MSBuild/Visual Studio 18.13.2. |
| CTest | `TESTED` | 2/2 CTest executables PASS; 0 failed; oba testy prošly ve 3 opakováních `--repeat until-fail:3`. |
| Skutečný `rtl_tcp` process | `BLOCKED` | EXE nalezen v Downloads a spuštěn, ale skončil s `No supported devices found.`; probe se nepřipojil. |
| V4L Lite přes OpenADSB | `NOT RUN` | PnP dotaz neviděl `0BDA:2838`; žádné skutečné hardware IQ neprošlo clientem. Dřívější vendor-tool příjem je jen uživatelsky hlášen. |
| Qt / Android UI a service integrace | `PLANNED` | Klient je synchronní worker-owned utility; není napojen na Qt, Android service ani `ISdrDevice`. |
| MIT a fixture licence | `IMPLEMENTED` | MIT zachována, BSD fixture notice zachován; žádná GPL knihovna/kód nebo binární soubor nebyl přidán. |
| Licenční kompatibilita externího procesu | `BLOCKED` | Technická separace zdokumentována; právní jistota není tvrzena a před distribucí je nutný posudek. |

## Celkový stav

> Experiment ověřil vlastní client proti lokálnímu fake `rtl_tcp` serveru a předal syntetické IQ do core. Reálný helper/hardware nebyl ověřen. Nejde o hotový SDR backend ani o právní rozhodnutí pro distribuci.

