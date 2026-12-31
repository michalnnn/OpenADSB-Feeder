# GitHub release readiness checklist

Current candidate: v0.1.0-alpha.1. This checklist records the release preparation state; GitHub CLI is not installed locally, so the final GitHub Release asset step requires manual completion if no supported authenticated tool is available.

| Check | Status | Finding |
|---|---|---|
| MIT project license | TESTED | scripts/check-licenses.sh verifies MIT and BSD-3-Clause fixture notices |
| Public IQ fixture | TESTED | Fixture hash and notices pass the repository license script |
| Source and docs review | TESTED | Etapa 2.0–2.4 changes reviewed; current limits are documented |
| Credential-pattern scan | TESTED | No PEM private key, common GitHub token, AWS access ID or Google API key patterns found in release candidates |
| Build/capture/local config exclusion | TESTED | .gitignore excludes build output, APKs, captures/ and local.properties; capture is not tracked |
| Windows Release CMake | BUILD VERIFIED | Configure/build exit 0 |
| Windows CTest | TESTED | 3/3 passed |
| Android NDK/APK | BUILD VERIFIED | Four ABIs; APK versionName 0.1.0-alpha.1 |
| Android instrumentation | TESTED | 8/8 on Android 17 / API 37 emulator |
| Android JVM unit tests | NOT RUN | testDebugUnitTest NO-SOURCE |
| Android lint | TESTED | 6 warnings, 0 errors |
| Physical Android/RTL-SDR | NOT RUN | No physical device or live rtl_tcp/SDR session used |
| Remote tag/release conflict | TESTED | No remote v0.1.0-alpha.1 tag; GitHub Releases API returned 404 for this version |
| GitHub CLI | NOT RUN | gh executable is not installed; no release was created by this checklist |
| GitHub pre-release asset | PLANNED | GitHub CLI is unavailable; upload the renamed APK and RELEASE_NOTES.md from the GitHub release page after branch/tag publication |

The release artifact is a debug-signed APK and is not suitable for Play Store or production distribution. If GitHub CLI remains unavailable, publish the branch and tag, then create a GitHub pre-release manually and upload OpenADSB-Feeder-0.1.0-alpha.1-android.apk with RELEASE_NOTES.md.
