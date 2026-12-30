# API status

There is no HTTP or WebSocket API implementation. This file must not be read as a claim that the routes exist.

The proposed versioned route shape is documented in `docs/WEB_INTERFACE.md`: status, receiver control, devices, station, aircraft, statistics, outputs, users and system settings under `/api/v1`, with live events under `/api/v1/events`. Request/response DTOs, authentication, error codes, compatibility promises and transport are not finalized.

When implemented, API tests must exercise authorization, validation, lifecycle errors, bounded request handling and event serialization against actual service behavior. No secrets or synthetic aircraft data should be exposed as live receiver output.
