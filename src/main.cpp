#include "abridge/apk_inspector.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2 || std::string(argv[1])=="--help" || std::string(argv[1])=="-h") {
        std::cout << "A-Bridge APK Inspector (experimental)\nUsage: abridge <path-to-apk>\n";
        return argc==2 ? 0 : 2;
    }
    const abridge::ApkInspector inspector;
    const auto report=inspector.inspect(argv[1]);
    std::cout << "A-Bridge APK Inspector 0.2\nFile: " << report.file_path.string()
              << "\nArchive opened: " << (report.archive_opened?"yes":"no") << '\n';
    if(!report.archive_opened) {
        for(const auto& w:report.warnings) std::cerr << "Warning: " << w << '\n';
        return 1;
    }
    std::cout << "Manifest: " << (report.has_manifest?"present":"missing") << '\n';
    if(report.manifest.parsed) {
        const auto& m=report.manifest;
        std::cout << "Package: " << m.package_name << '\n';
        if(!m.version_name.empty()) std::cout << "Version name: " << m.version_name << '\n';
        if(!m.version_code.empty()) std::cout << "Version code: " << m.version_code << '\n';
        if(!m.min_sdk.empty()) std::cout << "Minimum Android SDK: " << m.min_sdk << '\n';
        if(!m.target_sdk.empty()) std::cout << "Target Android SDK: " << m.target_sdk << '\n';
        std::cout << "Permissions (" << m.permissions.size() << "):\n";
        for(const auto& p:m.permissions) std::cout << "  - " << p << '\n';
    } else {
        std::cout << "Manifest metadata: unavailable (binary XML decoding may have failed)\n";
    }
    std::cout << "DEX files (" << report.dex_files.size() << "):\n";
    for(const auto& d:report.dex_details) {
        std::cout << "  - " << d.path << ": ";
        if(d.header.header_valid) {
            std::cout << "valid header, version " << d.header.version
                      << ", classes " << d.header.class_count
                      << ", methods " << d.header.method_count << '\n';
        } else {
            std::cout << "invalid/unreadable header\n";
            for(const auto& w:d.header.warnings) std::cout << "      warning: " << w << '\n';
        }
    }
    std::cout << "Native ABIs:";
    if(report.native_abis.empty()) std::cout << " none";
    for(const auto& abi:report.native_abis) std::cout << ' ' << abi;
    std::cout << '\n';
    for(const auto& w:report.warnings) std::cerr << "Warning: " << w << '\n';
    return report.has_manifest ? 0 : 3;
}
