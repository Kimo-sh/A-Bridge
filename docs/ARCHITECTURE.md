# AstraBridge Architecture

## Design principle

AstraBridge is a hybrid compatibility research project. It may reuse appropriate AOSP components while implementing Windows-facing adapters. The current deliverable is a static APK inspection prototype, not an emulator or runtime.

## Package inspection pipeline

```text
APK (untrusted ZIP)
   |
   v
Archive bounds and entry enumeration
   |
   +--> AndroidManifest.xml --> AXML decoder --> package / SDK / permissions
   |
   +--> classes*.dex --------> DEX header and map-list validation
   |
   +--> lib/<abi>/*.so ------> native ABI inventory
   |
   v
Human-readable inspection report
```

## Future runtime pipeline

```text
APK
 |
 v
Package metadata and dependency analysis
 |
 +--> ART / DEX runtime research
 +--> Android Framework API compatibility layer
 +--> Native bridge (JNI / Bionic / guest ABI)
 +--> Graphics bridge (Vulkan / OpenGL ES)
 |
 v
Isolated runtime process / VM
 |
 v
Windows host integration and application manager
```

## Runtime host strategy\n\nSee [ART Host Strategy](ART_HOST_STRATEGY.md) for the recommended Windows host plus isolated Android guest approach and its feasibility gates. This is research only; no guest runtime is integrated.\n\n## Components and status

### APK Inspector — prototype source implemented
Enumerates ZIP entries, enforces an entry-count ceiling, reads a bounded manifest, validates DEX headers and bounded map-list structure, and identifies common native ABI directories. It does not execute package content.

### Manifest Parser — initial AXML decoder
Reads Android binary XML string pools and start-element attributes to extract package name, version metadata, SDK declarations, and permissions. It requires real-world fixtures, additional format coverage, and fuzz testing before being treated as production-ready.

### DEX Analyzer — structural validation prototype
Checks standard DEX versions 035–040 and the 120-byte DEX 041 container header, container bounds, fixed-size identifier-table bounds/alignment, link/data bounds, and bounded map-list entries (including ordering, duplicate types, and fixed-size section consistency). DEX payload reads are capped at 128 MiB. Variable-size data items, full cross-references, instruction decoding, checksums/signatures, and bytecode execution remain unimplemented.

### ART Integration — research only
Investigate runtime build requirements, runtime dependencies, system services, garbage collection, threading, and licensing. No ART runtime is currently included.

### Android API Bridge — design only
A compatibility surface must define explicit API coverage and correct semantics. Unsupported APIs must be reported rather than returning fabricated success.

### Native Bridge — design only
Requires investigation of JNI behavior, Bionic libc, guest ABI handling, syscalls, and process isolation. CPU instruction translation by itself does not provide native Android compatibility.

### Graphics Bridge — design only
Requires evaluation of OpenGL ES/Vulkan interoperability, driver capabilities, synchronization, and Windows surface/window integration.

### Application Manager — design only
Future package inventory, runtime configuration, logs, lifecycle management, and clean removal.

## Security boundaries

- Treat APKs and archive entries as untrusted.
- Enforce size and count limits before reading content.
- Validate every binary offset and length before dereferencing.
- Never execute DEX or load native libraries in the inspector.
- Keep future guest execution outside the inspector process.
- Design a restricted process/VM boundary before executing third-party application code.

## Compatibility truth

Host architecture and APK guest ABI are separate dimensions. A Windows ARM64 build does not automatically run ARM64 Android native libraries, and an x64 Windows build does not automatically run x86_64 Android libraries. The runtime must explicitly implement and test each claimed combination.
