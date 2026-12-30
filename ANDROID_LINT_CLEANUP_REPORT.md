# Android Lint Cleanup and Verification

Date: 2026-12-30  
Branch: `develop`

## Summary

- Added explicit legacy backup rules for Android 8–11 and Android 12+ extraction rules for cloud backup and device-to-device transfer.
- Preserved `android:allowBackup="false"`.
- Kept all dependency versions unchanged. The five `GradleDependency` warnings remain because Lint's newer-version suggestions do not establish compatibility with this project's pinned Android toolchain.
- Did not add an application icon: there is no suitable artwork in `app/src/main`.
- Final results: `assembleDebug` **PASS**, `connectedDebugAndroidTest` **PASS (5/5)** on an existing local AVD, and `lintDebug` **PASS (0 errors, 6 warnings)**.

## Starting tree and scope

The active branch was `develop`. The workspace already contained many unrelated uncommitted changes from earlier stages. They were preserved. No reset, restore, clean, commit, or push was run.

The current app baseline was AGP 8.7.3, Kotlin 2.0.21, Gradle 8.9, `compileSdk` 35, JDK 17, NDK 27.0.12077973, and Android CMake 3.22.1. `app/build.gradle.kts` was not changed in this cleanup.

## Environment discovered

| Component | Found version/path | Result |
|---|---|---|
| Windows | Windows 11 x64 | FOUND |
| JDK | Temurin 17.0.21.1, `C:\Program Files\Eclipse Adoptium\jdk-17.0.21.10002-hotspot` | FOUND |
| Gradle | 8.9, `C:\Gradle\gradle-8.9\bin\gradle.bat` | FOUND; used directly |
| Gradle Wrapper | No `gradlew.bat` or `gradle/wrapper/gradle-wrapper.properties` in the project | MISSING; not required for these local runs |
| Android Gradle Plugin | 8.7.3, declared in root `build.gradle.kts` | FOUND |
| Kotlin Gradle plugin | 2.0.21, declared in root `build.gradle.kts` | FOUND |
| Android SDK | `C:\Users\uzivatel\AppData\Local\Android\Sdk` | FOUND |
| SDK Platform | API 35 | FOUND |
| Build Tools | 34.0.0 | FOUND |
| NDK | 27.0.12077973 | FOUND |
| Android CMake | 3.22.1 | FOUND |
| ADB | 1.0.41, platform-tools 37.0.3 | FOUND |
| SDK Command-line Tools / `sdkmanager` | No `cmdline-tools` directory | MISSING; not needed by these builds because the pinned SDK packages were already installed |
| Android device | `Medium_Phone_API_37.0`, reported by tests as `sdk_gphone64_x86_64 - 17` | AVD used; no physical device was connected |

Gradle initially could not create a lock under the default user Gradle home from the restricted process. `gradle --version` succeeded with a temporary Gradle home. The requested build tasks then ran with the existing user cache and installed SDK. Environment variables were set only in each PowerShell process; no persistent environment configuration was changed.

The SDK `licenses` directory contained `android-sdk-license` and `android-sdk-preview-license` files. No `sdkmanager --licenses`, install command, or license acceptance was run. The successful build confirms that the already installed packages needed for these tasks were usable; it does not assert acceptance for uninstalled packages.

## Dependency compatibility review

The Lint `GradleDependency` detector reports that newer versions exist; it does not certify that an update works with the project's complete pinned toolchain. The existing versions built and the existing instrumentation tests passed, so no dependency was changed in this lint cleanup.

| Dependency | Current | Lint suggestion | Decision |
|---|---:|---:|---|
| Compose BOM | 2024.12.01 | 2026.12.00 | Retained. Compose's official setup guide says Compose 1.12.0 requires `compileSdk` 37 and AGP 9. The project is intentionally pinned to API 35 and AGP 8.7.3; the exact mapping from Lint's 2026.12.00 BOM suggestion to that Compose release was not established here, so changing the BOM would be unverified. |
| `androidx.activity:activity-compose` | 1.10.0 | 1.13.1 | Retained. No incompatibility with the current toolchain was established from the advisory, but the suggested exact version was not tested in this project. The current version builds. |
| `androidx.lifecycle:lifecycle-runtime-ktx` | 2.8.7 | 2.11.1 | Retained. No incompatibility was established, but the suggested exact version was not tested in this project. The current version builds. |
| `androidx.test:runner` | 1.6.2 | 1.7.0 | Retained. The AndroidX Test release page lists 1.7.0 as stable; no update was needed to make the current five tests pass. |
| `androidx.test.ext:junit` | 1.2.1 | 1.3.0 | Retained. The AndroidX Test release page lists 1.3.0 as stable; the current version passed all five tests on the AVD. |

AGP 8.7's release notes specify support for API 35, Gradle 8.9, JDK 17, and NDK 27.0.12077973. The project pins CMake 3.22.1 and Build Tools 34.0.0, and the final build successfully used those components. See [AGP 8.7 release notes](https://developer.android.com/build/releases/agp-8-7-0-release-notes), [AGP API-level compatibility](https://developer.android.com/build/releases/about-agp), [Compose setup and compiler compatibility](https://developer.android.com/develop/ui/compose/setup-compose-dependencies-and-compiler), [AndroidX Activity release notes](https://developer.android.com/jetpack/androidx/releases/activity), [AndroidX Lifecycle release notes](https://developer.android.com/jetpack/androidx/releases/lifecycle), and [AndroidX Test releases](https://developer.android.com/jetpack/androidx/releases/test).

## Backup rules and application icon

`AndroidManifest.xml` still has `android:allowBackup="false"`. It now points to:

- `@xml/backup_rules` through `android:fullBackupContent`, covering Android 8–11.
- `@xml/data_extraction_rules` through `android:dataExtractionRules`, covering Android 12+ cloud backup and device-to-device transfer separately.

Both files exclude the app's internal files, root and external-file domains. The Android 12+ rules also exclude device-protected root/files domains. Android requires file paths, rather than a directory path, for database and shared-preference domains. The app currently uses a single SQLite database named `openadsb_feeder.db`; both rule files exclude that database and its `-journal`, `-wal`, and `-shm` sidecars. No SharedPreferences or DataStore use was found in the app source, so no preference file name exists to exclude. If the app starts writing preferences or adds a database with another name, its exact file names must be added to both rule files before those values are treated as non-transferable.

The Android backup guide documents the separate Android 12+ cloud and device-transfer sections and the supported storage domains: [Back up user data with Auto Backup](https://developer.android.com/identity/data/autobackup). Lint no longer reports `DataExtractionRules` after both modern and legacy references were added.

No image, vector, or other approved artwork exists under `app/src/main`; an icon was not invented. `MissingApplicationIcon` remains an intentional warning. The safe next step is to obtain approved project artwork and then add launcher/adaptive icon resources.

## Commands and actual results

Commands below were run from the project root. For Gradle commands, the process environment had:

```powershell
$env:JAVA_HOME='C:\Program Files\Eclipse Adoptium\jdk-17.0.21.10002-hotspot'
$env:ANDROID_HOME='C:\Users\uzivatel\AppData\Local\Android\Sdk'
$env:ANDROID_SDK_ROOT=$env:ANDROID_HOME
```

### APK and native build

```powershell
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon assembleDebug
```

**PASS** — `BUILD SUCCESSFUL`; CMake configured and built `arm64-v8a`, `armeabi-v7a`, `x86`, and `x86_64`; the debug APK was produced at `app/build/outputs/apk/debug/app-debug.apk`.

`aapt dump xmltree app/build/outputs/apk/debug/app-debug.apk AndroidManifest.xml` confirmed the packaged manifest keeps `allowBackup=false` and contains references to both backup-rule resources. `aapt dump resources` confirmed both XML resources are packaged.

Gradle printed a non-fatal SDK processing warning: its SDK parser understands XML schema through version 3 while an installed SDK metadata file uses version 4. The build still completed successfully.

### Connected Android instrumentation tests

The first attempt found no connected device. An already installed `Medium_Phone_API_37.0` AVD was then started headlessly and connected to an isolated ADB server on port 5039. No SDK package was installed.

```powershell
$env:ANDROID_ADB_SERVER_PORT='5039'
$env:ADB_SERVER_PORT='5039'
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon connectedDebugAndroidTest
```

**PASS** — Gradle reported `Finished 5 tests`. The fresh XML report `app/build/outputs/androidTest-results/connected/debug/TEST-sdk_gphone64_x86_64 - 17-_app-.xml` records **5 tests, 0 failures, 0 errors, 0 skipped** on `sdk_gphone64_x86_64 - 17`:

- `nativeCoreLocationLinkSelfTestReturnsMarker`
- `nativeCoreValidatesStationCoordinates`
- `manualStationPersistsAndLoadsAsUserVerified`
- `nativeCoreLinkFailureReturnsAnErrorWithoutSaving`
- `manualSaveRequiresExplicitConfirmationAndValidCoordinates`

These are emulator results, not physical-device or SDR hardware verification.

### Android Lint

```powershell
& 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon lintDebug
```

**PASS** — Lint 8.7.3 reported **0 errors and 6 warnings**. `app/build/reports/lint-results-debug.html` and the matching XML report were read after the successful task.

| Severity | Count | Remaining findings |
|---|---:|---|
| Errors | 0 | None |
| Warnings | 5 | The five `GradleDependency` suggestions listed above |
| Warnings | 1 | `MissingApplicationIcon`; no suitable project artwork exists |
| `DataExtractionRules` warnings | 0 | Cleared by explicit legacy and Android 12+ rules |

### Working tree and licenses

`git diff --check` exited `0`; Git printed only line-ending conversion notices for pre-existing modified files. `LICENSE` was not changed. No third-party notices or dependencies were changed. No commit, push, or Git history operation was performed.

## Remaining work

- Obtain approved artwork before adding an application icon.
- Review newer dependency versions in a separate planned dependency update; this cleanup did not alter them.
- Re-run connected tests on physical Android hardware if hardware-specific validation is needed. The current proof is from an API 37 emulator.
- Revisit both backup rule files if new app data files, SharedPreferences, DataStore, or additional databases are introduced.

## Files changed by this cleanup

- `app/src/main/AndroidManifest.xml`
- `app/src/main/res/xml/backup_rules.xml`
- `app/src/main/res/xml/data_extraction_rules.xml`
- `ANDROID_LINT_CLEANUP_REPORT.md`
- `ETAPA_1_6_REPORT.md` (additive follow-up verification only)
