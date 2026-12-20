# A-Bridge Roadmap

This roadmap describes intended work, not completed features.

## Phase 0 — Repository foundation
- [x] Create the public repository.
- [x] Add the initial project structure and prototype APK ZIP inspector.
- [ ] Build and test on Windows x64.
- [ ] Add automated tests and continuous integration.

## Phase 1 — APK inspection
- [ ] Add archive size and entry-count limits.
- [ ] Parse binary AndroidManifest.xml.
- [ ] Validate DEX headers and versions.
- [ ] Report package name, SDK levels, and declared permissions.
- [ ] Add malformed-APK test fixtures.

## Phase 2 — Static analysis
- [ ] Add deeper DEX metadata inspection.
- [ ] Identify Java/Kotlin and native dependencies.
- [ ] Produce a machine-readable JSON report.

## Phase 3 — Runtime feasibility
- [ ] Document ART integration options and constraints.
- [ ] Prototype a minimal Android API compatibility surface.
- [ ] Evaluate JNI and Bionic dependency requirements.
- [ ] Define isolation and threat-model requirements.

## Phase 4 — Platform bridges
- [ ] Evaluate x64 and ARM64 host support separately.
- [ ] Prototype selected native ABI compatibility.
- [ ] Evaluate graphics interoperability.
- [ ] Define application lifecycle management.

## Non-goals for the current prototype
- Running arbitrary APK files.
- Claiming full Android compatibility.
- Executing untrusted application code.
