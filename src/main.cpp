#include "abridge/apk_inspector.h"
#include "abridge/guest_runtime.h"
#include "abridge/adb_guest_runtime.h"
#include "abridge/android_emulator_discovery.h"
#include "abridge/android_emulator_launcher.h"
#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {
int print_host_info(bool json) {
#ifdef _WIN32
    SYSTEM_INFO info{};
    GetNativeSystemInfo(&info);
    const bool amd64 = info.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64;
    const bool firmware_virtualization = IsProcessorFeaturePresent(21) != 0;
    const bool hypervisor_present = IsProcessorFeaturePresent(34) != 0;
    const abridge::AdbGuestRuntimeBackend backend;
    const auto runtime = backend.query();
    if (json) {
        std::cout << "{\n  \"host_os\": \"Windows\",\n  \"architecture\": \"" << (amd64 ? "x64" : "other")
                  << "\",\n  \"firmware_virtualization_enabled\": " << (firmware_virtualization ? "true" : "false")
                  << ",\n  \"hypervisor_present\": " << (hypervisor_present ? "true" : "false")
                  << ",\n  \"runtime_backend_integrated\": true"
                  << ",\n  \"runtime_backend_available\": " << (runtime.backend_available ? "true" : "false")
                  << ",\n  \"guest_running\": " << (runtime.guest_running ? "true" : "false") << "\n}\n";
    } else {
        std::cout << "Wizky host capability report\n"
                  << "Host OS: Windows\n"
                  << "Architecture: " << (amd64 ? "x64" : "unsupported") << '\n'
                  << "Firmware virtualization enabled: " << (firmware_virtualization ? "yes" : "no") << '\n'
                  << "Hypervisor detected: " << (hypervisor_present ? "yes" : "no") << '\n'
                  << "Android runtime backend: ADB emulator bridge (experimental)\n"
                  << "ADB backend available: " << (runtime.backend_available ? "yes" : "no") << '\n'
                  << "Android guest running: " << (runtime.guest_running ? "yes" : "no") << '\n';
    }
    return amd64 ? 0 : 2;
#else
    if (json) std::cout << "{\n  \"host_os\": \"unsupported\",\n  \"runtime_backend_integrated\": true,\n  \"runtime_backend_available\": false\n}\n";
    else std::cout << "Host capability detection is currently implemented for Windows only.\n";
    return 2;
#endif
}
std::string json_escape(const std::string& value) {
    std::string out;
    for(unsigned char c:value) {
        switch(c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: if(c<0x20) out += '?'; else out += static_cast<char>(c);
        }
    }
    return out;
}
void print_json(const abridge::ApkReport& r) {
    std::cout << "{\n  \"file\": \"" << json_escape(r.file_path.string())
              << "\",\n  \"archive_opened\": " << (r.archive_opened?"true":"false")
              << ",\n  \"manifest_present\": " << (r.has_manifest?"true":"false")
              << ",\n  \"manifest_parsed\": " << (r.manifest.parsed?"true":"false")
              << ",\n  \"package\": \"" << json_escape(r.manifest.package_name)
              << "\",\n  \"version_name\": \"" << json_escape(r.manifest.version_name)
              << "\",\n  \"version_code\": \"" << json_escape(r.manifest.version_code)
              << "\",\n  \"min_sdk\": \"" << json_escape(r.manifest.min_sdk)
              << "\",\n  \"target_sdk\": \"" << json_escape(r.manifest.target_sdk)
              << "\",\n  \"application_label\": \"" << json_escape(r.manifest.application_label)
              << "\",\n  \"permissions\": [";
    for(std::size_t i=0;i<r.manifest.permissions.size();++i)
        std::cout << (i?", ":"") << "\"" << json_escape(r.manifest.permissions[i]) << "\"";
    std::cout << "],\n  \"components\": [";
    for(std::size_t i=0;i<r.manifest.components.size();++i) {
        const auto& c=r.manifest.components[i];
        std::cout << (i?", ":"") << "{\"type\":\"" << json_escape(c.type)
                  << "\",\"name\":\"" << json_escape(c.name)
                  << "\",\"exported_present\":" << (c.exported_present?"true":"false")
                  << ",\"exported\":" << (c.exported?"true":"false") << "}";
    }
    std::cout << "],\n  \"dex\": [";
    for(std::size_t i=0;i<r.dex_details.size();++i) {
        const auto& d=r.dex_details[i];
        std::cout << (i?", ":"") << "{\"path\":\"" << json_escape(d.path)
                  << "\",\"header_valid\":" << (d.header.header_valid?"true":"false")
                  << ",\"version\":\"" << json_escape(d.header.version) << "\""
                  << ",\"signature_valid\":" << (d.header.signature_valid?"true":"false")
                  << ",\"checksum_valid\":" << (d.header.checksum_valid?"true":"false")
                  << ",\"sections_valid\":" << (d.header.sections_valid?"true":"false")
                  << ",\"classes\":" << d.header.class_count
                  << ",\"methods\":" << d.header.method_count << "}";
    }
    std::cout << "],\n  \"native_abis\": [";
    for(std::size_t i=0;i<r.native_abis.size();++i)
        std::cout << (i?", ":"") << "\"" << json_escape(r.native_abis[i]) << "\"";
    std::cout << "],\n  \"warnings\": [";
    for(std::size_t i=0;i<r.warnings.size();++i)
        std::cout << (i?", ":"") << "\"" << json_escape(r.warnings[i]) << "\"";
    std::cout << "]\n}\n";
}
}
int print_emulator_info(bool json) {
    const auto info = abridge::discover_android_emulator();
    if (json) {
        std::cout << "{\n  \"sdk_root_configured\": " << (info.sdk_root_configured ? "true" : "false")
                  << ",\n  \"sdk_root\": \"" << json_escape(info.sdk_root.string())
                  << "\",\n  \"sdk_root_source\": \"" << json_escape(info.sdk_root_source)
                  << "\",\n  \"emulator_found\": " << (info.emulator_found ? "true" : "false")
                  << ",\n  \"adb_found\": " << (info.adb_found ? "true" : "false")
                  << ",\n  \"ready\": " << (info.ready ? "true" : "false")
                  << ",\n  \"guest_started\": false"
                  << ",\n  \"detail\": \"" << json_escape(info.detail) << "\"\n}\n";
    } else {
        std::cout << "Wizky Android Emulator discovery\n"
                  << "SDK root configured: " << (info.sdk_root_configured ? "yes" : "no") << '\n'
                  << "SDK root: " << (info.sdk_root.empty() ? "(not set)" : info.sdk_root.string()) << '\n'
                  << "SDK source: " << (info.sdk_root_source.empty() ? "(none)" : info.sdk_root_source) << '\n'
                  << "Emulator executable: " << (info.emulator_found ? "found" : "missing") << '\n'
                  << "ADB executable: " << (info.adb_found ? "found" : "missing") << '\n'
                  << "Discovery ready: " << (info.ready ? "yes" : "no") << '\n'
                  << "Guest started: no\n" << info.detail << '\n';
    }
    return info.ready ? 0 : 1;
}
int print_emulator_start(const std::string& avd_name) {
    const auto result = abridge::start_android_emulator(avd_name);
    std::cout << "Wizky Android Emulator startup\n"
              << "Process started: " << (result.started ? "yes" : "no") << '\n'
              << "Android boot completed: " << (result.boot_completed ? "yes" : "no") << '\n'
              << "ADB serial: " << (result.serial.empty() ? "(not connected)" : result.serial) << '\n'
              << result.detail << '\n';
    return result.boot_completed ? 0 : 1;
}
int print_runtime_action(const std::string& action,const std::string& argument = {}) {
    abridge::AdbGuestRuntimeBackend backend(action=="start"?argument:std::string{});
    abridge::RuntimeResult result;
    if(action=="start") result=backend.start();
    else if(action=="stop") result=backend.stop();
    else if(action=="install") result=backend.install_apk(argument);
    else if(action=="launch") result=backend.launch_app(argument);
    else { std::cerr << "Unknown runtime action." << std::endl; return 2; }
    std::cout << "Wizky runtime " << action << std::endl
              << "Success: " << (result.success?"yes":"no") << std::endl
              << "Code: " << result.code << std::endl
              << result.message << std::endl;
    return result.success?0:1;
}
bool valid_package_text(const std::string& p) {
    if(p.empty() || p.size()>255) return false;
    bool segment_start=true;
    for(unsigned char ch:p) {
        if(ch=='.') { if(segment_start) return false; segment_start=true; continue; }
        if(segment_start) {
            if(!((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||ch=='_')) return false;
            segment_start=false;
        } else if(!((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||
                    (ch>='0'&&ch<='9')||ch=='_')) return false;
    }
    return !segment_start;
}
int print_installed_apps(bool json=false) {
    const abridge::AdbGuestRuntimeBackend backend;
    const auto result = backend.list_apps();
    if(!result.success) {
        if(json) std::cout << "{\"success\":false,\"code\":\""
                           << json_escape(result.code) << "\",\"error\":\""
                           << json_escape(result.message) << "\"}\n";
        else std::cout << "Wizky installed Android applications\nSuccess: no\nCode: "
                       << result.code << '\n' << result.message << '\n';
        return 1;
    }
    std::vector<std::string> packages;
    std::size_t pos=0;
    while(pos<result.message.size()) {
        const auto end=result.message.find_first_of("\r\n",pos);
        const auto line=result.message.substr(pos,end==std::string::npos?end:end-pos);
        if(line.rfind("package:",0)==0) {
            const auto name=line.substr(8);
            if(valid_package_text(name)) packages.push_back(name);
        }
        if(end==std::string::npos) break;
        pos=end+1;
    }
    std::sort(packages.begin(),packages.end());
    packages.erase(std::unique(packages.begin(),packages.end()),packages.end());
    if(json) {
        std::cout << "{\"success\":true,\"count\":" << packages.size() << ",\"packages\":[";
        for(std::size_t i=0;i<packages.size();++i)
            std::cout << (i?",":"") << "\"" << json_escape(packages[i]) << "\"";
        std::cout << "]}\n";
    } else {
        std::cout << "Wizky installed Android applications\nCount: " << packages.size() << '\n';
        for(const auto& name:packages) std::cout << " - " << name << '\n';
    }
    return 0;
}
int print_app_info(const std::string& package_name, bool json=false) {
    const abridge::AdbGuestRuntimeBackend backend;
    const auto result = backend.app_info(package_name);
    if(json) {
        std::cout << "{\n  \"success\": " << (result.success ? "true" : "false")
                  << ",\n  \"package\": \"" << json_escape(package_name)
                  << "\",\n  \"code\": \"" << json_escape(result.code)
                  << "\",\n  \"details\": \"" << json_escape(result.message) << "\"\n}\n";
    } else {
        std::cout << "Wizky Android package details\n"
                  << "Package: " << package_name << '\n'
                  << "Success: " << (result.success ? "yes" : "no") << '\n'
                  << "Code: " << result.code << '\n' << result.message;
        if(result.message.empty() || result.message.back()!='\n') std::cout << '\n';
    }
    return result.success ? 0 : 1;
}
int print_runtime_info(bool json) {
    const abridge::AdbGuestRuntimeBackend backend;
    const auto info = backend.query();
    if (json) {
        std::cout << "{\n  \"backend\": \"" << json_escape(info.backend_name)
                  << "\",\n  \"host_architecture\": \"" << json_escape(info.host_architecture)
                  << "\",\n  \"state\": \"" << abridge::to_string(info.state)
                  << "\",\n  \"backend_available\": " << (info.backend_available ? "true" : "false")
                  << ",\n  \"guest_running\": " << (info.guest_running ? "true" : "false")
                  << ",\n  \"apk_execution_enabled\": " << (info.guest_running ? "true" : "false")
                  << ",\n  \"detail\": \"" << json_escape(info.detail) << "\"\n}\n";
    } else {
        std::cout << "Wizky Android guest runtime status" << std::endl
                  << "Guest backend: " << info.backend_name << std::endl
                  << "Host architecture: " << info.host_architecture << std::endl
                  << "State: " << abridge::to_string(info.state) << std::endl
                  << "Backend available: " << (info.backend_available ? "yes" : "no") << std::endl
                  << "Guest running: " << (info.guest_running ? "yes" : "no") << std::endl
                  << "APK execution: " << (info.guest_running ? "available via ADB" : "waiting for guest") << std::endl
                  << info.detail << std::endl;
    }
    return 0;
}
int main(int argc,char* argv[]) {
    if(argc==3 && std::string(argv[1])=="--runtime-start") return print_runtime_action("start",argv[2]);
    if(argc==2 && std::string(argv[1])=="--runtime-stop") return print_runtime_action("stop");
    if(argc==2 && std::string(argv[1])=="--list-apps") return print_installed_apps();
    if(argc==3 && std::string(argv[1])=="--list-apps" && std::string(argv[2])=="--json") return print_installed_apps(true);
    if(argc==3 && std::string(argv[1])=="--app-info") return print_app_info(argv[2]);
    if(argc==4 && std::string(argv[1])=="--app-info" && std::string(argv[3])=="--json") return print_app_info(argv[2],true);
    if(argc==3 && std::string(argv[1])=="--install-apk") return print_runtime_action("install",argv[2]);
    if(argc==3 && std::string(argv[1])=="--launch-app") return print_runtime_action("launch",argv[2]);
    if(argc>=2 && (std::string(argv[1])=="--runtime-start" || std::string(argv[1])=="--runtime-stop" ||
       std::string(argv[1])=="--install-apk" || std::string(argv[1])=="--launch-app" || std::string(argv[1])=="--list-apps" || std::string(argv[1])=="--app-info")) {
        std::cerr << "Usage: wizky --runtime-start <avd-name> | --runtime-stop | --list-apps [--json] | --app-info <package> [--json] | --install-apk <path> | --launch-app <package>\\n";
        return 2;
    }
    if (argc == 3 && std::string(argv[1]) == "--emulator-start")
        return print_emulator_start(argv[2]);
    if (argc >= 2 && std::string(argv[1]) == "--emulator-start") {
        std::cerr << "Usage: wizky --emulator-start <avd-name>\n";
        return 2;
    }
    if (argc >= 2 && std::string(argv[1]) == "--emulator-info") {
        if (argc == 2) return print_emulator_info(false);
        if (argc == 3 && std::string(argv[2]) == "--json") return print_emulator_info(true);
        std::cerr << "Usage: wizky --emulator-info [--json]\n";
        return 2;
    }
    if (argc >= 2 && std::string(argv[1]) == "--runtime-info") {
        if (argc == 2) return print_runtime_info(false);
        if (argc == 3 && std::string(argv[2]) == "--json") return print_runtime_info(true);
        std::cerr << "Usage: wizky --runtime-info [--json]\n";
        return 2;
    }
    if (argc >= 2 && std::string(argv[1]) == "--host-info") {
        if (argc == 2) return print_host_info(false);
        if (argc == 3 && std::string(argv[2]) == "--json") return print_host_info(true);
        std::cerr << "Usage: wizky --host-info [--json]\n";
        return 2;
    }
    bool json=false;
    std::string path;
    if(argc==2 && (std::string(argv[1])=="--help" || std::string(argv[1])=="-h")) {
        std::cout << "Wizky APK Inspector 0.3\nUsage: wizky <path-to-apk> [--json]\n       wizky --host-info [--json]\n       wizky --runtime-info [--json]\n       wizky --emulator-info [--json]\n       wizky --emulator-start <avd-name>\n       wizky --runtime-start <avd-name>\n       wizky --runtime-stop\n       wizky --list-apps [--json]\n       wizky --app-info <package> [--json]\n       wizky --install-apk <path>\n       wizky --launch-app <package>\n";
        return 0;
    }
    if(argc==2) path=argv[1];
    else if(argc==3 && std::string(argv[2])=="--json") { path=argv[1]; json=true; }
    else if(argc==3 && std::string(argv[1])=="--json") { path=argv[2]; json=true; }
    else {
        std::cerr << "Usage: wizky <path-to-apk> [--json]\n";
        return 2;
    }
    const abridge::ApkInspector inspector;
    const auto report=inspector.inspect(path);
    if(json) { print_json(report); return report.archive_opened?0:1; }
    std::cout << "Wizky APK Inspector 0.3\nFile: " << report.file_path.string()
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
        if(!m.application_label.empty()) std::cout << "Application label: " << m.application_label << '\n';
        std::cout << "Permissions (" << m.permissions.size() << "):\n";
        for(const auto& p:m.permissions) std::cout << "  - " << p << '\n';
        std::cout << "Components (" << m.components.size() << "):\n";
        for(const auto& c:m.components) std::cout << "  - " << c.type << ": " << c.name << (c.exported_present ? (c.exported ? " [exported]" : " [not exported]") : " [exported unspecified]") << '\n';
    } else std::cout << "Manifest metadata: unavailable\n";
    std::cout << "DEX files (" << report.dex_files.size() << "):\n";
    for(const auto& d:report.dex_details) {
        std::cout << "  - " << d.path << ": ";
        if(d.header.header_valid)
            std::cout << "valid header, version " << d.header.version << ", signature " << (d.header.signature_valid?"valid":"invalid") << ", checksum " << (d.header.checksum_valid?"valid":"invalid") << ", sections " << (d.header.sections_valid?"valid":"invalid") << ", classes " << d.header.class_count << ", methods " << d.header.method_count << '\n';
        else std::cout << "invalid/unreadable header\n";
    }
    std::cout << "Native ABIs:";
    if(report.native_abis.empty()) std::cout << " none";
    for(const auto& abi:report.native_abis) std::cout << ' ' << abi;
    std::cout << '\n';
    for(const auto& w:report.warnings) std::cerr << "Warning: " << w << '\n';
    return report.has_manifest?0:3;
}
