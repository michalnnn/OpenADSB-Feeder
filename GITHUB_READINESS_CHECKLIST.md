# GitHub readiness checklist

| Check | Status | Finding |
|---|---|---|
| MIT project license preserved | IMPLEMENTED | `LICENSE` unchanged |
| Third-party dependency/license changes | TESTED | No dependencies added; existing Gradle declarations unchanged |
| Android/C++ workflow source | IMPLEMENTED | Android job retained; Linux/Windows CMake/CTest matrix added |
| GitHub Actions execution for current changes | NOT RUN | No push/PR performed; local changes have not been tested on runners |
| Android and C++ build verification | NOT RUN | Required local toolchains unavailable |
| Instrumented Android tests | NOT RUN | No local Android SDK/device/emulator |
| Secret/private-key/token and absolute user-path scan | TESTED | No matching patterns or Windows user-profile paths found in project files |
| Build artifact/keystore scan | TESTED | No APK/AAB/native binary/keystore artifacts found |
| README/support claims | IMPLEMENTED | Updated to mark partial DF17, manual station UI and all unsupported features accurately |
| SDR compatibility matrix | IMPLEMENTED | `SDR_COMPATIBILITY_MATRIX.md`; no hardware support claimed |
| Report set | IMPLEMENTED | Overnight, platform readiness, test results, SDR matrix and checklist files added |
| Commit/push/release | IMPLEMENTED | None performed |
| Public release readiness | BLOCKED | Must first build/test on supported runners, review current C++/Kotlin changes and resolve SDR license/backend decisions |

## Human review still required before publication

- Review the new C++ DF17 parser and Android SQLite/JNI code after builds and test runs become available.
- Trigger and inspect GitHub Actions on a PR or other approved remote run.
- Decide whether and how to distribute a GPL RTL-SDR backend, or select a reviewed alternative.
- Keep Android, Qt desktop, web/admin and network output claims limited to the currently implemented and verified scope.
