# Wizky — implementation status

Wizky is an experimental Windows x64 Android-compatibility project. It does not currently install or launch APKs.

## Overall progress estimate

**20% — engineering estimate of the full intended product scope.** This is not test pass percentage or release readiness. The current deliverable is a static APK-inspection prototype plus a basic Windows host-capability report; the Android runtime and compatibility layers remain future work.

## Implemented in source

- C++20 command-line APK inspector using libzip.
- ZIP entry enumeration and defensive per-entry/aggregate read limits.
- Initial Android binary XML decoder for package/version, SDK, permissions, application label and component metadata, including chunk-boundary and string-terminator validation.
- DEX versions 035–041 initial header and structural/map-list validation, SHA-1 signature-field and Adler-32 checksum verification.
- DEX 041 handling is deliberately limited to containers whose current header offset is zero; nonzero offsets are rejected until multi-header container semantics are implemented.
- Common native ABI folder detection.
- Text and JSON inspection reports, including DEX checksum status and propagated warnings.
- Windows host capability report via `wizky --host-info` and `wizky --host-info --json`. It reports OS/architecture, firmware virtualization indication, hypervisor presence, and explicitly reports that the runtime backend is not ready.
- Windows-only CTest smoke checks for the text and JSON host-info commands.
- Unit tests and APK/ZIP integration tests, including malformed AXML and DEX regression cases.

## Verification

- Windows x64 workflow completed successfully on commit `27539602a8df25c0e79168c9c0e66d96c37044bc`: configure, build, and test steps all passed.
- The latest host-info commit `fc0dafce9f4d40be25c956a54e8d4c51f588b70d` has Windows x64 and CodeQL workflows pending/in progress at the last status check. Do not treat either as passed until each concludes successfully.
- The new host-info CTest smoke checks are being added in the current change and require CI confirmation.
- The project target for this development phase is Windows x64 only.

## Not implemented

- ART or another Android runtime.
- APK installation, DEX execution, JNI/Bionic compatibility.
- Android Framework, Binder, system services, graphics/audio/input bridges.
- Application lifecycle manager, installer, or distributable release.

## Next engineering gates

1. Confirm Windows x64 CI and CodeQL for the host capability implementation and smoke tests.
2. Add real-world APK fixtures and parser fuzzing.
3. Deepen DEX variable-size section and cross-reference validation.
4. Prototype an isolated Android guest and prove ADB install/launch.
5. Add the first Windows-to-Android control bridge.
