# Compatibility Matrix

This table describes intended targets, not currently verified runtime support.

| Dimension | Target | Current status |
|---|---|---|
| Windows host | Windows 10/11 x64 | Build target; CI result not yet verified |
| Windows host | Windows 10/11 ARM64 | Cross-compile target; runtime tests require native ARM64 Windows hardware |
| APK guest ABI | arm64-v8a | Detected in APK metadata only |
| APK guest ABI | armeabi-v7a | Detected in APK metadata only |
| APK guest ABI | x86_64 | Detected in APK metadata only |
| APK guest ABI | x86 | Detected in APK metadata only |
| Android runtime | ART | Not implemented |
| Android framework | Android APIs/system services | Not implemented |
| Native compatibility | JNI/Bionic | Not implemented |
| Graphics | OpenGL ES/Vulkan bridge | Not implemented |
| App execution | Launch/install APK | Not implemented |

A host build target must never be interpreted as guest ABI execution support. Runtime support is only claimed after a tested end-to-end implementation exists for the specific host/guest combination.
