#include "abridge/dex_analyzer.h"
#include "abridge/manifest_parser.h"
#include <algorithm>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

static void put16(std::vector<std::uint8_t>& b, std::size_t p, std::uint16_t v) {
    b[p] = static_cast<std::uint8_t>(v);
    b[p + 1] = static_cast<std::uint8_t>(v >> 8);
}
static void put32(std::vector<std::uint8_t>& b, std::size_t p, std::uint32_t v) {
    b[p] = static_cast<std::uint8_t>(v);
    b[p + 1] = static_cast<std::uint8_t>(v >> 8);
    b[p + 2] = static_cast<std::uint8_t>(v >> 16);
    b[p + 3] = static_cast<std::uint8_t>(v >> 24);
}
static std::vector<std::uint8_t> make_manifest() {
    const std::vector<std::string> strings = {"manifest", "package", "org.example.demo"};
    std::vector<std::uint8_t> pool_data;
    std::vector<std::uint32_t> offsets;
    for (const auto& s : strings) {
        offsets.push_back(static_cast<std::uint32_t>(pool_data.size()));
        pool_data.push_back(static_cast<std::uint8_t>(s.size()));
        pool_data.push_back(static_cast<std::uint8_t>(s.size()));
        pool_data.insert(pool_data.end(), s.begin(), s.end());
        pool_data.push_back(0);
    }
    const std::uint32_t pool_size =
        28 + static_cast<std::uint32_t>(strings.size() * 4 + pool_data.size());
    std::vector<std::uint8_t> pool(pool_size, 0);
    put16(pool, 0, 0x0001); put16(pool, 2, 28); put32(pool, 4, pool_size);
    put32(pool, 8, static_cast<std::uint32_t>(strings.size())); put32(pool, 16, 0x100);
    put32(pool, 20, 28 + static_cast<std::uint32_t>(strings.size() * 4));
    for (std::size_t i = 0; i < offsets.size(); ++i) put32(pool, 28 + i * 4, offsets[i]);
    std::copy(pool_data.begin(), pool_data.end(), pool.begin() + 28 + strings.size() * 4);

    std::vector<std::uint8_t> element(56, 0);
    put16(element, 0, 0x0102); put16(element, 2, 16); put32(element, 4, 56);
    put32(element, 20, 0);
    put16(element, 24, 20); put16(element, 26, 20); put16(element, 28, 1);
    put32(element, 36, 0xffffffffu); put32(element, 40, 1); put32(element, 44, 2);
    put16(element, 48, 8); element[50] = 0; element[51] = 0x03; put32(element, 52, 2);

    const std::uint32_t total = 8 + pool_size + static_cast<std::uint32_t>(element.size());
    std::vector<std::uint8_t> xml(total, 0);
    put16(xml, 0, 0x0003); put16(xml, 2, 8); put32(xml, 4, total);
    std::copy(pool.begin(), pool.end(), xml.begin() + 8);
    std::copy(element.begin(), element.end(), xml.begin() + 8 + pool_size);
    return xml;
}
static std::vector<std::uint8_t> make_dex_header(std::uint32_t file_size) {
    std::vector<std::uint8_t> header(112, 0);
    header[0] = 'd'; header[1] = 'e'; header[2] = 'x'; header[3] = '\n';
    header[4] = '0'; header[5] = '3'; header[6] = '5'; header[7] = 0;
    put32(header, 32, file_size); put32(header, 36, 112); put32(header, 40, 0x12345678);
    return header;
}

int main() {
    abridge::DexAnalyzer dex;
    auto header = make_dex_header(112);
    const auto valid = dex.inspect_header(header);
    assert(valid.header_valid && valid.version == "035");
    assert(valid.sections_valid);

    header = make_dex_header(160);
    put32(header, 56, 1); put32(header, 60, 112);
    const auto valid_table = dex.inspect_header(header, 160);
    assert(valid_table.header_valid && valid_table.sections_valid);
    assert(valid_table.string_count == 1);

    put32(header, 60, 113); // ID tables must be four-byte aligned.
    const auto unaligned_table = dex.inspect_header(header, 160);
    assert(unaligned_table.header_valid && !unaligned_table.sections_valid);

    header = make_dex_header(160);
    put32(header, 104, 16); put32(header, 108, 144);
    assert(dex.inspect_header(header, 160).sections_valid);
    put32(header, 108, 145);
    assert(!dex.inspect_header(header, 160).sections_valid);

    header = make_dex_header(160);
    put32(header, 52, 159); // map_list must point inside the file and be aligned.
    assert(!dex.inspect_header(header, 160).sections_valid);

    header = make_dex_header(112);
    put32(header, 56, 1); put32(header, 60, 111);
    const auto bad_table = dex.inspect_header(header);
    assert(bad_table.header_valid && !bad_table.sections_valid);
    header = make_dex_header(112);
    header[6] = '1'; // DEX 041 uses a different container header and is not supported yet.
    const auto dex041 = dex.inspect_header(header);
    assert(!dex041.header_valid);
    assert(!dex041.warnings.empty());

    header = make_dex_header(112);
    header[0] = 'x';
    assert(!dex.inspect_header(header).header_valid);

    abridge::ManifestParser parser;
    const auto parsed = parser.parse(make_manifest());
    assert(parsed.parsed);
    assert(parsed.binary_xml);
    assert(parsed.package_name == "org.example.demo");
    const auto invalid = parser.parse(std::vector<std::uint8_t>{0, 1, 2, 3});
    assert(!invalid.parsed);
    std::cout << "A-Bridge unit tests passed.\n";
}
