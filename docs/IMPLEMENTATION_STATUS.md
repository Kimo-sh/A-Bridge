# Implementation status

AstraBridge is an experimental compatibility-engine research project. This repository is not an Android emulator and does not currently launch APKs.

## Current repository baseline

- C++20 command-line APK archive inspector.
- ZIP entry enumeration through libzip.
- Detection of AndroidManifest.xml, DEX entry names, and common Android native ABI folders.
- Architecture and staged roadmap documentation.

## Engineering rule

A feature is marked implemented only after source code exists, builds on a supported toolchain, and has tests. A design document or placeholder interface is not runtime support.

## Delivery stages

1. Harden APK archive handling and add automated tests.
2. Decode Android binary XML and extract package metadata.
3. Validate DEX headers and expose a machine-readable report.
4. Build a runtime feasibility prototype around ART and a narrowly scoped Android API surface.
5. Add isolated native ABI and graphics experiments.
6. Add application lifecycle management only after the runtime is safe and repeatably testable.

Windows x64 and Windows ARM64 are separate build/test targets. Host architecture support does not imply support for every guest APK ABI.
