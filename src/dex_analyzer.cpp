#include "abridge/dex_analyzer.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace abridge {
namespace {
std::uint32_t read32(const std::vector<std::uint8_t>& b, std::size_t p) {
    return static_cast<std::uint32_t>(b[p]) |
        (static_cast<std::uint32_t>(b[p + 1]) << 8) |
        (static_cast<std::uint32_t>(b[p + 2]) << 16) |
        (static_cast<std::uint32_t>(b[p + 3]) << 24);
}
struct TableDef {
    const char* name;
    std::size_t size_pos;
    std::size_t off_pos;
    std::uint32_t item_size;
};
}

DexInfo DexAnalyzer::inspect_header(const std::vector<std::uint8_t>& b,
                                    std::uint64_t actual_file_size) const {
    DexInfo out;
    if (b.size() < 112) {
        out.warnings.emplace_back("DEX header is shorter than 112 bytes.");
        return out;
    }
    if (b[0] != 'd' || b[1] != 'e' || b[2] != 'x' || b[3] != '\n' || b[7] != 0) {
        out.warnings.emplace_back("Invalid DEX magic.");
        return out;
    }

    out.version.assign(reinterpret_cast<const char*>(b.data() + 4), 3);
    if (out.version != "035" && out.version != "037" && out.version != "038" &&
        out.version != "039" && out.version != "040") {
        out.warnings.emplace_back(out.version == "041"\n            ? "DEX 041 container format is recognized but not yet supported by this analyzer."\n            : "DEX version is not in the supported version list.");
        return out;
    }

    out.file_size = read32(b, 32);
    out.header_size = read32(b, 36);
    if (out.header_size != 112) {
        out.warnings.emplace_back("Unexpected DEX header size.");
        return out;
    }
    if (read32(b, 40) != 0x12345678u) {
        out.warnings.emplace_back("Unsupported or invalid DEX endian tag.");
        return out;
    }
    if (actual_file_size == 0) actual_file_size = b.size();
    if (out.file_size < 112 || out.file_size > actual_file_size) {
        out.warnings.emplace_back("DEX file_size is inconsistent with the archive entry size.");
        return out;
    }
    out.header_valid = true;

    constexpr std::array<TableDef, 6> tables{{
        {"string_ids", 56, 60, 4}, {"type_ids", 64, 68, 4},
        {"proto_ids", 72, 76, 12}, {"field_ids", 80, 84, 8},
        {"method_ids", 88, 92, 8}, {"class_defs", 96, 100, 32}
    }};
    bool all_valid = true;
    for (const auto& table : tables) {
        const auto count = read32(b, table.size_pos);
        const auto offset = read32(b, table.off_pos);
        bool valid = true;
        if (count == 0) {
            valid = (offset == 0 || (offset <= out.file_size && offset % 4 == 0));
        } else {
            const std::uint64_t bytes_needed =
                static_cast<std::uint64_t>(count) * table.item_size;
            valid = offset >= 112 && offset % 4 == 0 && offset <= out.file_size &&
                bytes_needed <= static_cast<std::uint64_t>(out.file_size - offset);
        }
        out.sections.push_back({table.name, count, offset, valid});
        if (!valid) {
            all_valid = false;
            out.warnings.emplace_back(std::string("Invalid DEX section bounds or alignment: ") + table.name);
        }
    }

    out.string_count = read32(b, 56);
    out.type_count = read32(b, 64);
    out.method_count = read32(b, 88);
    out.class_count = read32(b, 96);

    const auto link_size = read32(b, 44);
    const auto link_off = read32(b, 48);
    const bool link_valid = link_size == 0
        ? link_off == 0
        : link_off >= 112 && link_off <= out.file_size &&
          link_size <= out.file_size - link_off;
    if (!link_valid) {
        all_valid = false;
        out.warnings.emplace_back("Invalid DEX link section bounds.");
    }

    const auto map_off = read32(b, 52);
    const bool map_valid = map_off == 0 ||
        (map_off >= 112 && map_off < out.file_size && map_off % 4 == 0);
    if (!map_valid) {
        all_valid = false;
        out.warnings.emplace_back("Invalid DEX map_list offset.");
    }

    const auto data_size = read32(b, 104);
    const auto data_off = read32(b, 108);
    const bool data_valid = data_size == 0
        ? data_off == 0
        : data_off >= 112 && data_off % 4 == 0 && data_off <= out.file_size &&
          data_size <= out.file_size - data_off && data_size % 4 == 0;
    if (!data_valid) {
        all_valid = false;
        out.warnings.emplace_back("Invalid DEX data section bounds or alignment.");
    }

    out.sections_valid = all_valid;
    return out;
}
}
