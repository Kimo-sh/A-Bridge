# Wizky — implementation status

Wizky is an experimental Windows x64 Android-compatibility project. It is not an emulator and does not currently install or launch APKs.

## Overall progress estimate

**20% — engineering estimate of the full intended product scope.** This is not test pass percentage or release readiness. The current deliverable is a static APK-inspection prototype; the Android runtime and compatibility layers remain future work.

## Implemented in source
- C++20 command-line APK inspector using libzip.
- ZIP entry enumeration and defensive per-entry/aggregate read limits.
- Initial Android binary XML decoder for package/version, SDK, permissions, application label and component metadata.
- DEX header, initial structural/map-list validation, and Adler-32 checksum verification.
- Common native ABI folder detection.
- Text and JSON inspection reports, including DEX checksum status.
- Initial unit and APK/ZIP integration tests.

## Verification
- A previous Windows workflow completed successfully on the commit before the x64-only workflow change. The new workflow is configured to build and run tests on Windows x64 only; its result must be checked after the latest commit.
- No native ARM64 build is in scope. The project target for this development phase is Windows x64.

## Not implemented
- ART or another Android runtime.
- APK installation, DEX execution, JNI/Bionic compatibility.
- Android Framework, Binder, system services, graphics/audio/input bridges.
- Application lifecycle manager, installer, or distributable release.

## Next engineering gates
1. Keep Windows x64 CI green.
2. Add real-world APK fixtures and parser fuzzing.
3. Deepen DEX variable-size section and cross-reference validation.
4. Prototype an isolated Android guest and prove ADB install/launch.
5. Add the first Windows-to-Android control bridge.
