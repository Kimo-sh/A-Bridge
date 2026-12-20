#pragma once

#include <string>

namespace abridge {

enum class GuestRuntimeState {
    unavailable,
    stopped,
    starting,
    running,
    stopping,
    failed
};

enum class RuntimeOperation {
    start,
    stop,
    install_apk,
    launch_app
};

struct RuntimeResult {
    bool success{false};
    std::string code;
    std::string message;
};

struct GuestRuntimeInfo {
    std::string backend_name;
    std::string host_architecture;
    GuestRuntimeState state{GuestRuntimeState::unavailable};
    bool backend_available{false};
    bool guest_running{false};
    std::string detail;
};

class IGuestRuntimeBackend {
public:
    virtual ~IGuestRuntimeBackend() = default;
    virtual GuestRuntimeInfo query() const = 0;
    virtual RuntimeResult start() = 0;
    virtual RuntimeResult stop() = 0;
    virtual RuntimeResult install_apk(const std::string& apk_path) = 0;
    virtual RuntimeResult launch_app(const std::string& package_name) = 0;
};

// Safe placeholder: it never executes APK content and never reports fake success.
// A real backend must replace this implementation after its isolation boundary is tested.
class UnavailableGuestRuntimeBackend final : public IGuestRuntimeBackend {
public:
    GuestRuntimeInfo query() const override;
    RuntimeResult start() override;
    RuntimeResult stop() override;
    RuntimeResult install_apk(const std::string& apk_path) override;
    RuntimeResult launch_app(const std::string& package_name) override;
};

const char* to_string(GuestRuntimeState state) noexcept;

} // namespace abridge
