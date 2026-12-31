# Etapa 2.4 Security and License Audit

## Licensing

- **MIT project license:** preserved. The project license checker completed with exit 0 and printed: `Project MIT license and BSD-3-Clause fixture notices verified.`
- **BSD-3-Clause IQ fixture notice:** preserved at `tests/core/fixtures/NOTICE.md`; checker passed.
- `LICENSE`, `LICENSES.md` and the fixture notice do not appear in the modified tracked paths.
- No GPL/AGPL code, proprietary SDK or new third-party dependency was added in Etapa 2.4.
- No Android SDK license was accepted in this stage; no `sdkmanager --licenses` or installer command was run. Existing installed SDK components were used.

## Android service and network

- Manifest includes `INTERNET`, `FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_CONNECTED_DEVICE` and `POST_NOTIFICATIONS`.
- `ReceiverService` is not exported and declares `foregroundServiceType="connectedDevice"`.
- On the AVD, Android presented its notification permission dialog; after Allow, package manager showed `POST_NOTIFICATIONS: granted=true`.
- Default receiver host is loopback `127.0.0.1`, port 1234. No automatic public/LAN endpoint or admin listener was introduced.
- The rtl_tcp connection is plain TCP and rtl_tcp itself does not establish an authenticated or encrypted channel. A user-configured non-loopback server must be treated as an explicit trust/network-security choice; the current local test did not connect to one.
- Android USB RTL-SDR receiving is not implemented and is not claimed.

## Integrity checks

- `scripts/check-licenses.sh`: exit 0.
- `git diff --check`: exit 0; Git printed only LF-to-CRLF conversion advisories for existing files.
- No commit, push, branch switch, reset, clean or license acceptance was performed.
