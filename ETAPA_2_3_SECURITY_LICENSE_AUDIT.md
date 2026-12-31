# Etapa 2.3 – security and license audit

## Licence stav

- **TESTED** — `bash scripts/check-licenses.sh` exit 0. Script ověřil MIT projektovou licenci, BSD-3-Clause notice/attribution fixture a SHA-256 fixture.
- **TESTED** — `git diff -- LICENSE LICENSES.md tests/core/fixtures/BSD-3-Clause-LICENSE.txt tests/core/fixtures/NOTICE.md` nevrátil změny.
- **IMPLEMENTED** — V Etapě 2.3 nebyly přidány knihovny, zdrojový kód, DLL/EXE ani SDK. Zachován stávající MIT projekt a BSD-3-Clause fixture notice.
- **NOT RUN** — právní závěr o rtl_tcp distribuci není součástí tohoto runtime ověření. Aplikace se připojuje k uživatelem samostatně spuštěnému procesu.

## Network boundary

- **IMPLEMENTED** — Aplikace je rtl_tcp TCP klient; rtl_tcp server sama nespouští ani nevystavuje.
- **IMPLEMENTED** — Výchozí endpoint je `127.0.0.1:1234`; vzdálený host lze použít jen po explicitní změně pole v UI.
- **IMPLEMENTED** — Manifest požaduje `INTERNET`; přijímá pouze uživatelsky zadaný endpoint. Nepoužívá discovery ani automatické připojení k LAN.
- **SECURITY LIMITATION** — rtl_tcp protokol nemá autentizaci ani šifrování. Uživatel má připojovat jen důvěryhodný endpoint. Tato etapa nepřidává TLS ani serverovou ochranu.

## Android service/JNI

- **IMPLEMENTED** — Service deklaruje `foregroundServiceType="connectedDevice"` s obecnou a specifickou FGS permission a `CHANGE_NETWORK_STATE`; foreground notification oznamuje připojování, reconnect, chybu a čerstvý příjem.
- **IMPLEMENTED** — Android 13+ požádá o `POST_NOTIFICATIONS` před startem. Při zamítnutí receiver service nespustí.
- **IMPLEMENTED** — Native handle je monotónní opaque token, ne pointer. Registry sdílí session přes `shared_ptr`; shutdown/stop jsou serializovány a JNI obaluje výjimky.
- **IMPLEMENTED** — Kotlin nevolá synchronní síťové JNI operace na main thread. Stop/destroy i snapshot jsou na IO dispatcherech; JNI přenáší jen malé status pole.
- **IMPLEMENTED** — UI nastaví LIVE pouze při streamingu a čerstvých zpracovaných IQ datech. Při ztrátě snapshotu zobrazí ERROR.
- **LIMITATION / NOT VERIFIED** — Kotlin/Android runtime nebylo možné sestavit ani spustit, protože chybí Gradle wrapper i Gradle a není připojeno zařízení. FGS permission chování tak čeká na device verifikaci.

## Kontroly

- `scripts/check-licenses.sh`: exit 0.
- `git diff -- LICENSE LICENSES.md tests/core/fixtures/BSD-3-Clause-LICENSE.txt tests/core/fixtures/NOTICE.md`: prázdný diff.
- `git diff --check`: exit 0, bez whitespace chyb.
- Žádná licence nebyla automaticky přijata.
- Commit ani push nebyl proveden.
