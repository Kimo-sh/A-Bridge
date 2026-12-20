#pragma once
#include "abridge/guest_runtime.h"
#include <string>
namespace abridge {
class AdbGuestRuntimeBackend final : public IGuestRuntimeBackend {
public:
 explicit AdbGuestRuntimeBackend(std::string avd_name = {});
 GuestRuntimeInfo query() const override;
 RuntimeResult start() override;
 RuntimeResult stop() override;
 RuntimeResult install_apk(const std::string& apk_path) override;
 RuntimeResult launch_app(const std::string& package_name) override;
 RuntimeResult list_apps() const;
 RuntimeResult app_info(const std::string& package_name) const;
private:
 std::string avd_name_;
};
} // namespace abridge
