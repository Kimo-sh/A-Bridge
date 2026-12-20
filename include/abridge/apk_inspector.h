#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace abridge {

struct ApkReport {
    std::filesystem::path file_path;
    bool archive_opened{false};
    bool has_manifest{false};
    std::vector<std::string> dex_files;
    std::vector<std::string> native_abis;
    std::vector<std::string> warnings;
};

class ApkInspector {
public:
    // Inspects the ZIP structure only. It never executes APK contents.
    [[nodiscard]] ApkReport inspect(const std::filesystem::path& apk_path) const;
};

} // namespace abridge
