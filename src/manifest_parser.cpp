#include "abridge/manifest_parser.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <sstream>
#include <iomanip>
#include <utility>

namespace abridge {
namespace {
constexpr std::uint16_t kXml = 0x0003, kStringPool = 0x0001, kStartElement = 0x0102;
constexpr std::uint8_t kTypeString = 0x03, kTypeIntDec = 0x10, kTypeIntHex = 0x11, kTypeIntBoolean = 0x12;

std::uint16_t u16(const std::vector<std::uint8_t>& b, std::size_t p) {
    return static_cast<std::uint16_t>(b[p] | (static_cast<std::uint16_t>(b[p+1]) << 8));
}
std::uint32_t u32(const std::vector<std::uint8_t>& b, std::size_t p) {
    return static_cast<std::uint32_t>(b[p]) |
        (static_cast<std::uint32_t>(b[p+1]) << 8) |
        (static_cast<std::uint32_t>(b[p+2]) << 16) |
        (static_cast<std::uint32_t>(b[p+3]) << 24);
}
bool range_ok(std::size_t p, std::size_t n, std::size_t size) {
    return p <= size && n <= size - p;
}
std::pair<std::uint32_t,std::size_t> length8(const std::vector<std::uint8_t>& b, std::size_t p, std::size_t end) {
    if (!range_ok(p,1,end)) return {0,0};
    std::uint32_t n=b[p++];
    if (n & 0x80) { if(!range_ok(p,1,end)) return {0,0}; n=((n&0x7f)<<8)|b[p++]; }
    return {n,p};
}
std::string utf8_string(const std::vector<std::uint8_t>& b, std::size_t p, std::size_t end, bool utf8) {
    if (utf8) {
        const auto utf16_length = length8(b, p, end);
        if (!utf16_length.second) return {};
        const auto byte_length = length8(b, utf16_length.second, end);
        if (!byte_length.second) return {};
        p = byte_length.second;
        if (!range_ok(p, static_cast<std::size_t>(byte_length.first) + 1, end) ||
            b[p + byte_length.first] != 0) return {};
        return std::string(reinterpret_cast<const char*>(b.data() + p), byte_length.first);
    }
    if (!range_ok(p, 2, end)) return {};
    std::uint32_t count = u16(b, p); p += 2;
    if (count & 0x8000) {
        if (!range_ok(p, 2, end)) return {};
        count = ((count & 0x7fff) << 16) | u16(b, p); p += 2;
    }
    if (count >= (end - p) / 2) return {};
    if (u16(b, p + static_cast<std::size_t>(count) * 2) != 0) return {};
    std::string out;
    auto append_utf8 = [&out](std::uint32_t cp) {
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else {
            out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        }
    };
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint32_t cp = u16(b, p); p += 2;
        if (cp >= 0xd800 && cp <= 0xdbff) {
            if (i + 1 >= count || !range_ok(p, 2, end)) return {};
            const auto low = u16(b, p);
            if (low < 0xdc00 || low > 0xdfff) return {};
            p += 2; ++i;
            cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
        } else if (cp >= 0xdc00 && cp <= 0xdfff) {
            return {};
        }
        append_utf8(cp);
    }
    return out;
}
std::string value_text(std::uint8_t type, std::uint32_t data, const std::vector<std::string>& strings, std::uint32_t raw) {
    if(raw != 0xffffffffu && raw < strings.size()) return strings[raw];
    if(type==kTypeString && data<strings.size()) return strings[data];
    if(type==kTypeIntDec) return std::to_string(data);
    if(type==kTypeIntHex) { std::ostringstream stream; stream << "0x" << std::hex << data; return stream.str(); }
    return {};
}
}

ManifestInfo ManifestParser::parse(const std::vector<std::uint8_t>& bytes) const {
    ManifestInfo out;
    if(bytes.size()<8 || u16(bytes,0)!=kXml) {
        out.warnings.emplace_back("Manifest is not Android binary XML (AXML), or its header is truncated.");
        return out;
    }
    out.binary_xml=true;
    const std::uint32_t total=u32(bytes,4);
    if(total>bytes.size() || total<8) { out.warnings.emplace_back("Invalid AXML document size."); return out; }

    std::vector<std::string> strings;
    std::size_t pos=8;
    while(pos+8<=total) {
        const auto type=u16(bytes,pos);
        const auto header=u16(bytes,pos+2);
        const auto size=u32(bytes,pos+4);
        if(size<8 || header<8 || size>total-pos || header>size) {
            out.warnings.emplace_back("Malformed AXML chunk bounds."); return out;
        }
        if(type==kStringPool) {
            if(header<28) { out.warnings.emplace_back("Malformed AXML string pool header."); return out; }
            const auto count=u32(bytes,pos+8), flags=u32(bytes,pos+16), stringsStart=u32(bytes,pos+20);
            const std::uint64_t offsets_end=static_cast<std::uint64_t>(header)+static_cast<std::uint64_t>(count)*4;
            if(count>100000 || stringsStart>size || offsets_end>size || stringsStart<offsets_end) {
                out.warnings.emplace_back("AXML string pool exceeds safety limits."); return out;
            }
            const bool utf8=(flags&0x100)!=0;
            strings.clear(); strings.reserve(count);
            for(std::uint32_t i=0;i<count;++i) {
                const auto off=u32(bytes,pos+header+i*4);
                const auto strPos=pos+stringsStart+off;
                if(strPos>=pos+size) { strings.emplace_back(); continue; }
                strings.push_back(utf8_string(bytes,strPos,pos+size,utf8));
            }
        } else if(type==kStartElement) {
            if(header<16 || size<36) { out.warnings.emplace_back("Malformed AXML start-element chunk."); return out; }
            const auto nameIndex=u32(bytes,pos+20);
            const auto attrStart=u16(bytes,pos+24), attrSize=u16(bytes,pos+26), attrCount=u16(bytes,pos+28);
            if(attrStart<20 || attrSize<20 || attrCount>4096) { out.warnings.emplace_back("Invalid AXML attribute table."); return out; }
            const std::size_t attrs=pos+16+attrStart;
            if(attrs>pos+size || static_cast<std::uint64_t>(attrCount)*attrSize>pos+size-attrs) {
                out.warnings.emplace_back("AXML attribute table is out of bounds."); return out;
            }
            const std::string element=nameIndex<strings.size()?strings[nameIndex]:"";
            const bool is_component=element=="activity" || element=="activity-alias" || element=="service" || element=="receiver" || element=="provider";
            ManifestComponent component;
            if(is_component) component.type=element;
            for(std::uint16_t i=0;i<attrCount;++i) {
                const auto a=attrs+static_cast<std::size_t>(i)*attrSize;
                const auto n=u32(bytes,a+4);
                const auto raw=u32(bytes,a+8);
                const auto dataType=bytes[a+15];
                const auto data=u32(bytes,a+16);
                const std::string name=n<strings.size()?strings[n]:"";
                const std::string value=value_text(dataType,data,strings,raw);
                if(element=="manifest") {
                    if(name=="package") out.package_name=value;
                    else if(name=="versionName") out.version_name=value;
                    else if(name=="versionCode") out.version_code=value;
                } else if(element=="uses-sdk") {
                    if(name=="minSdkVersion") out.min_sdk=value;
                    else if(name=="targetSdkVersion") out.target_sdk=value;
                } else if(element=="uses-permission" || element=="uses-permission-sdk-23" || element=="uses-permission-sdk-m") {
                    if(name=="name" && !value.empty()) out.permissions.push_back(value);
                } else if(element=="application" && name=="label") {
                    out.application_label=value;
                }
                if(is_component && name=="name") component.name=value;
                if(is_component && name=="exported" && dataType==kTypeIntBoolean) {
                    component.exported_present=true;
                    component.exported=(data!=0);
                }
            }
            if(is_component && !component.name.empty()) out.components.push_back(std::move(component));
        }
        pos+=size;
    }
    if(pos!=total) { out.warnings.emplace_back("AXML chunks do not end at the declared document boundary."); return out; }
    std::sort(out.permissions.begin(),out.permissions.end());
    out.permissions.erase(std::unique(out.permissions.begin(),out.permissions.end()),out.permissions.end());
    out.parsed=!out.package_name.empty();
    if(!out.parsed) out.warnings.emplace_back("Manifest decoded, but package name was not found.");
    return out;
}
}
