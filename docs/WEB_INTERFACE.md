# Web interface proposal

## Host and shared services

The desktop process hosts a local HTTP server and WebSocket endpoint beside the Qt UI. Both call the same `ApplicationServices`, configuration store, aircraft repository and receiver state. The browser UI is a second presentation surface; it never speaks directly to the decoder or USB backend.

## Initial API shape (not implemented)

- `GET /api/v1/status`: receiver/device state, uptime and server state.
- `GET /api/v1/config`: redacted config view.
- `PUT /api/v1/config`: validate and persist receiver/network settings; admin authorization required.
- `GET /api/v1/aircraft`: snapshot with ICAO, callsign, position, altitude, speed, timestamp and validity flags.
- `GET /api/v1/stats`: frame counts, rates and error/drop counters.
- `GET /api/v1/diagnostics`: bounded log/health summary; do not expose secrets.
- `WS /api/v1/stream`: typed events such as aircraft update/remove and stats/status snapshots.

Exact schema, authentication mechanism, endpoint compatibility/versioning and ports are later decisions. The endpoint contract should reuse the core domain DTOs and have protocol-level tests.

## Browser framework options

Do not select a framework yet. Candidate directions:

- **Vue 3 (MIT):** approachable component model and progressive adoption; reasonable for a compact settings/dashboard UI.
- **React (MIT):** large ecosystem and broad hiring/community support; more choices to pin and audit.
- **Plain TypeScript/Web Components:** few runtime dependencies and small static assets; requires more hand-written state/component conventions.

For maps, Leaflet is a possible small option under BSD-2-Clause; map tile providers have separate terms, attribution, rate limits and data-use policies. Do not bundle third-party map tiles or assume internet access. Define a provider abstraction and leave the default/offline map policy open.

## Security model

- Bind to `127.0.0.1`/`::1` by default. Do not bind wildcard interfaces or open firewall/router ports automatically.
- LAN exposure requires an explicit settings action and clear warning, with authenticated admin/config writes, authenticated WebSocket, origin allowlist, CSRF protection, request limits and rate limits.
- Use TLS for untrusted networks; no password/token shipped as a default constant. Store credentials in OS-protected storage and never log secrets.
- Make read-only telemetry separate from admin changes. Revoke active sessions when credentials/config change.
- Apply host firewall rules only through an explicit user action; no automatic firewall changes.

The HTTP server implementation is not chosen. Qt's Qt HTTP Server module is listed as GPL-3.0 for open-source Qt users in current Qt licensing documentation; a MIT project must not pull it in without a separate license decision. Evaluate a separate permissively licensed cross-platform server or a user-approved license plan later.
