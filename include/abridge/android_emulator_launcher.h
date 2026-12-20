#pragma once

#include <string>

namespace abridge {

struct AndroidEmulatorLaunchResult {
    bool started{false};
    bool boot_completed{false};
    std::string serial;
    std::string detail;
};

// Starts only an AVD reported by the configured Android SDK and waits for
// Android's boot-completed property through ADB. Windows x64 implementation.
AndroidEmulatorLaunchResult start_android_emulator(const std::string& avd_name);

} // namespace abridge
