# Wizky Roadmap

This roadmap distinguishes implemented source code from behavior verified on a real Android guest. A source-level feature is not considered runtime-verified until exercised on a Windows x64 host with a configured Android SDK and AVD.

## Current overall progress estimate — 20%

This is an engineering estimate of the full intended product, not a test pass percentage. The current scope is Windows x64. The project has an APK inspector, an experimental Android Emulator/ADB control path, and an initial Win32 app manager. Native Android runtime integration and compatibility bridges are not implemented.

## Phase 0 — Repository foundation
- [x] Public repository and C++20/CMake project.
- [x] libzip dependency manifest.
- [x] Windows x64 CI workflow definition.
- [x] Successful Windows x64 build and test run for commit 97a25aa (GitHub Actions run 52813856843).

## Phase 1 — APK inspection prototype
- [x] Enumerate APK ZIP entries with archive-entry and read-size limits.
- [x] Decode initial Android binary XML metadata.
- [x] Validate fixed DEX header fields, checksums, signatures and selected section bounds.
- [x] Detect common native ABI folders.
- [x] Add text and JSON inspection reports.
- [x] Add synthetic AXML/DEX/APK fixtures and malformed-input regression tests.
- [ ] Add real APK fixtures with independently verified expected metadata.
- [ ] Add sustained fuzzing for AXML and archive parsing.
- [x] Publish passing CI evidence for the latest recorded build.

## Phase 2 — Static analysis
- [x] Validate DEX identifier-table offsets, map-list bounds and selected fixed-size section consistency.
- [x] Add initial machine-readable JSON inspection report.
- [ ] Parse variable-size DEX data sections and validate all cross-references.
- [ ] Inspect class, method, string and type identifiers safely.
- [ ] Stabilize the JSON schema and add compatibility/versioning tests.
- [ ] Add APK signing-certificate metadata inspection.
- [ ] Detect native dependencies and package feature requirements.

## Phase 3 — Runtime feasibility
- [x] Document ART integration options and host/guest architecture recommendation.
- [x] Discover Android SDK Emulator and ADB from configured SDK environment variables.
- [x] Add Windows x64 AVD startup and ADB boot-completion checks.
- [x] Add experimental ADB operations to query, stop, install APK and launch package.
- [x] List installed third-party packages and emit machine-readable JSON.
- [x] Retrieve diagnostic package details through `dumpsys package` and detect missing packages.
- [x] Fail closed when no emulator or multiple emulators are online.
- [ ] Verify boot, install, launch and stop on a real Windows x64 host and AVD.
- [ ] Establish AOSP licensing and notice review.
- [ ] Prototype a minimal Android API compatibility surface.
- [ ] Evaluate JNI and Bionic dependency requirements.
- [ ] Define a process/VM isolation threat model.

## Phase 4 — Platform bridges and app management
- [x] Add an initial Win32 GUI app manager for listing installed packages, installing an APK, launching a selected package, and stopping the emulator.
- [x] Add selected-package details view using Android `dumpsys package` output.
- [ ] Verify GUI workflows on a real Windows 10/11 x64 host with a configured AVD.
- [ ] Add app display labels, icons, logs and richer diagnostics to the manager.
- [ ] Evaluate selected guest ABI compatibility.
- [ ] Evaluate graphics interoperability.
- [ ] Define input, audio, media, storage and window contracts.
- [ ] Define full application lifecycle management.
- [ ] Design and implement native Android compatibility bridges.

## Non-goals for the current prototype
- Running arbitrary APK files with guaranteed compatibility.
- Claiming full Android compatibility.
- Executing untrusted application code inside the APK inspector.
