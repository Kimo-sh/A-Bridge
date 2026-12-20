# Wizky — implementation status

Wizky is an experimental Windows x64 Android-compatibility project. It does not currently install or launch APKs.

## Overall progress estimate

**20% — engineering estimate of the full intended product scope.** This is not test pass percentage or release readiness. The current deliverable is a static APK-inspection prototype plus initial host and guest-runtime control abstractions; a real Android guest remains future work.

## Implemented in source

- C++20 command-line APK inspector using libzip.
- ZIP entry enumeration and defensive per-entry/aggregate read limits.
- Initial Android binary XML decoder for package/version, SDK, permissions, application label and component metadata, including chunk-boundary and string-terminator validation.
- DEX versions 035–041 initial header and structural/map-list validation, SHA-1 signature-field and Adler-32 checksum verification.
- DEX 041 handling is deliberately limited to containers whose current header offset is zero; nonzero offsets are rejected until multi-header container semantics are implemented.
- Common native ABI folder detection.
- Text and JSON inspection reports, including DEX checksum status and propagated warnings.
- Windows host capability report via `wizky --host-info` and `wizky --host-info --json`.
- Initial guest runtime control interface (`IGuestRuntimeBackend`) with explicit query/start/stop/install/launch operations.
- Fail-closed unavailable backend: all execution operations reject requests until a real isolated Android guest is integrated.
- `wizky --runtime-info` and JSON variant report backend availability and execution state.
- Unit tests for unavailable-backend behavior and CTest smoke checks for runtime status commands.

## Verification

- Windows x64 workflow completed successfully on commit `27539602a8df25c0e79168c9c0e66d96c37044bc`.
- Commit `93e9a04140fc65b268cd72d6af32bffdc096b332` added host-info CTest checks and documentation; its CI was pending at the last check.
- The guest runtime interface and tests in the current commit require fresh Windows x64 and CodeQL CI confirmation.
- The project target for this development phase is Windows x64 only.

## Not implemented

- Android guest VM or emulator backend.
- ART or Android userspace boot.
- ADB connectivity, APK installation, DEX execution, JNI/Bionic compatibility.
- Android Framework, Binder, system services, graphics/audio/input bridges.
- Application lifecycle manager, installer, or distributable release.

## Next engineering gates

1. Confirm Windows x64 and CodeQL CI for the guest-control abstraction.
2. Select and validate a supported Windows x64 guest backend (including Windows edition, virtualization prerequisites and licensing).
3. Boot a clean Android guest and prove a restricted control channel.
4. Demonstrate install/launch/log/stop with a benign test APK.
5. Add display/input/audio only after repeatable guest execution.
