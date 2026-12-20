#include "abridge/guest_runtime.h"

namespace abridge {

const char* to_string(GuestRuntimeState state) noexcept {
    switch (state) {
        case GuestRuntimeState::unavailable: return "unavailable";
        case GuestRuntimeState::stopped: return "stopped";
        case GuestRuntimeState::starting: return "starting";
        case GuestRuntimeState::running: return "running";
        case GuestRuntimeState::stopping: return "stopping";
        case GuestRuntimeState::failed: return "failed";
    }
    return "unknown";
}

GuestRuntimeInfo UnavailableGuestRuntimeBackend::query() const {
    return {
        "none",
        "Windows x64",
        GuestRuntimeState::unavailable,
        false,
        false,
        "No Android guest backend is integrated. APK execution is disabled."
    };
}

RuntimeResult UnavailableGuestRuntimeBackend::start() {
    return {false, "backend_unavailable", "Cannot start Android guest: no runtime backend is integrated."};
}

RuntimeResult UnavailableGuestRuntimeBackend::stop() {
    return {false, "backend_unavailable", "Cannot stop Android guest: no runtime backend is integrated."};
}

RuntimeResult UnavailableGuestRuntimeBackend::install_apk(const std::string& apk_path) {
    if (apk_path.empty()) {
        return {false, "invalid_argument", "APK path must not be empty."};
    }
    return {false, "backend_unavailable", "APK installation is disabled until an isolated Android guest is available."};
}

RuntimeResult UnavailableGuestRuntimeBackend::launch_app(const std::string& package_name) {
    if (package_name.empty()) {
        return {false, "invalid_argument", "Package name must not be empty."};
    }
    return {false, "backend_unavailable", "App launch is disabled until an isolated Android guest is available."};
}

} // namespace abridge
