# Wizky Roadmap

This roadmap distinguishes source code from verified behavior. A checkbox is not complete merely because a file was uploaded; build and test evidence is required.

## Current overall progress estimate — 20%\n\nThis is an engineering estimate of the full intended product, not test pass percentage. The current scope is Windows x64. The Android runtime and compatibility bridges are not implemented.\n\n## Phase 0 — Repository foundation
- [x] Public repository and C++20/CMake project.
- [x] libzip dependency manifest.
- [x] Windows x64 CI workflow definition.
- [ ] Confirm successful Windows x64 build and tests.

## Phase 1 — APK inspection prototype
- [x] Enumerate APK ZIP entries.
- [x] Add an archive entry-count ceiling.
- [x] Read the manifest with a fixed size limit.
- [x] Decode initial Android binary XML metadata.
- [x] Validate fixed DEX header fields.
- [x] Detect common native ABI folders.
- [x] Add initial unit tests.
- [x] Add a synthetic AXML fixture and DEX malformed-table test.
- [ ] Add real APK fixtures with expected metadata.
- [ ] Fuzz AXML and archive parsing.
- [ ] Verify duplicate entries, malformed offsets, and integer-overflow cases.
- [ ] Publish passing CI evidence.

## Phase 2 — Static analysis
- [x] Validate fixed-size DEX identifier-table offsets and bounds.
- [x] Validate DEX map-list bounds, ordering, duplicate types, and fixed-size section consistency.\n- [ ] Parse variable-size DEX data sections and validate all cross-references.
- [ ] Inspect class, method, string, and type identifiers safely.
- [x] Add an initial machine-readable JSON inspection report.
- [ ] Stabilize the JSON schema and add compatibility/versioning tests.
- [ ] Add APK signing-certificate metadata inspection.
- [ ] Detect native dependencies and package feature requirements.

## Phase 3 — Runtime feasibility
- [x] Document ART integration options and host/guest architecture recommendation.\n- [ ] Prototype a bootable isolated Android guest and verify ADB control.
- [ ] Establish AOSP licensing and notice review.
- [ ] Prototype a minimal Android API compatibility surface.
- [ ] Evaluate JNI and Bionic dependency requirements.
- [ ] Define a process/VM isolation threat model.

## Phase 4 — Platform bridges
- [ ] Evaluate x64 and ARM64 host support separately.
- [ ] Prototype selected guest ABI compatibility.
- [ ] Evaluate graphics interoperability.
- [ ] Define input, audio, media, storage, and window contracts.
- [ ] Define application lifecycle management.

## Non-goals for the current prototype
- Running arbitrary APK files.
- Claiming full Android compatibility.
- Executing untrusted application code inside the inspector.
