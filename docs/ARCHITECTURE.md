# Wizky Architecture

## Design principle

Wizky is a hybrid compatibility research project. The Windows x64 host owns orchestration and UI; Android application execution must occur in a separate, isolated guest. The current deliverable remains an APK inspection prototype and a runtime-control abstraction, not an emulator.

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
Windows x64 host controller
   |
   +--> Guest backend interface
             |
             v
       Isolated Android guest
             |
             +--> Android framework / Binder / ART
             +--> package manager / app processes
             +--> ADB or versioned host-guest RPC
             |
             v
       display / input / audio / logs
```

## Implemented components

### APK Inspector — prototype
Enumerates ZIP entries, enforces an entry-count ceiling, reads a bounded manifest, validates DEX headers and bounded map-list structure, and identifies common native ABI directories. It does not execute package content.

### Manifest Parser — initial AXML decoder
Reads Android binary XML string pools and start-element attributes to extract package name, version metadata, SDK declarations, and permissions. It requires real-world fixtures, additional format coverage, and fuzz testing before production use.

### DEX Analyzer — structural validation prototype
Checks standard DEX versions and the DEX 041 container header with the documented current offset limitation. It validates fixed-size tables and bounded map-list entries, verifies SHA-1 signature and Adler-32 checksum. Variable-size data, full cross-references, instruction decoding, and bytecode execution remain unimplemented.

### Guest Runtime Control — interface only
`IGuestRuntimeBackend` defines query, start, stop, install and launch operations. `UnavailableGuestRuntimeBackend` rejects all execution operations until a real isolated guest backend exists. This prevents the host CLI from implying that an APK has been installed or launched when no runtime is present.

## Future components

- **Android guest backend:** VM/emulator selection and lifecycle.
- **Control transport:** versioned, bounded host/guest RPC or ADB integration.
- **Android API bridge:** explicit API coverage and truthful unsupported behavior.
- **Native bridge:** JNI, Bionic, guest ABI and syscall boundaries.
- **Graphics bridge:** OpenGL ES/Vulkan, surfaces, synchronization and Windows window integration.
- **Application manager:** package inventory, runtime configuration, logs, lifecycle and cleanup.

## Security boundaries

- Treat APKs and archive entries as untrusted.
- Never execute DEX or load native APK libraries in the inspector process.
- Guest execution must remain outside the inspector process.
- Shared host folders are opt-in; no host administrator privileges are passed to the guest.
- Require a restricted process/VM boundary before executing third-party application code.

## Compatibility truth

Windows host architecture and Android guest ABI are separate dimensions. This phase targets Windows x64 only. Android guest ABI support must be explicitly implemented and tested.
