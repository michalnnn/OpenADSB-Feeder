# ETAPA 0.3 – Windows environment preparation report

Date: 2026-12-28
Status: **C — installation is waiting for the user's review/approval of license terms. No packages were installed.** Existing project files and architecture were preserved; no SDR/ADS-B or USB receive code was added.

## System and project inventory

| Check | Observed result | Status |
|---|---|---|
| Windows | Registry: `Windows 10 Pro`, build `26300.10253`, edition Professional. `cmd /c ver`: `Microsoft Windows [Version 10.0.26300.10253]`. Build 26300 is in the Windows 11 build family, while ProductName remains the legacy Windows 10 string. | PASS, recorded as reported by OS |
| CPU architecture | `AMD64` | PASS |
| Free space on C: | approximately 385.37 GB | PASS |
| winget | command alias available; `winget --version` returned `v1.30.320` when run via approved elevated tool route. | PASS |
| Eclipse Temurin JDK 17 | `java` and `javac` not on PATH; no JDK found in probed standard locations. Official winget metadata lists `EclipseAdoptium.Temurin.17.JDK` version `17.0.21.102`. | NOT INSTALLED |
| Android Studio | No `C:\Program Files\Android\Android Studio` found. Official winget metadata lists `Google.AndroidStudio` version `2026.2.3.7`. | NOT INSTALLED |
| Android SDK / API 35 / Build Tools | No SDK found in standard paths or environment variables. | NOT INSTALLED |
| Platform Tools / ADB | `adb` not found. | NOT INSTALLED |
| Android NDK | No SDK/NDK found. | NOT INSTALLED |
| CMake 3.22.1 | `cmake` not found. | NOT INSTALLED |
| Gradle 8.9 | `gradle` not found. Search did not return an official Gradle distribution package; Gradle should be installed from the official Gradle distribution site. | NOT INSTALLED |
| Git | `git --version` returned `2.56.0.windows.4` from the Codex-provided executable. A separately installed Git for Windows was not established; no upgrade is needed for this task. | PASS (available in this session) |
| Gradle Wrapper | `gradlew`, `gradlew.bat`, and `gradle/wrapper` are absent. | NOT PRESENT |
| Project Gradle configuration | AGP `8.7.3`, compile SDK `35`, CMake `3.22.1`; no NDK version pinned. | PASS, configuration inspected |

CIM/WMI queries were denied by this execution environment. Windows identity above was read from the registry and `cmd /c ver` instead. The winget app execution alias was present, but direct sandbox execution was denied; winget read-only metadata commands succeeded only through the tool's approved elevated route.

## Installations and approvals

**No installation command was run.** This is intentional: the winget metadata identifies the Android Studio package as requiring the Android Software Development Kit License Agreement. Temurin metadata identifies GPL-2.0 with Classpath Exception. Android SDK components (Platform, Build Tools, NDK, CMake) also have SDK terms that must be reviewed/accepted by the user. I have not accepted these terms on the user's behalf.

The package manager metadata inspected:

- Eclipse Temurin JDK package: `17.0.21.102`, installer publisher Eclipse Adoptium, license metadata GPL-2.0 with Classpath Exception.
- Android Studio package: `2026.2.3.7`, publisher Google LLC, explicit Android Software Development Kit License Agreement.
- `winget search Gradle` found no suitable official Gradle distribution package. Use the Gradle project's official distribution/install route after the user approves its Apache-2.0 terms.

Review and approve the applicable terms before I continue:

- [Temurin license](https://github.com/adoptium/jdk/blob/HEAD/LICENSE)
- [Android Studio / SDK terms](https://developer.android.com/studio/terms)
- [Gradle license](https://github.com/gradle/gradle/blob/master/LICENSE)

Approval is required before accepting the SDK component licenses in SDK Manager or installing packages that require acceptance. No admin-only install was attempted, so there is no pending Windows elevation request. If the selected installer later requires admin rights, it must be approved through the normal Windows/UAC prompt.

## Compatibility review

- AGP 8.7 requires Gradle 8.9; the project's AGP/Gradle target pair is compatible.
- AGP 8.x requires JDK 17 to run; Temurin 17 is the requested matching JDK.
- The project requests Android API 35 and CMake 3.22.1 through Android Gradle Plugin `externalNativeBuild`. The NDK must be installed side-by-side through SDK Manager; its exact revision is not pinned in the project, so record the revision after installation and a successful build.
- This is a configuration-level compatibility check only. No Gradle sync or build ran.

## Build/test command results

Each exact project command was attempted. All stopped before Gradle could start because the wrapper is absent:

| Command | Result |
|---|---|
| `.\gradlew.bat --version` | **NOT RUN** — wrapper missing |
| `.\gradlew.bat assembleDebug` | **NOT RUN** — wrapper missing |
| `.\gradlew.bat :app:externalNativeBuildDebug` | **NOT RUN** — wrapper missing |
| `.\gradlew.bat connectedDebugAndroidTest` | **NOT RUN** — wrapper missing; `adb` is also unavailable |
| `adb devices` | **NOT RUN** — command unavailable; physical device/emulator presence unknown |

No APK was produced or inspected. Expected JNI artifact name is `libopenadsb_native.so`, but its inclusion in an APK is **NOT VERIFIED**.

## Next steps after approval

1. Install Temurin 17 and Android Studio from the reviewed official packages.
2. In Android Studio SDK Manager, install Platform 35, matching Build Tools, Platform Tools, Command-line Tools, an NDK side-by-side revision, and CMake 3.22.1; accept SDK component terms only after user approval.
3. Install Gradle 8.9 from the official Gradle distribution, then generate the genuine wrapper in the project root:

```powershell
gradle wrapper --gradle-version 8.9 --distribution-type bin
```

4. Set `JAVA_HOME` and `ANDROID_HOME` (or use Android Studio's bundled JBR and local SDK setting). Add JDK `bin` and Android `platform-tools` to PATH while preserving existing entries. Create untracked `local.properties` with the actual `sdk.dir`.
5. Run and record `java -version`, `javac -version`, `adb version`, `git --version`, `cmake --version`, `.\gradlew.bat --version`, `assembleDebug`, and `:app:externalNativeBuildDebug`.
6. Inspect APK archive for `lib/<abi>/libopenadsb_native.so`. Run instrumentation tests only if a device/emulator is actually available.

## Recommendation for Stage 1

Do not begin USB or SDR development until the user approves the listed terms, the genuine Wrapper has been generated, and the Gradle/CMake/JNI build results are observed. Stage 1 work remains untouched.
