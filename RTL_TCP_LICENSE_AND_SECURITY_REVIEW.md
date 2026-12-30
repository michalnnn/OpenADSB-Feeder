# RTL_TCP licence a bezpečnostní přezkum

## Licenční hranice

- Projektová `LICENSE` zůstává MIT. V tomto experimentu nebyl přidán GPL/AGPL zdrojový kód, knihovna, submodule, SDK, DLL ani EXE.
- Upstream [Osmocom `rtl_tcp.c`](https://github.com/osmocom/rtl-sdr/blob/master/src/rtl_tcp.c) je součást projektu deklarujícího GPL-2.0. [RTL-SDR Blog fork](https://github.com/rtlsdrblog/rtl-sdr-blog) je rovněž GPL-2.0.
- OpenADSB implementuje malý klient podle polí a command hodnot ověřených v upstream zdroji. Neobsahuje převzatou funkci, implementaci, symboly ani zdrojový soubor z `rtl_tcp.c`; protokolové ID a wire-format fakta nejsou v klientovi připojením GPL knihovny.
- To **není právní záruka**. Je třeba posoudit jurisdikci, hranici procesu, případnou odvozenost klienta, distribuci společně s GPL helperem a povinnosti uživatele. Nepřibalovat ani automaticky nestahovat helper.
- Při použití V4/V4L musí uživatel samostatně získat kompatibilní RTL-SDR server. Vlastní release může mít odlišné protokolové rozšíření; klient tento dialekt neidentifikuje verzí, protože základní header žádnou verzi neobsahuje.

**Závěr:** technická separace přes TCP je možná a projekt do MIT tree přidal pouze vlastní socket kód. Zbývající licenční nejistota procesu/protokolového klienta trvá a vyžaduje právní posouzení před distribucí.

## Síťová bezpečnost

- Default klientský endpoint je výhradně numeric loopback `127.0.0.1:1234`. Neběží žádný automatický discovery ani připojení na veřejný host.
- API dovoluje explicitní konfiguraci jiného hostu. Volající aplikace nesmí převzít host z neověřeného vzdáleného zdroje a musí uživateli ukázat, kam se připojí.
- Základní `rtl_tcp` nemá autentizaci, šifrování ani integritu command odpovědi. Vzdálený server může posílat libovolné IQ bajty; klient bezpečnostně validuje pouze hlavičku, timeouty a velikost bloku. Za veřejnou sítí používat pouze za samostatně zabezpečeným tunelem a po explicitní volbě uživatele.
- Server `-a` může bindovat více než localhost; při jeho spuštění ponechat localhost binding, pokud není záměrně potřeba síťové sdílení. Ověřit firewall a přístup lokálních procesů.
- Protokol neposkytuje ACK konfigurace, takže klient nesmí zobrazit „hardware configured“ jen na základě úspěšného socket sendu.

## Ochrana zdrojů a shutdown

- Hlavička má pevně 12 bajtů; klient nealokuje podle hodnoty z hlavičky.
- Výstupní read je nejvýše 64 KiB a interní socket scratch buffer má 8 KiB. Délka není řízena peerem.
- Read/configure timeouty jsou omezené; `requestStop()` je atomic cancellation flag, který read kontroluje při krátkých select intervalech. `close()` se volá ze stejného workeru po návratu z read; concurrent close/socket destruction není podporováno.
- Klient musí být provozován mimo UI thread. `getaddrinfo()` zůstává synchronní a nelze ho tímto stop flagem přerušit; výchozí numeric localhost omezuje tento problém pro běžný lokální scénář.
- Po disconnect se nedokončená I/Q dvojice zahodí. Volající musí resetovat core stream a vytvořit novou session; žádná data se automaticky nedožene ani neoznačí časovou značkou.

## Otevřené předprodukční body

1. Získat licenční posouzení vlastníka projektu pro používání samostatného GPL `rtl_tcp` procesu a nezávislého klienta; nepovažovat oddělení procesu za automatickou výjimku.
2. Připnout přesný helper release a otestovat, zda jeho V4/V4L build používá přesně tento základní wire dialect.
3. Rozhodnout, zda klient patří do MIT distribuce a jak UI/service zpracuje ručně nakonfigurovaný remote host.
4. Převést prototyp do `ISdrDevice` worker lifecycle až po testu s reálným externím serverem. Dodat queue/drop metriky a stav, že configure nemá server ACK.
5. Ověřit kompatibilitu na V4L Lite s `rtl_tcp`, 2 MS/s, 1090 MHz, AGC/gain, unplug/reconnect a skutečnými IQ hodnotami. Pokus s nalezeným externím EXE skončil před připojením klienta zprávou `No supported devices found.`; skutečný hardware test tedy není dokončen.

