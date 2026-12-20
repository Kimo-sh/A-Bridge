#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace abridge {
struct ManifestComponent {
    std::string type;
    std::string name;
    bool exported_present{false};
    bool exported{false};
};
struct ManifestInfo {
    bool parsed{false};
    bool binary_xml{false};
    std::string package_name;
    std::string version_name;
    std::string version_code;
    std::string min_sdk;
    std::string target_sdk;
    std::string application_label;
    std::vector<std::string> permissions;
    std::vector<ManifestComponent> components;
    std::vector<std::string> warnings;
};
class ManifestParser {
public:
    [[nodiscard]] ManifestInfo parse(const std::vector<std::uint8_t>& bytes) const;
};
}
