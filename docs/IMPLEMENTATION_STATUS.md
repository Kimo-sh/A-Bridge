# Wizky — implementation status

Wizky is an experimental Windows x64 Android-compatibility project. It is not an emulator and does not currently install or launch APKs.

## Overall progress estimate

**20% — engineering estimate of the full intended product scope.** This is not test pass percentage or release readiness. The current deliverable is a static APK-inspection prototype; the Android runtime and compatibility layers remain future work.

## Implemented in source

- C++20 command-line APK inspector using libzip.
- ZIP entry enumeration and defensive per-entry/aggregate read limits.
- Initial Android binary XML decoder for package/version, SDK, permissions, application label and component metadata, including chunk-boundary and string-terminator validation.
- DEX versions 035–041 initial header and structural/map-list validation, SHA-1 signature-field and Adler-32 checksum verification.
- DEX 041 handling is deliberately limited to containers whose current header offset is zero; nonzero offsets are rejected until multi-header container semantics are implemented.
- Common native ABI folder detection.
- Text and JSON inspection reports, including DEX checksum status and propagated warnings.
- Unit tests and APK/ZIP integration tests, including malformed AXML and DEX regression cases.

## Verification

- Windows x64 workflow completed successfully on commit `27539602a8df25c0e79168c9c0e66d96c37044bc`: configure, build, and test steps all passed.
- CodeQL security analysis for the same commit was still running at the last status check; do not treat it as passed until the workflow concludes successfully.
- The project target for this development phase is Windows x64 only.

## Not implemented

- ART or another Android runtime.
- APK installation, DEX execution, JNI/Bionic compatibility.
- Android Framework, Binder, system services, graphics/audio/input bridges.
- Application lifecycle manager, installer, or distributable release.

## Next engineering gates

1. Keep Windows x64 CI green and complete CodeQL analysis.
2. Add real-world APK fixtures and parser fuzzing.
3. Deepen DEX variable-size section and cross-reference validation.
4. Prototype an isolated Android guest and prove ADB install/launch.
5. Add the first Windows-to-Android control bridge.
