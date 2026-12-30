# RTL_TCP_PROTOCOL_NOTES – ověřený protokolový rozsah

## Zdroje a přesnost

Protokol zde znamená základní dialekt implementovaný v upstream [Osmocom `src/rtl_tcp.c`](https://github.com/osmocom/rtl-sdr/blob/master/src/rtl_tcp.c), nikoli garantovaný, verzovaný internetový standard. Zdroj definuje výchozí port `1234`, adresu `127.0.0.1`, pevný typ hlavičky `dongle_info_t` a packed command struct. Ve zdrojovém tree je soubor označen GPL-2.0; implementace OpenADSB nepřebírá ani nelinkuje jeho kód.

Veřejný komunitní soubor označovaný jako protokolová dokumentace na [pinkavaj/rtl-sdr](https://github.com/pinkavaj/rtl-sdr/blob/master/protocol_rtl_tcp.txt) obsahuje tvrzení, že command má 3 bajty, které odporuje upstream packed struktuře `1 byte cmd + 4 byte parameter`. Pro délku a command dispatch je proto rozhodující konkrétní upstream zdroj, ne tato rozporná poznámka. Některé downstream varianty mohou přidat odpovědní kanál či další rozšíření; tento prototyp je necílí.

## Spojení a počáteční hlavička

Upstream přijme jedno TCP spojení, pošle 12 bajtů `dongle_info_t` a potom spustí IQ data a čtení command zpráv na stejném socketu. Pole jsou:

| Offset | Délka | Obsah |
|---:|---:|---|
| 0 | 4 | ASCII `RTL0` |
| 4 | 4 | `tuner_type`, unsigned 32-bit, network byte order (big-endian) |
| 8 | 4 | `tuner_gain_count`, unsigned 32-bit, big-endian |

Hlavička neobsahuje verzi protokolu, aktuální frekvenci/sample rate, sériové číslo, podporované gain hodnoty, timestamp ani stavový ACK. Klient ji čte přesně na 12 bajtů, přijímá krátká socket čtení a odmítne chybný magic. Obě 32-bit hodnoty jsou pouze informační; `tuner_gain_count` není seznam gain hodnot.

## IQ směr

Po hlavičce následuje nefrámovaný kontinuální byte stream: unsigned 8-bit-offset interleaved I, Q, I, Q…; jeden komplexní sample má dva bajty. TCP segmentace nemá vazbu na hranici sample ani Mode S rámce. Klient proto spojuje fragmenty do I/Q dvojic a nikdy neposílá neúplný poslední bajt do core. Core používá unsigned-byte konverzi a současný dekodér předpokládá přesně 2,000,000 sample/s; upstream server defaultuje na 2,048,000 sample/s, takže je třeba explicitně poslat příkaz pro 2 MS/s. Protokol nemá sequence number, časovou značku ani signalizaci ztracených vzorků.

## Příkazy klient → server

Každý příkaz v tomto dialektu má **5 bajtů**: jeden command ID a jeden unsigned 32-bit parameter v big-endian pořadí. Upstream po přijetí přepočte parametr z network order a zavolá příslušnou operaci:

| ID | Význam | Parametr |
|---:|---|---|
| `0x01` | Center frequency | Hz |
| `0x02` | Sample rate | samples/s |
| `0x03` | Tuner gain mode | `0` automatic, `1` manual |
| `0x04` | Tuner gain | desetiny dB, přenesené jako 32-bit two's-complement hodnota |
| `0x05` | Frequency correction | ppm, 32-bit hodnota |
| `0x06` | IF stage gain | horních 16 bitů stage, dolních 16 bitů signed gain |
| `0x07` | Test mode | 0/1 |
| `0x08` | RTL2832 AGC | 0/1 |
| `0x09` | Direct sampling | režim zařízení |
| `0x0A` | Offset tuning | 0/1 |
| `0x0B` | RTL crystal frequency | Hz |
| `0x0C` | Tuner crystal frequency | Hz |
| `0x0D` | Tuner gain by index | index do gain tabulky |
| `0x0E` | Bias tee | 0/1 |

`0x03` tuner automatic/manual gain a `0x08` RTL2832 AGC jsou samostatná řízení. Prototyp posílá frekvenci, rate, tuner mode, volitelný ruční gain a RTL AGC. Server neposílá command ACK ani chybový kód. Úspěšný `send()` tedy znamená pouze doručení bajtů do lokálního socket stacku, nikoli potvrzení, že tuner nastavení přijmul.

## Odpojení, kapacita a chyby

- TCP `recv()==0` znamená uzavření peerem; protokol nemá zvláštní EOF zprávu. Při odpojení se nedokončená I/Q dvojice zahodí.
- Upstream server obsluhuje jednu klientskou session; po jejím ukončení opakuje accept. Nepodporujeme mDNS ani multi-client fanout.
- Upstream source obsahuje serverový buffer queue s výchozím počtem 500 entries a option `-n`; podoba/paměťový dopad závisí na konkrétní verzi. Samotný protokol nehlásí přeskočené vzorky.
- Server může upozornit na chybu nastavení do svého logu, ale základní protokol ji klientovi nevrací. Klient nemůže ověřit, že tuning/gain funguje na zařízení.
- Klient odmítne header bez `RTL0`, useknutou hlavičku, nulový endpoint port, neplatný IQ limit, lichý/zero limit a limit nad 64 KiB. Každý read má timeout nejvýše 30 s; stream buffer je pevně omezený.
- Na TCP timeoutu klient vrátí `Timeout`; požadavek na zrušení workeru se kontroluje v intervalech do 50 ms. `close()` patří pracovnímu vláknu až poté, co `readIq()` skončí.

## Rozdíl oproti přímému USB backendu

`rtl_tcp` server, nikoli OpenADSB, vlastní USB zařízení, ovladač a `librtlsdr`. Klient dostává hotové U8 IQ přes socket; nemůže enumerovat nebo vybírat USB zařízení, získat Android USB permission/FD, číst tuner metadatům mimo 12b hlavičku ani reagovat na fyzické odpojení přímo. Procesní a síťová porucha se projeví jako TCP EOF/timeout. Přímý USB backend by ovládal zařízení přímo a měl by přesnější lifecycle/konfiguraci, ale pro běžnou RTL-SDR knihovnu zůstává licenčně blokovaný.

## Co aktuální experiment implementuje

`sdr/include/openadsb/sdr/RtlTcpClient.hpp` + `sdr/src/RtlTcpClient.cpp` obsahují malého synchronního socket klienta bez externích knihoven. Výchozí host je `127.0.0.1`, port `1234`. Klient parsuje header, posílá pětibajtové commands, vrací pouze celé I/Q dvojice, udržuje jeden trailing byte mezi krátkými read operacemi a omezuje výstup na 64 KiB. `requestStop()` lze volat z řídicího threadu; síťové read čekání kontroluje stop nejpozději po 50 ms. Připojení/konfiguraci/čtení volá jediný worker.

Klient není zatím `ISdrDevice`, není propojen s Qt/Android a neprovádí automatické reconnecty. Volající musí po EOF resetovat návaznost `ReceiverPipeline` a provést nový connect/configure cycle. Fake-server testy ověřují řetězec až do core, ne kompatibilitu s reálnou distribucí `rtl_tcp`.

