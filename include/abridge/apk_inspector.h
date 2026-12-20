#pragma once
#include "abridge/dex_analyzer.h"
#include "abridge/manifest_parser.h"
#include <filesystem>
#include <string>
#include <vector>

namespace abridge {
struct DexFileReport {
    std::string path;
    DexInfo header;
};
struct ApkReport {
    std::filesystem::path file_path;
    bool archive_opened{false};
    bool has_manifest{false};
    ManifestInfo manifest;
    std::vector<std::string> dex_files;
    std::vector<DexFileReport> dex_details;
    std::vector<std::string> native_abis;
    std::vector<std::string> warnings;
};
class ApkInspector {
public:
    // Inspects an APK as untrusted data. Never executes DEX or loads native libraries.
    [[nodiscard]] ApkReport inspect(const std::filesystem::path& apk_path) const;
};
}
