# Runtime feasibility plan

This document separates research milestones from implemented features. Nothing in this plan implies that APK execution is currently available.

## Why the runtime is a separate project milestone

An APK is not a self-contained executable. Typical apps depend on DEX execution, ART runtime services, Android framework APIs, Binder/system services, Bionic libc, JNI, graphics surfaces, media, input, storage, and package lifecycle behavior. Translating CPU instructions alone cannot provide these contracts.

## Proposed staged runtime

1. **Host and guest capability inventory**
   - Record Windows host architecture (x64 or ARM64).
   - Inspect APK native ABIs independently (arm64-v8a, armeabi-v7a, x86_64, x86).
   - Produce an explicit compatibility matrix; do not silently assume ABI equivalence.
2. **ART feasibility**
   - Study AOSP ART build/licensing requirements and supported host assumptions.
   - Create a separate research branch and a reproducible build environment.
   - Do not embed or redistribute Android components until licensing and notices are reviewed.
3. **Minimal framework contract**
   - Define a small, documented Android API subset.
   - Prototype one non-privileged service at a time behind interfaces.
   - Mark unsupported APIs clearly rather than returning fabricated success.
4. **Native boundary**
   - Define JNI and Bionic dependency requirements.
   - Evaluate guest ABI strategy and syscall boundary.
   - Keep native guest code out of the host process until a security model exists.
5. **Graphics and input**
   - Evaluate Vulkan/OpenGL ES interoperability and surface ownership.
   - Specify window, input, audio, and lifecycle contracts.
6. **Isolation**
   - Threat-model malicious APKs, archive bombs, native memory corruption, filesystem access, network access, and privilege boundaries.
   - Use a separate restricted process/VM boundary for any future execution experiment.
7. **Application manager**
   - Add install/remove metadata, runtime configuration, logs, process lifecycle, and cleanup only after the runtime prototype is isolated.

## Acceptance criteria for an execution milestone

- A reproducible build on each claimed host architecture.
- A documented, finite Android API/ABI support matrix.
- Automated positive and negative tests.
- No arbitrary APK code execution inside the package-inspection process.
- Clear sandbox boundary and documented limitations.
- Test results published by CI, not inferred from a successful source upload.
