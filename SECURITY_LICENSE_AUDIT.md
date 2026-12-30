# Security and license audit — Etapa 1.4

## License status

- The project `LICENSE` remains unchanged relative to `HEAD`: `git diff --exit-code -- LICENSE` returned 0 and `git status --short -- LICENSE` was empty. Project license remains MIT.
- The IQ fixture's SHA-256 was rechecked as `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094` (713,736 bytes). `tests/core/fixtures/NOTICE.md` and `BSD-3-Clause-LICENSE.txt` are present. The notice identifies source, checksum, test-only scope and redistribution conditions.
- No Etapa 1.4 runtime dependency was added. C++ core/CMake has no external C++ library dependency. Existing Android dependencies are AndroidX Compose/activity/lifecycle, Kotlin coroutines and AndroidX test runner/JUnit as declared in `app/build.gradle.kts`.
- Qt 6 remains optional and not installed. Its module/license choice has not been made or verified for distribution. No SDR library/backend was added. Existing license candidates in `LICENSES.md` remain analysis only.
- Existing CI actions are `actions/checkout@v4`, `actions/setup-java@v5`, `gradle/actions/setup-gradle@v4` and `actions/upload-artifact@v4`. Etapa 1.4 did not add or change an action. They are version tags rather than immutable commit SHAs, which remains a supply-chain hardening choice for a later approved change.

## Security checks actually run

| Check | Status | Command | Result |
|---|---|---|---|
| MIT license unchanged | TESTED | `git diff --exit-code -- LICENSE` and `git status --short -- LICENSE` | Exit 0; no project-license change. |
| Fixture integrity | TESTED | `Get-FileHash tests/core/fixtures/dump1090-modes1.bin -Algorithm SHA256` and `Get-Item` | Hash and length match the notice. |
| Known credential patterns | TESTED | `rg -n --hidden --glob '!.git/**' --glob '!tests/core/fixtures/*.bin' '(-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----|gh[pousr]_[A-Za-z0-9]{20,}|AKIA[0-9A-Z]{16})' .` | Exit 1, no matches for these patterns. This is limited and is not a comprehensive secret scanner. |
| Common binary/package/private-keystore extensions | TESTED | `rg --files --hidden --glob '!.git/**'` followed by extension filtering | No `.exe`, `.dll`, `.so`, `.dylib`, `.apk`, `.aab`, `.class`, `.keystore`, `.jks`, `.p12` or `.pfx` files found. |
| Workflow permissions and command flow | IMPLEMENTED | Static review of `.github/workflows/android.yml` | `contents: read`; SDK install failures propagate; no workflow license acceptance or suppression. Hosted execution NOT RUN. |
| Full licensed dependency/SBOM/secret scan | NOT RUN | No maintained scanner invoked | No scanner was installed or added. The regex scan cannot establish that the repository contains no secret of any kind or validate every transitive package license. |

The official [GitHub runner image setup script](https://github.com/actions/runner-images/blob/main/images/ubuntu/scripts/build/install-android-sdk.sh) accepts Android SDK licenses while constructing the hosted image. The repository workflow does not. If project policy forbids even an external runner image's preacceptance, the hosted Ubuntu image requires a separate owner decision before use; see [CI_VERIFICATION_REPORT.md](CI_VERIFICATION_REPORT.md).

## Git and file handling

Branch remains `develop`; HEAD remains `f006328`. Existing work from prior stages remains in the working tree. No commit, push, merge, installer, elevated operation or history rewrite was performed. `git diff --check` returned 0 with only line-ending conversion notices. The Stage 1.4 changes add source checks/regressions and reports; they do not contain binary build artifacts.

## Remaining risks

- There is no comprehensive secret scanner or generated SBOM. The limited patterns above have known blind spots.
- GitHub Actions references are tag-pinned, not commit-pinned. No reference was changed in this stage.
- The actual transitive dependency license inventory was not regenerated from a successful Android/Qt dependency resolution because Gradle and Qt are unavailable.
- No build or test result establishes runtime safety. Windows, C++, Android, Qt, hosted CI and SDR hardware remain unverified.
