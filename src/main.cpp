#include "abridge/apk_inspector.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: abridge <path-to-apk>\n";
        return 2;
    }

    const abridge::ApkInspector inspector;
    const abridge::ApkReport report = inspector.inspect(argv[1]);

    std::cout << "A-Bridge APK Inspector (prototype)\n";
    std::cout << "File: " << report.file_path.string() << '\n';
    std::cout << "Archive opened: " << (report.archive_opened ? "yes" : "no") << '\n';

    if (!report.archive_opened) {
        for (const auto& warning : report.warnings) {
            std::cerr << "Warning: " << warning << '\n';
        }
        return 1;
    }

    std::cout << "AndroidManifest.xml: "
              << (report.has_manifest ? "present" : "not found") << '\n';

    std::cout << "DEX files:\n";
    if (report.dex_files.empty()) {
        std::cout << "  (none found)\n";
    } else {
        for (const auto& file : report.dex_files) {
            std::cout << "  - " << file << '\n';
        }
    }

    std::cout << "Native ABIs:\n";
    if (report.native_abis.empty()) {
        std::cout << "  (none found)\n";
    } else {
        for (const auto& abi : report.native_abis) {
            std::cout << "  - " << abi << '\n';
        }
    }

    for (const auto& warning : report.warnings) {
        std::cerr << "Warning: " << warning << '\n';
    }

    return report.has_manifest ? 0 : 3;
}
