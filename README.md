# A-Bridge

**A-Bridge** is an experimental, open-source hybrid Android compatibility and translation engine for Windows.

Its long-term goal is to investigate the components required to inspect Android packages and, eventually, host selected Android application workloads on Windows through a combination of Android runtime integration and compatibility layers.

> **Status: early prototype.** A-Bridge does not currently run Android applications. The first milestone is package inspection, not execution. The code in this repository is an initial, untested scaffold.

## Goals

- Target Windows 10/11 on x64 and ARM64.
- Use a hybrid architecture: reuse suitable Android Open Source Project (AOSP) components where practical, while developing independent Windows-facing compatibility layers.
- Start with safe, read-only APK inspection.
- Keep CPU architecture, Android runtime, native ABI, framework APIs, and graphics compatibility as separate engineering concerns.

## Current prototype

The first module, **APK Inspector**, reads an APK as a ZIP archive and reports:
- Whether `AndroidManifest.xml` is present.
- DEX files found in the package.
- Native library ABI folders found under `lib/`.

It does not parse the binary Android manifest yet, execute DEX, load native libraries, or install applications.

## Planned architecture

1. **APK Inspector** — package structure and metadata.
2. **Manifest Parser** — decode binary XML and extract package metadata.
3. **DEX Analyzer** — inspect DEX headers and code metadata.
4. **ART Integration** — investigate hosting or adapting Android Runtime components.
5. **Android API Bridge** — map selected Android framework APIs to host services.
6. **Native Bridge** — investigate JNI, Bionic, and guest ABI compatibility.
7. **Graphics Bridge** — investigate OpenGL ES/Vulkan interoperability.
8. **Application Manager** — manage packages and runtime sessions.

CPU instruction translation alone is insufficient: Android applications also depend on framework APIs, system services, Bionic, JNI, runtime behavior, and graphics interfaces.

## Repository layout

```text
A-Bridge/
├── CMakeLists.txt
├── include/abridge/apk_inspector.h
├── src/
│   ├── apk_inspector.cpp
│   └── main.cpp
├── docs/ARCHITECTURE.md
└── ROADMAP.md
```

## Build prerequisites

- Windows 10/11
- CMake 3.20 or newer
- A C++20 compiler (Visual Studio 2022 recommended)
- libzip development package available through your package manager or CMake toolchain

Example with vcpkg:

```powershell
vcpkg install libzip:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

Run the inspector:

```powershell
.uildReleaseabridge.exe path	oapplication.apk
```

The exact executable path can vary by generator and build configuration.

## Safety

APK files are untrusted input. The initial inspector treats packages as archives and does not execute their contents. Do not add execution or native loading to the inspector. Future runtime components must be isolated and designed with explicit security boundaries.

## Contributing

Issues and pull requests are welcome. Please include the Windows version, host architecture, compiler, CMake version, and reproduction steps when reporting build problems.

## License

No license has been selected yet. Until a license file is added, all rights remain with the copyright holder; do not assume the code is available for unrestricted reuse.
