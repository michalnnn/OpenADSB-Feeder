# Multiplatform readiness report

This report distinguishes source structure from compiled or hardware-supported products. No build is claimed unless explicitly marked.

| Platform/area | Status | Current evidence and gap |
|---|---|---|
| Android Compose demo | IMPLEMENTED | Dashboard and manual station setup source exist; no APK built in this environment |
| Android manual station persistence | IMPLEMENTED | One private SQLite station table and JNI numeric validation; migration/backup policy and runtime tests remain |
| Android shared C++ integration | IMPLEMENTED | Android CMake adds `core` and `sdr`; JNI calls station validation; not compiled locally |
| Android USB/SDR receiver | PLANNED | No USB permission flow or concrete backend |
| Android GPS/map station input | PLANNED | Manual input only |
| Android app build | NOT RUN | JDK, Gradle and Android SDK unavailable locally |
| Linux portable C++ target | IMPLEMENTED | Root CMake target and tests exist; Linux CI configuration exists but has not run |
| IQ/DF17 software path | IMPLEMENTED | Unsigned IQ conversion, streaming preamble/PPM slicing, CRC validation and tracker handoff; tests not run |
| Linux C++ build | NOT RUN | No local compiler/CMake and remote CI not triggered |
| Windows portable C++ target | IMPLEMENTED | Root CMake target and Windows CI configuration exist; not run |
| Windows C++ build | NOT RUN | No local compiler/CMake and remote CI not triggered |
| macOS portable C++ source | IMPLEMENTED | C++17 source is platform-neutral and a macOS CMake matrix leg is configured |
| macOS build | NOT RUN | No macOS runner used |
| Qt desktop application | IMPLEMENTED | Optional Widgets shell with raw IQ file replay linked to `openadsb_core`; Qt/CMake are unavailable locally, so it is unbuilt and has no live receiver backend |
| Web administration/API | PLANNED | No HTTP server, web client or authentication implementation |
| Network feeder outputs | PLANNED | No Beast, SBS/BaseStation, AVR or JSON output code |
| RTL-SDR backend | BLOCKED | No driver selected; GPL distribution and V4/Android FD questions remain |
| Non-RTL SDR backends | PLANNED | No backend source or vendor SDK included |
| Aircraft tracking | IMPLEMENTED | Bounded source-level tracker and global airborne CPR; C++ test source not run |
| Live aircraft map | PLANNED | Qt shell plots positions from imported IQ files on a coordinate grid; no live receiver or geographic basemap |

## Build configuration available

- Root CMake builds `openadsb_core` and CTest checks outside Android.
- Android's existing Gradle/CMake integration adds the same core and SDR interface targets.
- GitHub Actions has a C++ `ubuntu-latest`/`windows-latest` matrix and the existing Android build job. Neither workflow has been run for these local changes.
- The MIT license and existing Android dependency declarations are unchanged.

## Readiness conclusion

The repository has a source-level cross-platform C++ foundation, not four complete platform applications. No platform is BUILD VERIFIED by this work. Android remains the only application UI, and it is a demo with local manual station settings. See `BUILDING.md` and `TEST_RESULTS.md` for exact commands and unavailable tools.
