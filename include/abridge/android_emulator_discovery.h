#pragma once

#include <filesystem>
#include <string>

namespace abridge {

struct AndroidEmulatorDiscovery {
    std::filesystem::path sdk_root;
    std::filesystem::path emulator_executable;
    std::filesystem::path adb_executable;
    std::string sdk_root_source;
    bool sdk_root_configured{false};
    bool emulator_found{false};
    bool adb_found{false};
    bool ready{false};
    std::string detail;
};

// Inspects only a caller-supplied SDK root or ANDROID_SDK_ROOT / ANDROID_HOME.
// It never searches arbitrary directories and never launches discovered programs.
AndroidEmulatorDiscovery discover_android_emulator(
    const std::filesystem::path& configured_sdk_root = {});

} // namespace abridge
