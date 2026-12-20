#include "abridge/dex_analyzer.h"
#include "abridge/manifest_parser.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

static void put32(std::vector<std::uint8_t>& b, std::size_t p, std::uint32_t v) {
    b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8);
    b[p+2]=static_cast<std::uint8_t>(v>>16); b[p+3]=static_cast<std::uint8_t>(v>>24);
}
int main() {
    abridge::DexAnalyzer dex;
    std::vector<std::uint8_t> header(112,0);
    header[0]='d'; header[1]='e'; header[2]='x'; header[3]='\n';
    header[4]='0'; header[5]='3'; header[6]='5'; header[7]=0;
    put32(header,32,112); put32(header,36,112); put32(header,40,0x12345678);
    const auto valid=dex.inspect_header(header);
    assert(valid.header_valid);
    assert(valid.version=="035");

    header[0]='x';
    assert(!dex.inspect_header(header).header_valid);

    abridge::ManifestParser manifest;
    const auto invalid=manifest.parse(std::vector<std::uint8_t>{0,1,2,3});
    assert(!invalid.parsed);
    std::cout << "A-Bridge unit tests passed.\n";
}
