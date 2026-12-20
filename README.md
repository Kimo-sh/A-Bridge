# AstraBridge

**AstraBridge** is an experimental, open-source hybrid Android compatibility research engine for Windows 10/11, targeting x64 and ARM64 hosts.

Its long-term goal is to investigate a practical route to running selected Android application workloads on Windows by combining suitable AOSP components with Windows-facing compatibility layers.

> **Status: early development.** AstraBridge does not currently install or run Android applications. The repository currently contains a read-only APK inspection prototype. DEX entries are read with a 128 MiB safety ceiling for structural checks. Runtime compatibility is a multi-stage research and engineering effort.

## Implemented in source

- C++20 command-line APK inspector using libzip.
- ZIP entry inspection with a 100,000-entry limit.
- Android binary XML (AXML) manifest decoder for package/version fields, SDK declarations, declared permissions, application label, and component declarations.
- DEX 035/037/038/039/040 header validation, DEX 041 container-header validation, fixed-size identifier-table bounds checks, and bounded map-list consistency checks.
- Detection of common Android native ABI folders: `arm64-v8a`, `armeabi-v7a`, `x86_64`, and `x86`.
- Human-readable and JSON inspection reports.
- Basic unit tests and a Windows x64/ARM64 CI workflow (CI results must be checked in GitHub Actions).

These features are source-level implementation and have not yet been confirmed by a successful Windows CI run. The manifest decoder is a first implementation and needs broader real-world APK fixtures, including edge cases and fuzz testing.

## Not implemented

- Running or installing APKs.
- Executing DEX bytecode or hosting ART.
- Android Framework, Binder, or system services.
- Bionic/JNI compatibility or native library loading.
- CPU instruction translation.
- OpenGL ES/Vulkan translation.
- Application lifecycle manager or sandbox runtime.

## Architecture

1. **APK Inspector** — safely enumerates archive entries and reads bounded metadata.
2. **Manifest Parser** — decodes Android binary XML (AXML).
3. **DEX Analyzer** — validates the DEX header, fixed-size tables, and bounded map-list structure; it does not decode or execute bytecode.
4. **Runtime/ART Research** — investigate feasibility and dependencies before implementation.
5. **Android API Bridge** — implement only explicitly supported framework contracts.
6. **Native Bridge** — research JNI, Bionic, guest ABI, and process boundaries.
7. **Graphics Bridge** — research Vulkan/OpenGL ES and Windows surface integration.
8. **Application Manager** — future package and runtime lifecycle management.

CPU translation alone is not Android compatibility. Applications also depend on runtime behavior, framework APIs, system services, native libraries, graphics, media, input, storage, and package lifecycle semantics.

## Build on Windows

Requirements:
- Windows 10/11
- Visual Studio 2022 with C++ workload
- CMake 3.20+
- vcpkg

The repository includes a vcpkg manifest for libzip.

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For an ARM64 host build, use `-A ARM64` with an installed ARM64-capable Visual Studio toolchain.

Run the inspector:

```powershell
.\build\Release\astrabridge.exe C:\path\to\app.apk
```

## Repository layout

```text
include/abridge/       Public C++ interfaces
src/                   Implementation
tests/                 Unit tests
docs/                  Architecture and runtime plans
.github/workflows/     Windows CI
CMakeLists.txt         Build configuration
vcpkg.json             Dependency manifest
ROADMAP.md             Delivery roadmap
```

## Security

APK files are untrusted input. The inspector reads archive metadata and bounded manifest and DEX structural data only (DEX entries are limited to 128 MiB). It never executes DEX or loads native libraries. See [SECURITY.md](SECURITY.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Please report the exact Windows version, host architecture, compiler, CMake version, APK sample characteristics, and logs for reproducible issues.

## License

A license has not yet been selected. Until a license is added, do not assume the repository code is available for unrestricted reuse.
