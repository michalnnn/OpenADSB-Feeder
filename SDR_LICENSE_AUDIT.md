# SDR licence audit – Etapa 1.7

## Rozsah a rozhodnutí

Jde o inventář veřejných deklarací a distribučních rizik, nikoli právní stanovisko. Před vydáním je třeba připnout konkrétní release a ověřit jeho license files, závislosti, firmware, notices i binární podmínky.

`LICENSE` aplikace zůstává MIT. Nebyl přidán SDR balíček, SDK, DLL ani EXE. Přímé linkování běžné RTL-SDR knihovny je pro nynější MIT distribuci **BLOCKED** do výslovného rozhodnutí vlastníka. Externí proces je kandidátní hranice, ne automatická právní výjimka.

## Varianty

| Komponenta | Licence a zdroj | Android NDK / descriptor | V4 / V4L | Vyhodnocení |
|---|---|---|---|---|
| Osmocom `rtl-sdr` | GPL-2.0; [upstream](https://github.com/osmocom/rtl-sdr) | Nativní C může být sestavitelné toolchainem, ale projekt neověřil Android FD handoff ani NDK build. | Historie upstream 2.0.3 uvádí Blog V4L podporu; podpora nemění GPL. | **BLOCKED** pro linked MIT distribuci bez licenčního rozhodnutí. |
| RTL-SDR Blog `rtl-sdr-blog` | GPL-2.0; [Blog fork](https://github.com/rtlsdrblog/rtl-sdr-blog) | C může být teoreticky přeložitelné přes NDK; Android USB FD cesta zde není ověřena. Oficiální Windows release je externí binární distribuce. | [Blog release notes](https://github.com/rtlsdrblog/rtl-sdr-blog/releases) popisují V4/R828D i V4L/R828S. | **BLOCKED** pro linked MIT distribuci; vendor EXE/DLL nepřibalovat bez samostatného auditu podmínek. |
| SoapySDR core | Boost Software License 1.0; [SoapySDR](https://github.com/pothosware/SoapySDR) | Portable C++ API; Android NDK build/FD integrace v tomto projektu neověřeny. Vyžaduje device module. | Hardware podpora patří modulům, ne core. | Licence core je permissive, ale sama nedokládá legální/funkční RTL backend. |
| SoapyRTLSDR | MIT wrapper; [SoapyRTLSDR](https://github.com/pothosware/SoapyRTLSDR) | Vyžaduje kompatibilní dependencies; Android FD nepředvedeno. | RTL support pochází z `librtlsdr`. | MIT wrapper neodstraní GPL-2.0 transitive dependency `librtlsdr`. |
| `rtl-sdr-rs` | Deklaruje MPL-2.0; [repo](https://github.com/ccostes/rtl-sdr-rs), [Cargo manifest](https://github.com/ccostes/rtl-sdr-rs/blob/main/Cargo.toml) | Rust/`rusb` není NDK drop-in; veřejná API dokumentace uvádí `open_with_fd`, ale vlastnictví/životnost FD zde nebyly auditovány ani sestaveny. | Dokumentuje Blog V4/R828D; V4L/R828S podpora nepotvrzena. | **Nezvoleno**: README uvádí původ a změny od GPL Osmocom/Blog kódu. Deklarace MPL sama nevyřeší původ/práva; vyžaduje objasnění. |
| libusb | LGPL-2.1-or-later; [libusb](https://github.com/libusb/libusb), [Android notes](https://github.com/libusb/libusb/wiki/Android) | Android USB host permission je potřeba; dokumentace popisuje `libusb_wrap_sys_device` pro existující systémový descriptor. Přesná ownership pravidla závisí na verzi. | Není tuner driver; hardware podpora je ve vyšší vrstvě. | Technicky vhodný transport, ale sám neposkytne licenčně vyřešený RTL driver. LGPL povinnosti by vyžadovaly audit. |
| SoapyAirspy / libairspy | Soapy wrapper MIT; [SoapyAirspy](https://github.com/pothosware/SoapyAirspy); host library obsahuje BSD-3-Clause terms; [airspyone_host](https://github.com/airspy/airspyone_host) | Vyžaduje samostatný nativní/Android audit; FD cesta neověřena. | Jen Airspy, ne RTL-SDR V4/V4L. | Možná permissive alternativa pro jiný hardware po ověření konkrétního release a notices. |
| SoapySDRPlay3 / vendor API | Wrapper MIT; [SoapySDRPlay3](https://github.com/pothosware/SoapySDRPlay3); API z [SDRplay](https://www.sdrplay.com/downloads) | Vendor API dostupnost, platformní a distribuční podmínky nebyly ověřeny. | Jen SDRplay. | **BLOCKED** do přezkoumání vendor SDK/redistribučních podmínek; SDK nebylo přidáno. |
| Externí `rtl_tcp` + nový klient | Upstream `rtl_tcp` je v GPL-2.0 [Osmocom source](https://github.com/osmocom/rtl-sdr/blob/master/src/rtl_tcp.c); klient v projektu neexistuje. | TCP klient nepotřebuje Android USB FD; proces/network bezpečnost a licence konkrétního binárního helperu zůstávají relevantní. | Podpora závisí na přesné instalované RTL-SDR verzi; Blog release uvádí V4/V4L. | Kandidát separace pro MIT aplikaci; neimplementováno a právní otázky nejsou uzavřeny. Helper nepřibalovat. |

## V4 / V4L důkazy

[RTL-SDR Blog release page](https://github.com/rtlsdrblog/rtl-sdr-blog/releases) uvádí Blog V4 (R828D) a V4L (R828S) podporu. [Upstream Osmocom historie](https://github.com/osmocom/rtl-sdr/commits/master/) rovněž zaznamenává Blog V4L podporu. Obě zdrojové řady deklarují GPL-2.0. Technická schopnost a permissive redistribuce jsou oddělené otázky.

Uživatelův hlášený diagnostický text obsahuje `R820T`, zatímco Blog V4L release notes uvádějí V4L tuner R828S. Z názvu tunerového čipu samostatně nevyvozujte model zařízení; potvrďte produktový štítek, USB strings/serial a model v nástroji výrobce.

## Android FD

Po udělení `UsbManager` permission Android `UsbDeviceConnection` poskytuje file descriptor. libusb dokumentuje zabalení existujícího systémového descriptoru pro Android USB host. FD transport je tedy technicky možný ve vhodném stacku; nedokládá ale, že jej `librtlsdr` přijme, že ownership bude bezpečný nebo že jiná RTL implementace má přijatelnou licenci. Projekt nemá Kotlin USB manager, JNI FD metodu ani SDR knihovnu.

Veřejné `rtl-sdr-rs` API dokumentuje `open_with_fd`, ale kód nebyl převzat. Ownership contract nebyl prověřen pro konkrétní připnutý release, NDK build se nezkoušel a V4L podpora nebyla potvrzena. Původ zdrojů a lifecycle musí být vyřešeny před novým posouzením.

## Pokyny pro distribuci

1. Zachovat MIT hlavního projektu a BSD-3-Clause upozornění testovacího fixture.
2. Nekopírovat ani nelinkovat GPL RTL-SDR kód do aplikace bez výslovného rozhodnutí o licenci/distribuci.
3. Při externím helperu nepřibalovat jeho binární soubory ani knihovny bez auditu konkrétních podmínek. Právně posoudit hranici procesu i nového protokolového klienta.
4. Auditovat každý Soapy modul a transitive driver samostatně.
5. Nepřidávat SDRplay ani jiné vendor SDK bez přezkoumání a přijetí jejich platformních/distribučních licencí.

