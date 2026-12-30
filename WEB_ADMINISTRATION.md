# Web administration status and security requirements

No web client, HTTP server, login flow, user store, session handling or LAN listener is implemented. This document records requirements for a future implementation, not current capabilities.

Any future server must bind only to loopback by default. LAN access must be off until an explicit user action, with no UPnP, router port forwarding or automatic firewall changes. Mutating receiver/output/settings APIs and WebSocket sessions must require authentication. Implement role checks, CSRF/origin protection appropriate to the auth model, request/rate limits, audit events and redaction of secrets before enabling remote controls.

Candidate routes and deployment choices are in `docs/WEB_INTERFACE.md`. The open-source Qt HTTP Server module has GPL licensing implications; it has not been selected. Do not expose SDR controls until authentication and authorization have been implemented and tested.
