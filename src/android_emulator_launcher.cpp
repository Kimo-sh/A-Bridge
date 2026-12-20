#include "abridge/android_emulator_launcher.h"
#include "abridge/android_emulator_discovery.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace abridge {
namespace {

#ifdef _WIN32
std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), count) != count) return {};
    return result;
}

std::wstring quote_argument(const std::wstring& value) {
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') { ++slashes; continue; }
        if (ch == L'\"') {
            out.append(slashes * 2 + 1, L'\\');
            out.push_back(ch);
            slashes = 0;
            continue;
        }
        out.append(slashes, L'\\');
        slashes = 0;
        out.push_back(ch);
    }
    out.append(slashes * 2, L'\\');
    out.push_back(L'\"');
    return out;
}

struct ProcessOutput {
    bool launched{false};
    DWORD exit_code{ERROR_GEN_FAILURE};
    std::string output;
    std::string error;
};

ProcessOutput run_capture(const std::filesystem::path& executable,
                          const std::vector<std::string>& arguments,
                          DWORD timeout_ms) {
    ProcessOutput result;
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE read_pipe = nullptr, write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        result.error = "Unable to create process output pipe.";
        return result;
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    std::wstring command = quote_argument(executable.wstring());
    for (const auto& argument : arguments) {
        const auto wide = widen(argument);
        if (wide.empty() && !argument.empty()) {
            CloseHandle(read_pipe); CloseHandle(write_pipe);
            result.error = "An argument is not valid UTF-8.";
            return result;
        }
        command.push_back(L' ');
        command += quote_argument(wide);
    }
    std::vector<wchar_t> mutable_command(command.begin(), command.end());
    mutable_command.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = write_pipe;
    startup.hStdError = write_pipe;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessW(executable.c_str(), mutable_command.data(),
        nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, executable.parent_path().c_str(),
        &startup, &process);
    CloseHandle(write_pipe);
    if (!created) {
        CloseHandle(read_pipe);
        result.error = "Unable to start a verified SDK executable (Win32 error " +
            std::to_string(GetLastError()) + ").";
        return result;
    }
    result.launched = true;
    const auto deadline = GetTickCount64() + timeout_ms;
    bool finished = false;
    while (!finished) {
        DWORD available = 0;
        if (PeekNamedPipe(read_pipe, nullptr, 0, nullptr, &available, nullptr) && available) {
            char buffer[4096];
            DWORD read = 0;
            if (ReadFile(read_pipe, buffer, static_cast<DWORD>(std::min<std::size_t>(
                sizeof(buffer), available)), &read, nullptr) && read) {
                if (result.output.size() < 1024 * 1024) {
                    const auto keep = std::min<std::size_t>(read, 1024 * 1024 - result.output.size());
                    result.output.append(buffer, keep);
                }
            }
        }
        const DWORD wait = WaitForSingleObject(process.hProcess, 50);
        if (wait == WAIT_OBJECT_0) finished = true;
        else if (wait == WAIT_FAILED || GetTickCount64() >= deadline) {
            TerminateProcess(process.hProcess, ERROR_TIMEOUT);
            WaitForSingleObject(process.hProcess, 5000);
            result.error = "SDK command timed out or could not be monitored.";
            finished = true;
        }
    }
    DWORD exit_code = ERROR_GEN_FAILURE;
    GetExitCodeProcess(process.hProcess, &exit_code);
    result.exit_code = exit_code;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(read_pipe);
    return result;
}

bool contains_avd(const std::string& listing, const std::string& requested) {
    std::size_t begin = 0;
    while (begin <= listing.size()) {
        const auto end = listing.find_first_of("\r\n", begin);
        const auto line = listing.substr(begin, end == std::string::npos ? end : end - begin);
        if (line == requested) return true;
        if (end == std::string::npos) break;
        begin = end + 1;
    }
    return false;
}

std::string find_emulator_serial(const std::string& devices) {
    std::size_t begin = 0;
    while (begin <= devices.size()) {
        const auto end = devices.find_first_of("\r\n", begin);
        const auto line = devices.substr(begin, end == std::string::npos ? end : end - begin);
        if (line.rfind("emulator-", 0) == 0) {
            const auto tab = line.find('\t');
            if (tab != std::string::npos && line.substr(tab + 1).find("device") == 0)
                return line.substr(0, tab);
        }
        if (end == std::string::npos) break;
        begin = end + 1;
    }
    return {};
}
#endif

} // namespace

AndroidEmulatorLaunchResult start_android_emulator(const std::string& avd_name) {
    AndroidEmulatorLaunchResult result;
    if (avd_name.empty() || avd_name.size() > 128 ||
        std::any_of(avd_name.begin(), avd_name.end(), [](unsigned char c) {
            return c < 0x20 || c == 0x7f;
        })) {
        result.detail = "Invalid AVD name.";
        return result;
    }
#ifdef _WIN32
    const auto sdk = discover_android_emulator();
    if (!sdk.ready) {
        result.detail = sdk.detail;
        return result;
    }

    const auto accel = run_capture(sdk.emulator_executable, {"-accel-check"}, 15000);
    if (!accel.launched || accel.exit_code != 0) {
        result.detail = "Android Emulator acceleration check failed. Enable Windows Hypervisor Platform (WHPX) and hardware virtualization. " + accel.output;
        return result;
    }

    const auto avds = run_capture(sdk.emulator_executable, {"-list-avds"}, 15000);
    if (!avds.launched || avds.exit_code != 0 || !contains_avd(avds.output, avd_name)) {
        result.detail = "The requested AVD was not found in the configured SDK's -list-avds output.";
        return result;
    }

    const auto current = run_capture(sdk.adb_executable, {"devices"}, 10000);
    std::string serial = current.launched && current.exit_code == 0
        ? find_emulator_serial(current.output) : std::string{};
    if (!serial.empty()) {
        result.serial = serial;
        result.detail = "An Android emulator is already connected. Close it before starting the requested AVD, to avoid controlling the wrong guest.";
        return result;
    }
    {
        const auto avd_wide = widen(avd_name);
        if (avd_wide.empty()) {
            result.detail = "AVD name must be valid UTF-8.";
            return result;
        }
        std::wstring command = quote_argument(sdk.emulator_executable.wstring()) +
            L" -avd " + quote_argument(avd_wide) + L" -no-snapshot-load -no-boot-anim";
        std::vector<wchar_t> mutable_command(command.begin(), command.end());
        mutable_command.push_back(L'\0');
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(sdk.emulator_executable.c_str(), mutable_command.data(),
            nullptr, nullptr, FALSE, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP,
            nullptr, sdk.emulator_executable.parent_path().c_str(), &startup, &process)) {
            result.detail = "Failed to launch Android Emulator (Win32 error " +
                std::to_string(GetLastError()) + ").";
            return result;
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        result.started = true;
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(3);
    while (std::chrono::steady_clock::now() < deadline) {
        const auto devices = run_capture(sdk.adb_executable, {"devices"}, 10000);
        if (devices.launched && devices.exit_code == 0) {
            serial = find_emulator_serial(devices.output);
            if (!serial.empty()) {
                const auto boot = run_capture(sdk.adb_executable,
                    {"-s", serial, "shell", "getprop", "sys.boot_completed"}, 10000);
                auto boot_value = boot.output;
                boot_value.erase(std::remove_if(boot_value.begin(), boot_value.end(),
                    [](unsigned char c) { return std::isspace(c) != 0; }), boot_value.end());
                if (boot.launched && boot.exit_code == 0 && boot_value == "1") {
                    result.boot_completed = true;
                    result.serial = serial;
                    result.detail = "Android guest boot completed and ADB control channel is responsive.";
                    return result;
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
    result.serial = serial;
    result.detail = "Emulator process was started, but Android boot/ADB readiness was not confirmed within 3 minutes.";
    return result;
#else
    result.detail = "Android Emulator launch is currently supported on Windows x64 only.";
    return result;
#endif
}

} // namespace abridge
