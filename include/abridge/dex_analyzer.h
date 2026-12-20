#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace abridge {
struct DexInfo {
    bool header_valid{false};
    std::string version;
    std::uint32_t file_size{0};
    std::uint32_t header_size{0};
    std::uint32_t string_count{0};
    std::uint32_t type_count{0};
    std::uint32_t method_count{0};
    std::uint32_t class_count{0};
    std::vector<std::string> warnings;
};
class DexAnalyzer {
public:
    // bytes must contain at least the fixed header; actual_file_size is the archive entry size.
    [[nodiscard]] DexInfo inspect_header(const std::vector<std::uint8_t>& bytes, std::uint64_t actual_file_size = 0) const;
};
}
