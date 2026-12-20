# Wizky — implementation status

Wizky is an experimental Windows x64 Android-compatibility project. It currently provides an APK inspection CLI and an experimental control layer for an external Android SDK Emulator through ADB. It is not a native Android compatibility runtime.

## Overall progress estimate

**20% — engineering estimate of the full intended product scope.** This is not a test pass percentage or release-readiness score. The estimate includes the APK inspector and initial external-emulator control path; most compatibility, desktop integration and productization work remains.

## Implemented in source

- C++20 command-line APK inspector using libzip, with ZIP entry and aggregate read limits.
- Initial Android binary XML decoder for package/version, SDK, permissions, application label and component metadata, including malformed-chunk and string-terminator checks.
- DEX versions 035–041 initial header and structural/map-list validation, SHA-1 signature-field and Adler-32 checksum verification.
- DEX 041 handling is deliberately limited to containers whose current header offset is zero; nonzero offsets are rejected until multi-header container semantics are implemented.
- Common native ABI folder detection and text/JSON APK reports.
- Windows host capability report via `wizky --host-info` and `wizky --host-info --json`.
- Android SDK Emulator and ADB discovery through `ANDROID_SDK_ROOT` / `ANDROID_HOME`.
- Windows x64 AVD startup, acceleration check and ADB boot-completion wait.
- Experimental ADB guest backend implementing query, start, stop, APK install and package launch.
- Safe single-device selection: operations fail closed if zero or multiple online emulator devices are found.
- `wizky --runtime-info [--json]` reports backend and guest state.
- `wizky --list-apps` and `wizky --list-apps --json` list sorted, deduplicated third-party package identifiers.
- `wizky --app-info <package>` retrieves Android `dumpsys package` diagnostic output and reports missing packages explicitly.
- Unit and integration fixtures for APK/AXML/DEX parsing, ADB input validation and runtime status smoke checks.

## Verification status

- Windows x64 build/test and CodeQL workflows for the latest commit `962266ea925596584be822678e6d508156f0a08a` were still running at the last check; do not treat them as passed until GitHub reports success.
- The emulator boot/install/launch/stop sequence has not yet been verified on the user's physical Windows x64 machine with a configured SDK and AVD.
- Source-level support does not imply that a usable emulator is installed or that a given APK is compatible.
- The project target for this development phase is Windows x64 only.

## Not implemented

- Native Android runtime or independent ART integration.
- Android Framework, Binder and system-service compatibility bridges.
- JNI/Bionic compatibility and native-library translation.
- Integrated graphics, audio, input, storage and window bridges.
- A graphical desktop app manager, app icons/labels and full lifecycle UI.
- A distributable installer/release and a demonstrated end-to-end compatibility matrix.
- Guaranteed execution of arbitrary APKs.

## Next engineering gates

1. Confirm Windows x64 build, tests and CodeQL for the latest commit.
2. Run a clean AVD boot on a real Windows x64 host.
3. Install, launch, inspect and stop a benign test APK; capture reproducible logs.
4. Add a tested application catalog and a lightweight graphical manager.
5. Define isolation, licensing and Android API compatibility boundaries before attempting native bridges.
