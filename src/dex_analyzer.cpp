#include "abridge/dex_analyzer.h"
#include <cstddef>
namespace abridge {
namespace {
std::uint32_t read32(const std::vector<std::uint8_t>& b,std::size_t p) {
 return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p+1])<<8) |
 (static_cast<std::uint32_t>(b[p+2])<<16) | (static_cast<std::uint32_t>(b[p+3])<<24);
}
}
DexInfo DexAnalyzer::inspect_header(const std::vector<std::uint8_t>& b, std::uint64_t actual_file_size) const {
 DexInfo out;
 if(b.size()<112) { out.warnings.emplace_back("DEX header is shorter than 112 bytes."); return out; }
 if(b[0]!='d'||b[1]!='e'||b[2]!='x'||b[3]!='\n'||b[7]!=0) {
  out.warnings.emplace_back("Invalid DEX magic."); return out;
 }
 out.version.assign(reinterpret_cast<const char*>(b.data()+4),3);
 out.file_size=read32(b,32); out.header_size=read32(b,36);
 if(out.header_size!=112) { out.warnings.emplace_back("Unexpected DEX header size."); return out; }
 if(read32(b,40)!=0x12345678u) { out.warnings.emplace_back("Unsupported or invalid DEX endian tag."); return out; }
 if(actual_file_size==0) actual_file_size=b.size();
 if(out.file_size<112 || out.file_size>actual_file_size) { out.warnings.emplace_back("DEX file_size is inconsistent with the archive entry size."); return out; }
 out.string_count=read32(b,56); out.type_count=read32(b,64);
 out.method_count=read32(b,88); out.class_count=read32(b,96);
 out.header_valid=true;
 return out;
}
}
