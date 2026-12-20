# A-Bridge Architecture (Draft)

## Design principle

A-Bridge is planned as a hybrid compatibility project. It may reuse appropriate AOSP components while implementing Windows-facing adapters where required. The design is exploratory; no Android application runtime is implemented in this prototype.

## High-level pipeline

```text
APK package
   |
   v
APK Inspector ----> Manifest Parser ----> Package metadata
   |                       |
   v                       v
DEX Analyzer          Dependency map
                           |
             +-------------+-------------+
             |             |             |
             v             v             v
         ART layer    Android API    Native Bridge
                       Bridge       (JNI / Bionic / ABI)
             |             |             |
             +-------------+-------------+
                           |
                     Graphics Bridge
                    (OpenGL ES / Vulkan)
                           |
                    Application Manager
                           |
                       Windows host
```

## Components

### 1. APK Inspector

Read-only ZIP package inspection. The current prototype detects the manifest entry, DEX filenames, and known native ABI directory names. It does not decode binary XML or validate package signatures.

### 2. Manifest Parser

Future work: decode Android binary XML and extract package name, version, SDK constraints, permissions, activities, services, and native library requirements. Parsing must be bounds-checked because APK data is untrusted.

### 3. DEX Analyzer

Future work: validate DEX headers, versions, table bounds, and class metadata. Analysis must not execute bytecode.

### 4. ART Integration

Investigate whether a supported ART build can be hosted or adapted. This requires careful study of runtime dependencies, system services, garbage collection, threading, and licensing.

### 5. Android API Bridge

Provide selected Android framework APIs and services to applications. API coverage must be explicit; a small compatibility subset is more realistic than claiming full Android framework support.

### 6. Native Bridge

Investigate JNI behavior, Bionic libc dependencies, and guest ABI support. CPU instruction translation by itself does not provide Android native compatibility.

### 7. Graphics Bridge

Investigate OpenGL ES and Vulkan translation/interoperability, including driver capabilities, synchronization, and surface/window integration.

### 8. Application Manager

Future work: package inventory, configuration, runtime lifecycle, logs, and clean removal.

## Security boundaries

- Treat APK files and all archive entries as untrusted.
- Enforce size and count limits before reading entry contents.
- Do not execute DEX or load native libraries in the inspector.
- Keep future application execution isolated from the host.
- Validate all binary offsets, lengths, and metadata before use.

## Current limitations

The current code only inspects ZIP entry names. It does not launch applications, emulate Android, translate CPU instructions, implement Android APIs, or provide a sandbox.
