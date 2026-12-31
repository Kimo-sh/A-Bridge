#include "abridge/android_emulator_discovery.h"

#include <cstdlib>
#include <system_error>

namespace abridge {
namespace {

std::filesystem::path environment_path(const char* name) {
    const char* value = std::getenv(name);
    if (value == nullptr || *value == '\\0') return {};
    return std::filesystem::path(value);
}

bool is_regular_file_checked(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) && !error;
}

bool looks_like_sdk(const std::filesystem::path& root) {
    return !root.empty() &&
        (is_regular_file_checked(root / "platform-tools" / "adb.exe") ||
         is_regular_file_checked(root / "emulator" / "emulator.exe"));
}

} // namespace

AndroidEmulatorDiscovery discover_android_emulator(
    const std::filesystem::path& configured_sdk_root) {
    AndroidEmulatorDiscovery result;
    if (!configured_sdk_root.empty()) {
        result.sdk_root = configured_sdk_root;
        result.sdk_root_source = "explicit";
    } else {
        result.sdk_root = environment_path("ANDROID_SDK_ROOT");
        if (!result.sdk_root.empty()) {
            result.sdk_root_source = "ANDROID_SDK_ROOT";
        } else {
            result.sdk_root = environment_path("ANDROID_HOME");
            if (!result.sdk_root.empty()) result.sdk_root_source = "ANDROID_HOME";
        }

        // Android Studio's standard Windows SDK installation location.
        // This avoids requiring users to configure environment variables manually.
        if (result.sdk_root.empty()) {
            const auto local_app_data = environment_path("LOCALAPPDATA");
            const auto user_profile = environment_path("USERPROFILE");
            const auto candidates = {
                local_app_data.empty() ? std::filesystem::path{} : local_app_data / "Android" / "Sdk",
                user_profile.empty() ? std::filesystem::path{} : user_profile / "AppData" / "Local" / "Android" / "Sdk"
            };
            for (const auto& candidate : candidates) {
                if (looks_like_sdk(candidate)) {
                    result.sdk_root = candidate;
                    result.sdk_root_source = "Windows default Android Studio SDK location";
                    break;
                }
            }
        }
    }

    if (result.sdk_root.empty()) {
        result.detail = "Android SDK was not found. Install Android SDK Platform-Tools and Android Emulator, or set ANDROID_SDK_ROOT.";
        return result;
    }

    result.sdk_root = result.sdk_root.lexically_normal();
    result.sdk_root_configured = true;
    result.emulator_executable = result.sdk_root / "emulator" / "emulator.exe";
    result.adb_executable = result.sdk_root / "platform-tools" / "adb.exe";
    result.emulator_found = is_regular_file_checked(result.emulator_executable);
    result.adb_found = is_regular_file_checked(result.adb_executable);
    result.ready = result.emulator_found && result.adb_found;

    if (result.ready) {
        result.detail = "Emulator and ADB executables were found. No guest has been started.";
    } else if (!result.emulator_found && !result.adb_found) {
        result.detail = "The configured SDK root contains neither emulator/emulator.exe nor platform-tools/adb.exe.";
    } else if (!result.emulator_found) {
        result.detail = "ADB was found, but emulator/emulator.exe is missing. Install Android Emulator from SDK Manager.";
    } else {
        result.detail = "The emulator was found, but platform-tools/adb.exe is missing. Install Android SDK Platform-Tools from SDK Manager.";
    }
    return result;
}

} // namespace abridge
