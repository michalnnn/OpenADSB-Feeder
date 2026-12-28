# Risks

## Platform and product risks

- **Toolchain blocker:** Stage 0.3 found missing JDK/Android SDK/NDK/CMake/Gradle/ADB and a missing Wrapper. Installation awaits user approval of the Temurin and Android SDK/Studio terms. No build result is available.
- **Windows 10 lifecycle:** Current Qt docs state Qt 6.12 is the last Qt series supporting Windows 10. Choosing a later Qt may silently drop a required platform. Pin a Qt series that covers the declared OS matrix.
- **Cross-platform USB is not one backend:** Android requires a permission-granted UsbDeviceConnection descriptor and strict Kotlin/native ownership. Desktop Windows, Linux and macOS have independent device APIs, permissions and packaging. A shared SDR contract is feasible; implementation is not assumed identical.
- **RTL-SDR Blog V4 support:** R828D needs V4-specific tuning/input/notch behavior. Candidate libraries must be tested with physical V4 hardware on each platform.
- **MIT and GPL conflict:** upstream librtlsdr and RTL-SDR Blog forks declare GPL-2.0/or-later or GPL-2.0. Do not link or vendor them until the distribution license decision is made. Process separation is not an automatic workaround.
- **Qt licenses:** many Qt modules are LGPLv3/GPLv3; some modules are GPL-only. The Qt HTTP Server module is specifically GPLv3 for open-source Qt users in current docs. Do not choose it for MIT distribution without a license decision.
- **Rust alternative:** rtl-sdr-rs declares MPL-2.0, advertises V4 and Android fd support, but dependency provenance, actual platform builds, fd ownership and exact semantics remain unverified.
- **Web remote access:** LAN exposure can reveal aircraft/location and admin controls. Start localhost-only; explicit remote access needs auth, CSRF/origin checks, TLS and bounded API controls. Never auto-open firewall/router ports.
- **Map assets:** frontend license does not grant map tile use rights. Tile provider attribution, rate limits, privacy and offline availability must be reviewed separately.
- **Protocol compatibility:** FR24 docs describe beast-tcp and avr-tcp; standalone decoders are instructed to use avr-tcp. Implement only documented formats and verify with official receiver software.
- **Data correctness:** decoding, CPR and aircraft state do not exist. Bad CRC handling, CPR pairing, stale position aging and malformed input need tests before operational claims.

## Current limitations

Current implementation remains Android DEMO + JNI test marker only. No desktop, web, SDR, decoder, network server, CMake multi-platform target, or installation has been completed.
