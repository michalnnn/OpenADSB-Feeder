# CI verification report — Etapa 1.4

## Status

**BLOCKED / NOT RUN:** `.github/workflows/android.yml` and its jobs were statically reviewed. No hosted run was triggered and no change was pushed or published.

## Workflow review

- Triggers cover pushes and pull requests on `main` and `develop`. Workflow permissions are limited to `contents: read`.
- The `core-tests` job uses Ubuntu, Windows and macOS, configures CMake with `BUILD_TESTING=ON`, builds Release and runs CTest with failure output and JUnit XML. The upload step uses `if: always()` and warns if the report is absent. A failing `cmake`, build or CTest command fails the step and job because no error is suppressed.
- The Android job selects Temurin JDK 17 and Gradle 8.9, runs `assembleDebug` and `:app:externalNativeBuildDebug`, then uploads the debug APK as an error if no APK exists.
- The SDK installation resolves `ANDROID_HOME`/`ANDROID_SDK_ROOT`, exports both for later steps, adds `platform-tools` to `GITHUB_PATH`, checks that `sdkmanager` starts, and requests exact Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 and CMake 3.22.1 packages.
- The workflow itself contains no `sdkmanager --licenses`, `yes | sdkmanager`, or license-error suppression. If `sdkmanager` reports an unaccepted license, the step prints an error and exits nonzero. This is the intended fail-closed behavior.
- The exact `sdkmanager --install --sdk_root=... "platforms;..."` package form is documented by Android. The project configuration and workflow values match.

## Hosted Android runner evidence and license prerequisite

The current public [GitHub-hosted Ubuntu 24.04 image inventory](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md) lists Android Command-line Tools, SDK root `/usr/local/lib/android/sdk`, `ANDROID_HOME`, `ANDROID_SDK_ROOT`, Platform 35 and Build Tools 34.0.0. It lists a different default NDK and CMake version, which is why the workflow requests the project-pinned NDK/CMake packages explicitly. The official [runner image Android installation script](https://github.com/actions/runner-images/blob/main/images/ubuntu/scripts/build/install-android-sdk.sh) verifies `sdkmanager` and accepts SDK terms while the runner image is being built by piping `y` to `sdkmanager`; that action belongs to the external runner-image preparation, not this repository workflow.

Therefore the workflow can install the requested components without accepting a new license in the workflow step **when** the hosted image contains already accepted license files that cover those packages. The remaining external prerequisite is the current GitHub runner image's preinstalled command-line tools and accepted license set, plus access to Google's SDK package repository. A live `ubuntu-latest` job was not run, so availability at execution time is not proven. If policy also prohibits the external image maintainers' preacceptance, use a runner whose SDK licenses were manually reviewed and accepted by the project owner; the current public runner image cannot establish that owner approval.

## Exact run status

| Check | Status | Exact command | Result |
|---|---|---|---|
| CMake core matrix | NOT RUN | workflow `cmake -S . -B build/core -DBUILD_TESTING=ON`, build and `ctest ... --output-junit ...` | Requires a GitHub Actions run; not published or triggered by this task. |
| Android SDK component installation | NOT RUN | `sdkmanager --sdk_root="$SDK_ROOT" --install "platforms;android-35" "build-tools;34.0.0" "ndk;27.0.12077973" "cmake;3.22.1"` | Syntax and environment handling statically reviewed; no live runner test. |
| Android/JNI Gradle build | NOT RUN | `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug` | No local Gradle/JDK/SDK; hosted job not run. |
| APK artifact upload | NOT RUN | `actions/upload-artifact@v4` step | No APK was built. |
| License and whitespace jobs | NOT RUN | `bash scripts/check-licenses.sh`; workflow `git diff --check` | Workflow source reviewed; CI and Bash script were not run here. |

No third-party dependency or action was added in Etapa 1.4. No workflow result is claimed as passing.
