# SDR compatibility matrix

Status terms are limited to `IMPLEMENTED`, `BUILD VERIFIED`, `TESTED`, `HARDWARE VERIFIED`, `PLANNED`, `BLOCKED` and `NOT RUN`. No device family below has a concrete backend in this repository.

| SDR family | Windows | Linux | macOS | Android | License / reason |
|---|---|---|---|---|---|
| Common C++ SDR device/backend API | IMPLEMENTED | IMPLEMENTED | IMPLEMENTED | IMPLEMENTED | Header-only contract; no device implementation |
| RTL-SDR RTL2832U / V3 | BLOCKED | BLOCKED | BLOCKED | BLOCKED | Candidate driver licensing/distribution decision pending |
| RTL-SDR Blog V4 / R828D | BLOCKED | BLOCKED | BLOCKED | BLOCKED | V4-specific driver confirmation and GPL distribution decision pending; Android FD path unproven |
| SDRplay RSP1A/RSP1B/RSP2/RSPduo/RSPdx | BLOCKED | BLOCKED | BLOCKED | BLOCKED | Proprietary SDK terms/platform redistribution not approved or evaluated in this project |
| Airspy R2/Mini/HF+ | PLANNED | PLANNED | PLANNED | PLANNED | No backend/SDK selected or built |
| HackRF One | PLANNED | PLANNED | PLANNED | PLANNED | No backend selected or built |
| SoapySDR | PLANNED | PLANNED | PLANNED | PLANNED | Abstraction candidate only; module and transitive licenses remain to be checked |
| LimeSDR | PLANNED | PLANNED | PLANNED | PLANNED | No backend/SDK selected or built |
| USRP | PLANNED | PLANNED | PLANNED | PLANNED | No backend/SDK selected or built |

## Build and hardware evidence

| Check | Status | Result |
|---|---|---|
| Generic SDR interface compile | NOT RUN | CMake/compiler unavailable |
| Backend compile on Windows/Linux/macOS/Android | NOT RUN | No backend source exists |
| RTL-SDR V4 hardware test | NOT RUN | No backend and no connected hardware |
| Any other SDR hardware test | NOT RUN | No backend and no connected hardware |

Previously audited candidate licenses and source repositories are listed in `LICENSES.md`. No vendor SDK or driver was downloaded, added or licensed. The Android design still needs proof of permission, descriptor ownership, stop/detach/reconnect behavior for the selected backend before any compatibility claim.
