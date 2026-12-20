# Contributing

Thanks for helping with Wizky.

## Current scope

The project is in early development. Contributions should prioritize safe static inspection, tests, reproducible builds, and architecture research. Do not add APK execution or native library loading to the inspector.

## Development setup

- C++20 compiler (Windows x64 target)
- CMake 3.20+
- vcpkg
- libzip (declared in vcpkg.json)

Build and test:

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Pull requests

- Keep changes focused.
- Add positive and negative tests for parsers.
- Treat all binary input as hostile.
- Avoid claiming support without reproducible test evidence.
- Document unsupported behavior and platform limitations.
