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
    // Validates only the fixed DEX header. Does not interpret or execute bytecode.
    [[nodiscard]] DexInfo inspect_header(const std::vector<std::uint8_t>& bytes) const;
};
}
