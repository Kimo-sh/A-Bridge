#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace abridge {
struct DexSection { std::string name; std::uint32_t count{0}; std::uint32_t offset{0}; bool valid{false}; };
struct DexInfo {
 bool header_valid{false}; bool signature_valid{false}; bool checksum_valid{false}; bool sections_valid{false}; std::string version;
 std::uint32_t file_size{0},header_size{0},string_count{0},type_count{0},method_count{0},class_count{0};
 std::vector<DexSection> sections; std::vector<std::string> warnings;
};
class DexAnalyzer {
public:
 // Validates standard DEX headers, DEX 041 container metadata, and bounded map_list metadata.
 [[nodiscard]] DexInfo inspect_header(const std::vector<std::uint8_t>& bytes, std::uint64_t actual_file_size=0) const;
};
}
