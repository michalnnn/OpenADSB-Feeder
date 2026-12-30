# Dependency and license inventory (Stage 0.4)

This is a candidate audit only. No third-party SDR dependency has been selected; the project `LICENSE` remains MIT. The included test-data fixture is listed separately below. Check the exact release, license files, submodules, build-time tools and transitive dependencies before adopting a runtime dependency.

## Included test data

| File | Source and license | Notice and scope |
|---|---|---|
| `tests/core/fixtures/dump1090-modes1.bin` | `antirez/dump1090` test recording, BSD-3-Clause | The complete license text and attribution/hash notice are preserved beside the fixture. The fixture is test input only and does not add a runtime dependency. |

## Candidate libraries

| Candidate | Source and declared license | Platform/V4/USB evidence | Decision |
|---|---|---|---|
| Osmocom rtl-sdr / librtlsdr | https://github.com/osmocom/rtl-sdr — GPL-2.0-or-later | C/CMake source and current upstream V4 changes; Linux/Windows/macOS source build appears feasible but not verified by this project. Android can use libusb's documented FD path only after integration into librtlsdr's open path is proven. | Do not adopt until project distribution licensing is resolved. |
| RTL-SDR Blog minimal fork | https://github.com/rtlsdrblog/rtl-sdr-blog-minimal — GPL-2.0 COPYING | Explicit V4 LO/input/notch changes; CMake/autotools source. Cross-platform and NDK builds remain unverified. No demonstrated Android permission-FD adapter. | Reference candidate; no adoption. |
| RTL-SDR Blog full fork | https://github.com/rtlsdrblog/rtl-sdr-blog — GPL-2.0 COPYING | V4 support; has additional unrelated modifications. Same build/USB proof gaps. | Avoid over minimal/upstream absent specific feature need; no adoption. |
| rtl-sdr-rs | https://github.com/ccostes/rtl-sdr-rs — MPL-2.0 declared in repository | Repository documents R828D/V4 support and open-by-fd API useful on Android. Rust can target supported desktop/mobile targets in general, but this repository's builds on the four target OSes and its fd ownership semantics have not been independently validated. | Potentially less restrictive alternative; audit provenance and dependency licenses before technical spike. |
| libusb | https://github.com/libusb/libusb — LGPL-2.1-or-later | Upstream states Linux, macOS, Windows and Android support. Android docs show UsbManager permission + `libusb_wrap_sys_device`; desktop backends remain OS-specific under same API. | Plausible transport component, not a tuner driver; LGPL notices/source/relink obligations apply. No version selected. |
| SoapySDR core | https://github.com/pothosware/SoapySDR — Boost Software License 1.0 | Cross-platform SDR abstraction; no project-specific four-OS/Android build evaluated. | Abstraction option, not a concrete RTL V4 backend. |
| SoapyRTLSDR | https://github.com/pothosware/SoapyRTLSDR — MIT | Plugin depends on librtlsdr; V4 depends on the selected librtlsdr and Android permission-FD path is not established by this plugin. | Does not remove GPL or backend integration question. |
| Qt 6 core/UI | https://doc.qt.io/qt-6/licensing.html — LGPLv3/GPLv3/commercial, component-dependent | Qt 6 supports Windows/Linux/macOS configurations; exact kit/version and module support must match target OS. It is not a USB backend. | Allowed only after per-module license review and LGPL compliance plan; do not make Core depend on Qt. |
| Qt HTTP Server module | Same Qt licensing source — GPLv3 for open-source Qt users | Desktop-only server component; not selected. | Avoid while retaining MIT distribution unless a new license decision approves GPL terms. |
| Vue 3 | https://github.com/vuejs/core — MIT | Browser-only framework; platform-neutral static assets. | Candidate, no selection. |
| React | https://github.com/facebook/react — MIT | Browser-only framework; platform-neutral static assets. | Candidate, no selection. |
| Plain TypeScript/Web Components | TypeScript https://github.com/microsoft/TypeScript — Apache-2.0; browser APIs have no app framework dependency | Smallest framework layer; more UI conventions maintained by project. | Candidate, no selection. |
| Leaflet | https://github.com/Leaflet/Leaflet — BSD-2-Clause | Browser map library; tile-provider terms and attribution are separate. | Candidate only; no selection. |

## License implications

- Keep the original application license MIT for this stage.
- LGPL Qt modules can be used only with applicable LGPLv3 compliance, including user ability to replace/relink the library and notices/source obligations. Static/dynamic packaging details need release-specific legal review.
- GPL-only Qt modules and GPL librtlsdr may impose copyleft obligations on combined distributions. Do not treat the MIT root license as overriding dependency terms.
- libusb LGPL-2.1-or-later is a separate obligation from librtlsdr's GPL license.
- MPL-2.0 rtl-sdr-rs is file-level copyleft, but its source history and transitive licenses still need review; do not infer permissive status solely from repository badge.
- React/Vue/Leaflet and map tile/service assets have independent licenses/terms. Review the exact version and provider before packaging.
- A network/service process boundary is an architecture choice, not a guaranteed license workaround.

No dependency approval or final backend choice is made by this document.
