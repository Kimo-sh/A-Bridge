#include "abridge/apk_inspector.h"

#include <algorithm>
#include <array>
#include <zip.h>

namespace abridge {
namespace {

bool starts_with(const std::string& value, const std::string& prefix) {
    return value.size() >= prefix.size() &&
           value.compare(0, prefix.size(), prefix) == 0;
}

bool is_supported_abi(const std::string& abi) {
    static constexpr std::array<const char*, 4> supported{
        "arm64-v8a", "armeabi-v7a", "x86_64", "x86"
    };

    return std::any_of(supported.begin(), supported.end(),
        [&abi](const char* candidate) { return abi == candidate; });
}

} // namespace

ApkReport ApkInspector::inspect(const std::filesystem::path& apk_path) const {
    ApkReport report;
    report.file_path = apk_path;

    int error_code = 0;
    zip_t* archive = zip_open(apk_path.string().c_str(), ZIP_RDONLY, &error_code);
    if (archive == nullptr) {
        report.warnings.emplace_back("Unable to open APK as a ZIP archive.");
        return report;
    }

    report.archive_opened = true;
    const zip_int64_t entry_count = zip_get_num_entries(archive, 0);

    if (entry_count < 0) {
        report.warnings.emplace_back("Unable to enumerate archive entries.");
        zip_close(archive);
        return report;
    }

    for (zip_uint64_t index = 0;
         index < static_cast<zip_uint64_t>(entry_count);
         ++index) {
        const char* raw_name = zip_get_name(archive, index, ZIP_FL_ENC_GUESS);
        if (raw_name == nullptr) {
            report.warnings.emplace_back("An archive entry has no readable name.");
            continue;
        }

        const std::string name(raw_name);

        if (name == "AndroidManifest.xml") {
            report.has_manifest = true;
        }

        if (starts_with(name, "classes") &&
            name.size() > 6 &&
            name.ends_with(".dex")) {
            report.dex_files.push_back(name);
        }

        constexpr const char* lib_prefix = "lib/";
        if (starts_with(name, lib_prefix)) {
            const auto separator = name.find('/', 4);
            if (separator != std::string::npos) {
                const std::string abi = name.substr(4, separator - 4);
                if (is_supported_abi(abi) &&
                    std::find(report.native_abis.begin(),
                              report.native_abis.end(), abi) == report.native_abis.end()) {
                    report.native_abis.push_back(abi);
                }
            }
        }
    }

    if (zip_close(archive) != 0) {
        report.warnings.emplace_back("Archive close reported an error.");
    }

    std::sort(report.dex_files.begin(), report.dex_files.end());
    std::sort(report.native_abis.begin(), report.native_abis.end());
    return report;
}

} // namespace abridge
