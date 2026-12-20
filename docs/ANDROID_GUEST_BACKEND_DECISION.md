# Android Guest Backend — Decision Record

**Status:** Proposed for the first Windows x64 prototype; not integrated.

## Decision

Use the official Android SDK Emulator as the first guest provider, launched and supervised as an external process. Use its Windows WHPX acceleration path where available. Keep the existing `IGuestRuntimeBackend` interface as the only host-side integration point and use ADB for the initial control channel.

Do not implement a raw WHP virtual machine monitor in Wizky at this stage. WHP exposes low-level partition, memory and virtual-processor primitives; it does not provide an Android device model, guest image, boot flow, graphics stack or Android services. Building those pieces before proving a guest boot would create a large, avoidable scope increase.

## Why this is the first prototype

- The Android Emulator already supplies an Android guest environment and ADB workflow.
- Android's current Windows guidance recommends WHPX for hardware acceleration.
- The emulator can be supervised as a separate process, preserving the inspector/guest security boundary.
- It gives the project a measurable first milestone: boot, ADB handshake, install, launch, log capture and shutdown.

This is a development backend, not the final compatibility architecture. It must not be described as a native Wizky runtime or as proof that arbitrary Android applications are compatible.

## Options considered

| Option | Advantages | Costs / risks | Decision |
|---|---|---|---|
| Android SDK Emulator + WHPX | Existing Android guest, tooling and ADB; fastest route to a real boot | SDK dependency, licensing/redistribution review, emulator configuration and graphics integration | **Prototype first** |
| QEMU + WHPX | More control over machine model and guest lifecycle | Wizky would own device model configuration, image boot compatibility, networking and graphics integration | Revisit if SDK Emulator is too restrictive |
| Direct Windows Hypervisor Platform API | Maximum low-level control | Requires implementing a VMM/device model and all guest I/O devices; WHP is not a complete VM product | Not first milestone |
| Windows Subsystem for Android | Historically provided Android integration | Microsoft ended Store availability on March 5, 2025; not a dependable foundation for a new product | Reject as primary backend |

## Proposed process boundary

```text
Wizky host process
  |
  +-- IGuestRuntimeBackend
        |
        +-- Emulator process supervisor
        |     +-- verified emulator executable path
        |     +-- bounded arguments and environment
        |     +-- timeout / exit-code monitoring
        |
        +-- ADB client
              +-- identify the exact emulator serial
              +-- wait for device
              +-- install a staged APK
              +-- launch an explicitly selected package
              +-- collect bounded logs
```

The emulator and ADB remain separate processes. APK code and guest libraries must never be loaded into the Wizky inspector process.

## Security and correctness gates

1. Require an explicitly configured SDK/emulator path; do not search arbitrary directories and execute the first match.
2. Verify executable presence and record version information before launch.
3. Use argument-list process creation, not shell command concatenation.
4. Bind every ADB operation to the exact emulator serial; never target an arbitrary connected device.
5. Apply timeouts and output-size limits to every subprocess operation.
6. Keep host-folder sharing, clipboard integration and guest networking disabled by default where supported.
7. Stage APKs in a controlled directory and record SHA-256 before transfer.
8. Return structured errors for missing SDK, unsupported acceleration, boot timeout, ADB timeout, install failure and launch failure.
9. Do not report runtime readiness until boot completion and ADB device authorization/state checks succeed.
10. Document Android SDK license terms and guest image provenance; do not bundle or redistribute SDK components or system images without a reviewed permission basis.

## First acceptance milestone

On a supported Windows x64 machine with virtualization enabled:

- detect a configured Android Emulator installation;
- verify WHPX acceleration availability (or report a clearly labeled software/fallback mode);
- start a clean x86_64 Android virtual device;
- observe boot completion and an ADB `device` state for its exact serial;
- stop the guest and confirm process/device cleanup.

Only after this milestone should `install_apk` and `launch_app` be wired to ADB. A benign sample APK must then pass install, launch, log collection and shutdown tests.

## References

- Microsoft, [Hyper-V APIs and Windows Hypervisor Platform](https://learn.microsoft.com/en-us/virtualization/api/): WHP is a low-level user-mode API for creating/managing partitions and virtual processors; HCS is a higher-level VM/container management API.
- Microsoft, [Windows Hypervisor Platform API definitions](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/hypervisor-platform): partition creation, setup, capability queries and processor configuration.
- Android Developers, [Configure hardware acceleration for the Android Emulator](https://developer.android.com/studio/run/emulator-acceleration): current Windows guidance recommends WHPX; the Android Emulator hypervisor driver is scheduled to sunset on December 31, 2026.
- Microsoft Support, [Windows Subsystem for Android availability](https://support.microsoft.com/en-us/windows/privacy/privacy-with-windows-subsystem-for-android-and-amazon-appstore): WSA and Amazon Appstore ceased being available in Microsoft Store on March 5, 2025.

## Current implementation status

No emulator is launched by Wizky yet. No Android image is bundled. No ADB install/launch path exists. The current unavailable backend remains fail-closed until the acceptance milestone is implemented and tested.
