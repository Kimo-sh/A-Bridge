#include "abridge/apk_inspector.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <utility>
#include <zip.h>

namespace abridge {
namespace {
bool starts_with(const std::string& value, const std::string& prefix) {
    return value.size() >= prefix.size() && value.compare(0, prefix.size(), prefix) == 0;
}
bool is_dex_entry(const std::string& name) {
    if (name == "classes.dex") return true;
    if (name.size() <= 11 || name.compare(0,7,"classes") != 0 || !name.ends_with(".dex")) return false;
    const auto digits_end=name.size()-4;
    if (digits_end<=7) return false;
    for(std::size_t i=7;i<digits_end;++i)
        if(name[i]<'0' || name[i]>'9') return false;
    return true;
}
bool is_supported_abi(const std::string& abi) {
    static constexpr std::array<const char*, 4> supported{"arm64-v8a", "armeabi-v7a", "x86_64", "x86"};
    return std::any_of(supported.begin(), supported.end(), [&abi](const char* candidate) { return abi == candidate; });
}
bool read_entry(zip_t* archive, zip_uint64_t index, std::uint64_t limit, std::vector<std::uint8_t>& out) {
    zip_stat_t st; zip_stat_init(&st);
    if (zip_stat_index(archive, index, 0, &st) != 0 || !(st.valid & ZIP_STAT_SIZE)) return false;
    if (st.size > limit || st.size > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) return false;
    zip_file_t* file = zip_fopen_index(archive, index, 0);
    if (!file) return false;
    out.resize(static_cast<std::size_t>(st.size));
    std::size_t offset = 0;
    while (offset < out.size()) {
        const auto got = zip_fread(file, out.data() + offset, out.size() - offset);
        if (got <= 0) { zip_fclose(file); out.clear(); return false; }
        offset += static_cast<std::size_t>(got);
    }
    if (zip_fclose(file) != 0) { out.clear(); return false; }
    return true;
}

}
ApkReport ApkInspector::inspect(const std::filesystem::path& apk_path) const {
    ApkReport report; report.file_path = apk_path;
    int error_code = 0;
    zip_t* archive = zip_open(apk_path.string().c_str(), ZIP_RDONLY, &error_code);
    if (!archive) { report.warnings.emplace_back("Unable to open APK as a ZIP archive."); return report; }
    report.archive_opened = true;
    const zip_int64_t count = zip_get_num_entries(archive, 0);
    if (count < 0) { report.warnings.emplace_back("Unable to enumerate archive entries."); zip_close(archive); return report; }
    if (count > 100000) { report.warnings.emplace_back("Archive entry count exceeds the 100,000-entry safety limit."); zip_close(archive); return report; }

    ManifestParser manifest_parser;
    DexAnalyzer dex_analyzer;
    bool manifest_seen = false;
    constexpr std::uint64_t max_total_inspection_bytes = 256u * 1024u * 1024u;
    std::uint64_t remaining_inspection_bytes = max_total_inspection_bytes;
    for (zip_uint64_t i=0; i<static_cast<zip_uint64_t>(count); ++i) {
        const char* raw = zip_get_name(archive, i, ZIP_FL_ENC_GUESS);
        if (!raw) { report.warnings.emplace_back("An archive entry has no readable name."); continue; }
        const std::string name(raw);
        if (name.size() > 4096) { report.warnings.emplace_back("Archive entry name exceeds the 4 KiB inspection limit."); continue; }
        if (name == "AndroidManifest.xml") {
            if (manifest_seen) { report.warnings.emplace_back("Duplicate AndroidManifest.xml entry; later copy ignored."); continue; }
            manifest_seen = true;
            report.has_manifest = true;
            std::vector<std::uint8_t> bytes;
            const auto limit = std::min<std::uint64_t>(4u*1024u*1024u, remaining_inspection_bytes);
            if (read_entry(archive, i, limit, bytes)) {
                remaining_inspection_bytes -= static_cast<std::uint64_t>(bytes.size());
                report.manifest = manifest_parser.parse(bytes);
            } else {
                report.warnings.emplace_back(remaining_inspection_bytes == 0
                    ? "Manifest skipped because the 256 MiB total inspection budget is exhausted."
                    : "Manifest could not be read or exceeded its per-entry/remaining inspection limit.");
            }
            report.warnings.insert(report.warnings.end(), report.manifest.warnings.begin(), report.manifest.warnings.end());
        }
        if (is_dex_entry(name)) {
            report.dex_files.push_back(name);
            std::vector<std::uint8_t> dex_bytes;
            constexpr std::uint64_t max_dex_size = 128u * 1024u * 1024u;
            const auto limit = std::min(max_dex_size, remaining_inspection_bytes);
            if (read_entry(archive, i, limit, dex_bytes)) {
                remaining_inspection_bytes -= static_cast<std::uint64_t>(dex_bytes.size());
                auto dex_info = dex_analyzer.inspect_header(dex_bytes, dex_bytes.size());
                report.warnings.insert(report.warnings.end(), dex_info.warnings.begin(), dex_info.warnings.end());
                report.dex_details.push_back({name, std::move(dex_info)});
            } else {
                DexInfo invalid;
                invalid.warnings.emplace_back(remaining_inspection_bytes == 0
                    ? "DEX skipped because the 256 MiB total inspection budget is exhausted."
                    : "DEX could not be read or exceeded the 128 MiB per-entry/remaining inspection limit.");
                report.dex_details.push_back({name, std::move(invalid)});
            }
        }
        if (starts_with(name,"lib/")) {
            const auto separator=name.find('/',4);
            if (separator!=std::string::npos) {
                const std::string abi=name.substr(4,separator-4);
                if (is_supported_abi(abi) && std::find(report.native_abis.begin(),report.native_abis.end(),abi)==report.native_abis.end())
                    report.native_abis.push_back(abi);
            }
        }
    }
    if (zip_close(archive)!=0) report.warnings.emplace_back("Archive close reported an error.");
    std::sort(report.dex_files.begin(),report.dex_files.end());
    std::sort(report.native_abis.begin(),report.native_abis.end());
    return report;
}
}
