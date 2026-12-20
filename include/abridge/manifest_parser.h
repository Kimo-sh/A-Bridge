#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace abridge {
struct ManifestInfo {
    bool parsed{false};
    bool binary_xml{false};
    std::string package_name;
    std::string version_name;
    std::string version_code;
    std::string min_sdk;
    std::string target_sdk;
    std::vector<std::string> permissions;
    std::vector<std::string> warnings;
};

// Decodes Android's binary XML resource format (AXML). It never executes APK code.
class ManifestParser {
public:
    [[nodiscard]] ManifestInfo parse(const std::vector<std::uint8_t>& bytes) const;
};
}
