# Etapa 2.0 – Security and license audit

## License results

- The project `LICENSE` remains MIT. No change was made to `LICENSE`, `LICENSES.md`, the BSD-3-Clause notice, or the fixture license text.
- The exact command `bash scripts/check-licenses.sh` was run with the Git for Windows bash executable after a sandbox retry; it printed `Project MIT license and BSD-3-Clause fixture notices verified.` and exited **0**.
- `git diff -- LICENSE LICENSES.md tests/core/fixtures/NOTICE.md` produced no output.
- The new adapter is project-authored C++ and adds no third-party library, SDK, DLL, EXE, or copied rtl_tcp source.
- rtl_tcp is an independently installed external process. Process separation alone is not a legal conclusion about license compatibility or distribution. The project does not bundle it; review distribution and user instructions with counsel before making legal claims.

## Network and runtime security

- Adapter default endpoint is `127.0.0.1:1234`; remote endpoints require explicit constructor arguments.
- Read requests are capped at 64 KiB of IQ bytes, converted in bounded blocks, and have a 100 ms timeout. The protocol client's header and socket operations have finite timeouts.
- Stop requests cancel a pending read; the loopback tests verified bounded cancellation and recovery after a peer disconnect.
- rtl_tcp itself provides no transport encryption or authentication. A non-loopback server can expose receiver control/IQ data to the network. The adapter does not create, launch or configure the server, and the application currently has no endpoint UI or authorization layer.
- No HTTP/WebSocket service exists, so localhost binding/authentication for those services remains future work.
- No credentials, signing keys, or network tokens were added. Existing capture data was read only.

## Checks and limitations

- License script: **TESTED**, exit 0.
- `git diff --check`: **TESTED**, exit 0 at the time checked; run again after documentation edits.
- No dependency/license acceptance or installation occurred.
- This is a technical repository review, not legal advice. It does not resolve obligations for a user's separately installed rtl_tcp binary.