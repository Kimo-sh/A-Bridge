# ART Host Strategy for AstraBridge

## Decision status

**Research recommendation — not an implemented runtime:** keep the AstraBridge control plane native on Windows, and host Android userspace in a separately isolated guest environment. Do not attempt to compile the complete Android Runtime (ART) as an ordinary Windows library for the first runnable prototype.

This is a feasibility direction, not a claim that a guest VM or Android application launch works today.

## Why a direct Windows ART port is a poor first milestone

ART is built and shipped as part of Android's runtime module/APEX and depends on the Android build system and platform runtime environment. The upstream ART build guide recommends the `master-art` manifest and the Soong-based Android build flow; its architecture targets are Android device architectures, not a ready-made Win32 runtime package.

The general AOSP build environment is Linux-based. Current AOSP requirements specify a 64-bit Linux workstation and substantial resources (roughly 400 GB free storage and 64 GB RAM as the recommended baseline). Therefore the existing Windows CMake workflow must not be confused with an AOSP/ART build.

References:
- [ART module build guide](https://android.googlesource.com/platform/art/+/refs/heads/master/build/README.md)
- [AOSP development requirements](https://source.android.com/docs/setup/start/requirements)
- [AOSP build instructions](https://source.android.com/docs/setup/build/building)

## Candidate runtime architectures

### Option A — Native Windows port of ART and Android dependencies

Potentially offers tight Windows integration, but would require substantial porting and maintenance of ART dependencies, Android runtime services, Bionic/linker behavior, JNI contracts, system APIs, and graphics/audio integration.

**Assessment:** not recommended for the first runnable milestone. High engineering and compatibility risk.

### Option B — Isolated Android guest with a Windows host shell

Keep the launcher, package manager UI, file association, window integration, and diagnostics on Windows. Run Android userspace in an isolated guest (virtual machine or another supported virtualization boundary), then define explicit host/guest protocols for install, launch, display, input, audio, storage, and lifecycle.

**Assessment:** recommended direction for the first end-to-end prototype. It reuses the Android runtime as a guest OS rather than pretending ART alone is a portable Windows library. The exact guest technology still needs a separate feasibility spike for Windows 10/11, x64/ARM64, Home/Pro editions, GPU acceleration, and nested virtualization.

### Option C — Reuse an existing Android emulator/runtime stack

Evaluate whether a supported emulator stack can provide the guest runtime while AstraBridge focuses on package inspection, orchestration, and Windows integration.

**Assessment:** likely the fastest way to prove an end-to-end APK launch, but licensing, redistribution, automation, device image availability, and GPU/input integration must be reviewed before adoption.

## Proposed proof-of-concept sequence

1. Keep the current APK inspector as a separate, non-executing process.
2. Build a Windows host controller that can detect virtualization capability and report blockers without installing or launching anything.
3. Select one guest backend and one host architecture for a controlled experiment.
4. Boot a clean Android guest and verify ADB connectivity.
5. Install and launch a benign sample APK inside the guest.
6. Add a documented host/guest RPC contract for package install, launch, stop, logs, and status.
7. Add display/input/audio integration only after the guest launch is repeatable.
8. Expand to the second host architecture only after the first end-to-end path is tested.

## Security boundary

- Treat APK inspection and Android execution as separate trust domains.
- Never execute an APK inside the inspector process.
- Keep guest storage isolated and make shared folders opt-in.
- Restrict guest networking by default for the prototype.
- Do not pass host administrator privileges into the guest.
- Record guest image provenance, version, checksum, and licensing notices.
- Require explicit user consent before installing or launching an APK in the guest.

## Acceptance criteria

A runtime milestone is complete only when CI or a reproducible test machine can:
- boot the selected Android guest on the claimed Windows host;
- connect to it through the selected control channel;
- install and launch a published test APK;
- capture logs and exit status;
- shut down and clean up the guest safely;
- pass the same scripted test on every architecture listed as supported.

Until then, AstraBridge remains an APK inspection and runtime-research project, not an Android emulator.
