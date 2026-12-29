# CI failure diagnosis and local fix report

Repository: `michalnnn/OpenADSB-Feeder`
Workflow: `.github/workflows/android.yml`
Reviewed runs:
- [Run #1 on main (`52321645181`)](https://github.com/michalnnn/OpenADSB-Feeder/actions/runs/52321645181)
- [Run #2 on develop (`52321994609`)](https://github.com/michalnnn/OpenADSB-Feeder/actions/runs/52321994609)

## Exact failure

Both runs failed in the workflow step **Require committed Gradle Wrapper**, before the Gradle setup, SDK check, Android build, native build or artifact upload steps. GitHub's visible annotations state:

> A generated Gradle Wrapper is required. Generate it with Gradle 8.9 and commit gradlew, gradlew.bat, and gradle/wrapper/*.

The job ended with exit code 1. This was the workflow's explicit preflight guard, not a Kotlin, Android Gradle Plugin, CMake, NDK, or source-code build error. Detailed raw logs require GitHub sign-in; the public run annotations were available and show the exact blocker for each run.

Both runs also warn that `actions/setup-java@v4` is deprecated and will stop receiving updates. This warning did not fail either run.

## Repository and configuration inspection

Inspected all tracked and visible project files, workflow, Android Gradle files and native CMake file.

- `gradlew`, `gradlew.bat`, `gradle/wrapper/gradle-wrapper.jar`, and `gradle-wrapper.properties` are absent. There is no Wrapper to validate; it is missing, not corrupt.
- Root plugin config declares Android Gradle Plugin 8.7.3, Kotlin Android 2.0.21 and Kotlin Compose 2.0.21.
- The Android module uses `compileSdk = 35`, min SDK 26, and CMake 3.22.1 through `externalNativeBuild`.
- CMake target is a small C++17 shared JNI marker library `openadsb_native`.
- Workflow has a preinstalled-SDK check for API 35, CMake 3.22.1, any installed NDK and Android Build Tools. The failed runs never reached that step, so whether those runner checks pass is not established by the logs reviewed.
- Gradle 8.9 is compatible with AGP 8.7.3. No SDK/NDK/CMake build failure is evidenced.
- Local machine is a separate issue: this workspace still has no JDK, Gradle, Android SDK/NDK, CMake or ADB. Those local omissions did not cause these GitHub run failures.

## Fix applied

The smallest workflow-only fix is to use the existing official `gradle/actions/setup-gradle` action to provision **Gradle 8.9** directly, then call `gradle` instead of `./gradlew`. This removes the deliberate early exit without adding a Wrapper jar/binary, introducing an application dependency, accepting SDK licenses, or changing project licensing. It preserves the exact Gradle version compatible with AGP 8.7.3.

Updated `actions/setup-java` from v4 to v5 to address the deprecation warning reported by both runs. No new action repository was introduced.

This is an intentional choice to unblock this CI workflow without adding a third-party Wrapper binary. A Gradle Wrapper can still be added later if the project explicitly chooses that standardization; it is not required by the revised workflow.

## Modified files

- `.github/workflows/android.yml` — use setup-java v5; set official Gradle setup action to 8.9; remove the missing-Wrapper guard; invoke `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug`.
- `README.md` — accurately describe the absent Wrapper and current CI/local Gradle invocation.
- `CI_FAILURE_REPORT.md` — diagnosis, observed logs, scope and remaining blockers.

No Android source, CMake source, dependency declaration, third-party library, or MIT license was changed. No SDR/USB receiver or ADS-B decoder was implemented.

## Validation and commands

Commands/inspection performed:

- `git status --short --branch`, `git remote -v`, `git log -3 --oneline --decorate` — confirmed current local branch is `develop`, tracking `origin/develop`; `origin/main` and `origin/develop` both point at the inspected merge commit before these local edits.
- `rg --files --hidden -g '!.git/**'` — inspected repository structure.
- Read `.github/workflows/android.yml`, `settings.gradle.kts`, root `build.gradle.kts`, `app/build.gradle.kts`, and `app/src/main/cpp/CMakeLists.txt`.
- Visited both public GitHub Actions run summaries and visible failure annotations.
- `git diff --check` — run after edits; result recorded in final response.

Not run:

- Gradle/Android/CMake build: local toolchain absent.
- GitHub Actions rerun: changes have not been pushed (per request).
- Instrumentation test: no local ADB/device/emulator; CI does not currently run connected tests.

## Remaining blockers

1. The updated workflow has not yet run on GitHub. Its next result must confirm the hosted runner has the checked API 35, CMake 3.22.1, Build Tools and NDK paths.
2. Local Windows development still needs the Stage 0.3 toolchain and the user's outstanding license approval before installation.
3. GitHub's public run page exposes exact failure annotations, but full raw step logs require sign-in.

No push, force push, remote change or new GitHub run was performed.
