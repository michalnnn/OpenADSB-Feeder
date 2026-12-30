# Security Policy

## Supported versions

The project is pre-release and has no supported release version yet. Security fixes should target the current `develop` branch and be included in a release when releases begin.

## Reporting a vulnerability

Please do not publish exploit details, receiver credentials, private keys, or sensitive logs in a public issue. If GitHub private vulnerability reporting is enabled for this repository, use the repository's **Security → Report a vulnerability** flow. Otherwise contact a maintainer privately through a verified channel listed in the repository profile and ask for a secure reporting route. Do not send secrets to an unverified address.

Include the affected commit/version, platform, impact, and a minimal reproduction that contains no real credentials or private receiver data. Maintainers will acknowledge reports when practical, coordinate a fix, and agree on disclosure timing with the reporter.

## Security expectations

- No HTTP server, login flow, user store, remote control endpoint or SDR backend is implemented. The current Android app is a DEMO; do not treat it as a receiver or network service.
- Web and network services must bind to localhost by default; remote access requires explicit opt-in and authenticated administration.
- Never commit tokens, passwords, signing keys, keystores, local config files, personal receiver coordinates, or raw captures containing sensitive data.
- Validate network input, bound memory/queues, and keep USB/native lifetime handling explicit.
- Do not include proprietary FR24 code or undocumented FR24 protocol behavior.
