# Contributing to OpenADSB Feeder

Thanks for helping build an independent, cross-platform ADS-B receiver. The project is early-stage: the Android app is a clearly labeled demo; the portable C++ core contains station calculations, partial DF17 decoding, airborne CPR, a bounded tracker and a basic 2 MS/s software demodulator. No concrete SDR capture backend or desktop/web target is implemented.

## Before you start

- Read `ARCHITECTURE.md`, `ROADMAP.md`, and `LICENSES.md`.
- Keep platform APIs and UI frameworks out of the portable C++ core.
- Do not add a driver, decoder, binary blob, or copied source without recording its source, exact license and platform support.
- Do not add GPL dependencies to the MIT project without a separate project licensing decision.
- Keep Android USB permission and connection ownership in the Android adapter design.
- Open an issue or discussion for major architecture, protocol, dependency, or license changes before implementation.

## Development workflow

1. Fork the repository and create a topic branch from `develop`.
2. Make a focused change and document externally visible behavior.
3. Run the relevant checks available for the touched target. Never report a build/test as passing unless it actually ran.
4. Update docs and license inventory when behavior, dependencies, supported platforms or risks change.
5. Open a pull request against `develop` with a summary, test commands/results, platform tested, and any known limitations.

`main` is intended for reviewed release snapshots; `develop` is the integration branch. This policy may be adjusted by maintainers before the first public release.

## Code and tests

- Use C++17 for the portable core; use Kotlin/Compose for Android application and lifecycle code.
- Keep Core tests deterministic and independent of USB hardware. Hardware tests must state the exact receiver/host platform.
- Run `cmake -S . -B build/core -DBUILD_TESTING=ON`, `cmake --build build/core --config Release`, and `ctest --test-dir build/core --build-config Release --output-on-failure` when CMake and a C++17 compiler are available.
- Use explicit units, validity flags, bounded queues and clear thread/lifetime contracts.
- Do not add generated build outputs, credentials, personal receiver/location data, or proprietary feeder code.
- Follow existing naming and formatting in each language; avoid unrelated rewrites.

## Pull request checklist

- [ ] Scope and architecture are clear.
- [ ] No secrets, private data, generated binaries or unlicensed third-party code are included.
- [ ] Relevant tests/builds were run and their actual results are stated (or marked not run with a reason).
- [ ] Docs, supported platform claims and `LICENSES.md` are updated where needed.
- [ ] User-facing demo states are not presented as functional SDR reception.
