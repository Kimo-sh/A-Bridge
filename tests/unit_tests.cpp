#include "abridge/apk_inspector.h"
#include "abridge/guest_runtime.h"
#include "abridge/adb_guest_runtime.h"
#include "abridge/android_emulator_discovery.h"
#include "abridge/android_emulator_launcher.h"
#include "abridge/dex_analyzer.h"
#include "abridge/manifest_parser.h"
#include <algorithm>
#include <array>
#include <bit>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <zip.h>
#include <random>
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
static std::uint32_t test_adler32(const std::vector<std::uint8_t>& b, std::size_t begin, std::size_t end) {
    constexpr std::uint32_t mod=65521; std::uint32_t a=1, sum=0;
    for(std::size_t i=begin;i<end;++i){ a=(a+b[i])%mod; sum=(sum+a)%mod; }
    return (sum<<16)|a;
}
static std::array<std::uint8_t,20> test_sha1(const std::vector<std::uint8_t>& b, std::size_t begin, std::size_t end) {
 std::vector<std::uint8_t> msg(b.begin()+begin,b.begin()+end);
 const std::uint64_t bits=static_cast<std::uint64_t>(msg.size())*8u;
 msg.push_back(0x80);while(msg.size()%64!=56)msg.push_back(0);
 for(int i=7;i>=0;--i)msg.push_back(static_cast<std::uint8_t>(bits>>(i*8)));
 std::uint32_t h0=0x67452301u,h1=0xefcdab89u,h2=0x98badcfeu,h3=0x10325476u,h4=0xc3d2e1f0u;
 for(std::size_t off=0;off<msg.size();off+=64){
  std::uint32_t w[80]{};
  for(int i=0;i<16;++i)w[i]=(static_cast<std::uint32_t>(msg[off+i*4])<<24)|(static_cast<std::uint32_t>(msg[off+i*4+1])<<16)|(static_cast<std::uint32_t>(msg[off+i*4+2])<<8)|msg[off+i*4+3];
  for(int i=16;i<80;++i)w[i]=std::rotl(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
  std::uint32_t a=h0,bb=h1,c=h2,dd=h3,e=h4;
  for(int i=0;i<80;++i){std::uint32_t f,k;if(i<20){f=(bb&c)|((~bb)&dd);k=0x5a827999u;}else if(i<40){f=bb^c^dd;k=0x6ed9eba1u;}else if(i<60){f=(bb&c)|(bb&dd)|(c&dd);k=0x8f1bbcdcu;}else{f=bb^c^dd;k=0xca62c1d6u;}const auto z=std::rotl(a,5)+f+e+k+w[i];e=dd;dd=c;c=std::rotl(bb,30);bb=a;a=z;}
  h0+=a;h1+=bb;h2+=c;h3+=dd;h4+=e;
 }
 std::array<std::uint8_t,20> out{};const std::uint32_t state[5]={h0,h1,h2,h3,h4};
 for(std::size_t i=0;i<5;++i)for(int j=0;j<4;++j)out[i*4+j]=static_cast<std::uint8_t>(state[i]>>(24-j*8));
 return out;
}
static void update_dex_signature(std::vector<std::uint8_t>& b, std::size_t base=0) {
 const auto size=static_cast<std::uint32_t>(b[base+32])|(static_cast<std::uint32_t>(b[base+33])<<8)|(static_cast<std::uint32_t>(b[base+34])<<16)|(static_cast<std::uint32_t>(b[base+35])<<24);
 const auto digest=test_sha1(b,base+32,base+size);std::copy(digest.begin(),digest.end(),b.begin()+base+12);
}
static void update_dex_checksum(std::vector<std::uint8_t>& b, std::size_t base=0) {
    const std::uint32_t size=static_cast<std::uint32_t>(b[base+32]) |
        (static_cast<std::uint32_t>(b[base+33])<<8) | (static_cast<std::uint32_t>(b[base+34])<<16) |
        (static_cast<std::uint32_t>(b[base+35])<<24);
    assert(base+size<=b.size()); put32(b,base+8,test_adler32(b,base+12,base+size));
}
static std::vector<std::uint8_t> make_manifest() {
    const std::vector<std::string> strings = {"manifest", "package", "org.example.demo", "versionName", "\xD9\x86\xD8\xB3\xD8\xAE\xD8\xA9"};
    std::vector<std::uint8_t> pool_data;
    std::vector<std::uint32_t> offsets;
    for (const auto& s : strings) {
        offsets.push_back(static_cast<std::uint32_t>(pool_data.size()));
        pool_data.push_back(static_cast<std::uint8_t>(s == strings.back() ? 4 : s.size()));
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

    std::vector<std::uint8_t> element(76, 0);
    put16(element, 0, 0x0102); put16(element, 2, 16); put32(element, 4, 76);
    put32(element, 20, 0);
    put16(element, 24, 20); put16(element, 26, 20); put16(element, 28, 2);
    put32(element, 36, 0xffffffffu); put32(element, 40, 1); put32(element, 44, 2);
    put16(element, 48, 8); element[50] = 0; element[51] = 0x03; put32(element, 52, 2);
    put32(element,56,0xffffffffu); put32(element,60,3); put32(element,64,4);
    put16(element,68,8); element[70]=0; element[71]=0x03; put32(element,72,4);

    const std::uint32_t total = 8 + pool_size + static_cast<std::uint32_t>(element.size());
    std::vector<std::uint8_t> xml(total, 0);
    put16(xml, 0, 0x0003); put16(xml, 2, 8); put32(xml, 4, total);
    std::copy(pool.begin(), pool.end(), xml.begin() + 8);
    std::copy(element.begin(), element.end(), xml.begin() + 8 + pool_size);
    return xml;
}
static std::vector<std::uint8_t> make_dex_header(std::uint32_t file_size) {
    if (file_size < 140) file_size = 140;
    std::vector<std::uint8_t> header(file_size, 0);
    header[0]='d'; header[1]='e'; header[2]='x'; header[3]='\n';
    header[4]='0'; header[5]='3'; header[6]='5'; header[7]=0;
    put32(header,32,file_size); put32(header,36,112); put32(header,40,0x12345678);
    put32(header,52,112); put32(header,104,28); put32(header,108,112); put32(header,112,2);
    put16(header,116,0); put32(header,120,1); put32(header,124,0);
    put16(header,128,0x1000); put32(header,132,1); put32(header,136,112);
    update_dex_signature(header);
    update_dex_checksum(header);
    return header;
}
static void rebuild_map(std::vector<std::uint8_t>& b, std::uint32_t map_off) {
    struct Entry { std::uint16_t type; std::uint32_t count; std::uint32_t off; };
    std::vector<Entry> entries{{0,1,0}};
    const std::uint16_t types[] = {1,2,3,4,5,6};
    const std::size_t sizes[] = {56,64,72,80,88,96};
    const std::size_t offsets[] = {60,68,76,84,92,100};
    for(std::size_t i=0;i<6;++i) {
        auto get=[&](std::size_t p){return static_cast<std::uint32_t>(b[p]) |
            (static_cast<std::uint32_t>(b[p+1])<<8) |
            (static_cast<std::uint32_t>(b[p+2])<<16) |
            (static_cast<std::uint32_t>(b[p+3])<<24);};
        const auto count=get(sizes[i]), off=get(offsets[i]);
        if(count) entries.push_back({types[i],count,off});
    }
    entries.push_back({0x1000,1,map_off});
    std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){return a.off<b.off;});
    put32(b,52,map_off); put32(b,map_off,static_cast<std::uint32_t>(entries.size()));
    for(std::size_t i=0;i<entries.size();++i) {
        const auto p=map_off+4+i*12;
        put16(b,p,entries[i].type); put16(b,p+2,0);
        put32(b,p+4,entries[i].count); put32(b,p+8,entries[i].off);
    }
}

static void add_zip_entry(zip_t* archive, const char* name, const std::vector<std::uint8_t>& bytes) {
    zip_source_t* source = zip_source_buffer(archive, bytes.data(), bytes.size(), 0);
    assert(source != nullptr);
    if (zip_file_add(archive, name, source, ZIP_FL_ENC_UTF_8) < 0) {
        zip_source_free(source);
        assert(false && "Unable to add ZIP fixture entry");
    }
}

int main() {
    // Guest runtime placeholder must fail closed until a real isolated backend exists.
    abridge::UnavailableGuestRuntimeBackend guest;
    const auto guest_info = guest.query();
    assert(!guest_info.backend_available && !guest_info.guest_running);
    assert(guest_info.state == abridge::GuestRuntimeState::unavailable);
    assert(!guest.start().success);
    assert(!guest.stop().success);
    assert(!guest.install_apk("sample.apk").success);
    assert(!guest.launch_app("org.example.demo").success);
    assert(guest.install_apk("").code == "invalid_argument");
    assert(guest.launch_app("").code == "invalid_argument");
    assert(std::string(abridge::to_string(guest_info.state)) == "unavailable");

    abridge::AdbGuestRuntimeBackend adb_backend;
    assert(adb_backend.install_apk("").code == "invalid_argument");
    assert(adb_backend.launch_app("not a package").code == "invalid_package");
    assert(adb_backend.app_info("not a package").code == "invalid_package");

    // Launcher rejects malformed AVD names before any process can be created.
    assert(!abridge::start_android_emulator("").boot_completed);
    assert(!abridge::start_android_emulator("bad\nname").started);

    // Emulator discovery checks configured files only and never starts a process.
    const auto sdk_fixture = std::filesystem::temp_directory_path() / "wizky-sdk-discovery-fixture";
    std::filesystem::remove_all(sdk_fixture);
    std::filesystem::create_directories(sdk_fixture / "emulator");
    std::filesystem::create_directories(sdk_fixture / "platform-tools");
    { std::ofstream emulator_file(sdk_fixture / "emulator" / "emulator.exe"); emulator_file << "fixture"; }
    { std::ofstream adb_file(sdk_fixture / "platform-tools" / "adb.exe"); adb_file << "fixture"; }
    const auto discovered = abridge::discover_android_emulator(sdk_fixture);
    assert(discovered.sdk_root_configured && discovered.emulator_found && discovered.adb_found);
    assert(discovered.ready && discovered.sdk_root_source == "explicit");
    std::filesystem::remove(sdk_fixture / "platform-tools" / "adb.exe");
    const auto missing_adb = abridge::discover_android_emulator(sdk_fixture);
    assert(missing_adb.emulator_found && !missing_adb.adb_found && !missing_adb.ready);
    std::filesystem::remove_all(sdk_fixture);

    // Independent SHA-1 known-answer test (FIPS 180-4): SHA1("abc").
    const std::vector<std::uint8_t> sha1_abc{'a', 'b', 'c'};
    const std::array<std::uint8_t, 20> sha1_abc_expected{
        0xa9,0x99,0x3e,0x36,0x47,0x06,0x81,0x6a,0xba,0x3e,
        0x25,0x71,0x78,0x50,0xc2,0x6c,0x9c,0xd0,0xd8,0x9d
    };
    assert(test_sha1(sha1_abc, 0, sha1_abc.size()) == sha1_abc_expected);

    abridge::DexAnalyzer dex;
    auto header = make_dex_header(140);
    const auto valid = dex.inspect_header(header);
    assert(valid.header_valid && valid.version == "035");
    assert(valid.signature_valid && valid.checksum_valid && valid.sections_valid);
    auto signature_bad = make_dex_header(140); signature_bad[139] ^= 0x33;
    const auto bad_signature = dex.inspect_header(signature_bad);
    assert(bad_signature.header_valid && !bad_signature.signature_valid);
    auto checksum_bad = make_dex_header(140); checksum_bad[139] ^= 0x5a;
    const auto bad_checksum = dex.inspect_header(checksum_bad);
    assert(bad_checksum.header_valid && !bad_checksum.checksum_valid);

    header = make_dex_header(160);
    put32(header, 56, 1); put32(header, 60, 112); put32(header, 52, 116); put32(header,104,44); put32(header,108,116); rebuild_map(header,116);
    const auto valid_table = dex.inspect_header(header, 160);
    assert(valid_table.header_valid && valid_table.sections_valid);
    assert(valid_table.string_count == 1);

    put32(header, 60, 113); // ID tables must be four-byte aligned.
    const auto unaligned_table = dex.inspect_header(header, 160);
    assert(unaligned_table.header_valid && !unaligned_table.sections_valid);

    header = make_dex_header(160);
    put32(header, 104, 48); put32(header, 108, 112);
    assert(dex.inspect_header(header, 160).sections_valid);
    put32(header, 108, 113);
    assert(!dex.inspect_header(header, 160).sections_valid);

    header = make_dex_header(180);
    put32(header,104,68); put32(header,108,112); put32(header,112,3);
    put16(header,140,0x2002); put16(header,142,0); put32(header,144,1); put32(header,148,153);
    assert(dex.inspect_header(header,180).sections_valid); // string_data_item may be byte-aligned.

    header = make_dex_header(160);
    put32(header, 52, 159); // map_list must point inside the file and be aligned.
    assert(!dex.inspect_header(header, 160).sections_valid);

    header = make_dex_header(160);
    put32(header,56,1); put32(header,60,111); put32(header,52,116);
    put32(header,104,44); put32(header,108,116); rebuild_map(header,116);
    const auto bad_table = dex.inspect_header(header);
    assert(bad_table.header_valid && !bad_table.sections_valid);
    header = std::vector<std::uint8_t>(148, 0);
    header[0]='d'; header[1]='e'; header[2]='x'; header[3]='\n';
    header[4]='0'; header[5]='4'; header[6]='1'; header[7]=0;
    put32(header,32,148); put32(header,36,120); put32(header,40,0x12345678);
    put32(header,52,120); put32(header,112,148); put32(header,116,0);
    put32(header,120,2); put16(header,124,0); put32(header,128,1); put32(header,132,0);
    put16(header,136,0x1000); put32(header,140,1); put32(header,144,120);
    update_dex_signature(header);
    update_dex_checksum(header);
    const auto dex041 = dex.inspect_header(header,148);
    assert(dex041.header_valid && dex041.version=="041" && dex041.header_size==120);
    assert(dex041.sections_valid && dex041.signature_valid && dex041.checksum_valid);
    // This inspector receives the physical container from offset zero; later logical headers are not parsed yet.
    put32(header,116,4);
    assert(!dex.inspect_header(header,148).header_valid);

    header = make_dex_header(112);
    header[0] = 'x';
    assert(!dex.inspect_header(header).header_valid);

    abridge::ManifestParser parser;
    const auto parsed = parser.parse(make_manifest());
    assert(parsed.parsed);
    assert(parsed.binary_xml);
    assert(parsed.package_name == "org.example.demo");
    assert(parsed.version_name == "\xD9\x86\xD8\xB3\xD8\xAE\xD8\xA9");
    const auto invalid = parser.parse(std::vector<std::uint8_t>{0, 1, 2, 3});
    assert(!invalid.parsed);

    // A UTF-8 string length prefix must not read into the next AXML chunk.
    auto cross_chunk_string = make_manifest();
    const auto pool_size = static_cast<std::uint32_t>(cross_chunk_string[12]) |
        (static_cast<std::uint32_t>(cross_chunk_string[13]) << 8) |
        (static_cast<std::uint32_t>(cross_chunk_string[14]) << 16) |
        (static_cast<std::uint32_t>(cross_chunk_string[15]) << 24);
    const auto strings_start = static_cast<std::uint32_t>(cross_chunk_string[28]) |
        (static_cast<std::uint32_t>(cross_chunk_string[29]) << 8) |
        (static_cast<std::uint32_t>(cross_chunk_string[30]) << 16) |
        (static_cast<std::uint32_t>(cross_chunk_string[31]) << 24);
    put32(cross_chunk_string, 8 + 28, pool_size - strings_start - 1);
    cross_chunk_string[8 + pool_size - 1] = 0x80;
    assert(!parser.parse(cross_chunk_string).parsed);

    auto unterminated_string = make_manifest();
    const auto first_string = static_cast<std::size_t>(8 + strings_start + 2 + 8);
    unterminated_string[first_string] = 'X'; // Replace the required UTF-8 NUL terminator.
    assert(!parser.parse(unterminated_string).parsed);

    std::mt19937 rng(0xA57A2026u);
    for (int sample = 0; sample < 2000; ++sample) {
        const std::size_t length = static_cast<std::size_t>(rng() % 512);
        std::vector<std::uint8_t> malformed(length);
        for (auto& byte : malformed) byte = static_cast<std::uint8_t>(rng() & 0xff);
        if (malformed.size() >= 8 && (sample % 3 == 0)) {
            put16(malformed, 0, 0x0003);
            put32(malformed, 4, static_cast<std::uint32_t>(malformed.size()));
        }
        (void)parser.parse(malformed);
    }

    const auto fixture_path = std::filesystem::temp_directory_path() / "wizky_integration_fixture.apk";
    int zip_error = 0;
    zip_t* fixture = zip_open(fixture_path.string().c_str(), ZIP_CREATE | ZIP_TRUNCATE, &zip_error);
    assert(fixture != nullptr);
    const auto manifest_bytes = make_manifest();
    const auto dex_bytes = make_dex_header(140);
    auto bad_dex_bytes = dex_bytes;
    bad_dex_bytes.back() ^= 0x5a;
    add_zip_entry(fixture, "AndroidManifest.xml", manifest_bytes);
    add_zip_entry(fixture, "classes.dex", dex_bytes);
    add_zip_entry(fixture, "classes2.dex", bad_dex_bytes);
    assert(zip_close(fixture) == 0);

    abridge::ApkInspector inspector;
    const auto apk_report = inspector.inspect(fixture_path);
    assert(apk_report.archive_opened && apk_report.has_manifest && apk_report.manifest.parsed);
    assert(apk_report.manifest.package_name == "org.example.demo");
    assert(std::none_of(apk_report.warnings.begin(), apk_report.warnings.end(), [](const std::string& w){ return w.find("Duplicate AndroidManifest.xml") != std::string::npos; }));
    assert(apk_report.dex_details.size() == 2);
    assert(apk_report.dex_details.front().header.header_valid);
    assert(apk_report.dex_details.front().header.sections_valid);
    assert(apk_report.dex_details.front().header.checksum_valid);
    assert(!apk_report.dex_details.back().header.checksum_valid);
    assert(std::any_of(apk_report.warnings.begin(), apk_report.warnings.end(),
        [](const std::string& w){ return w.find("Adler-32 checksum") != std::string::npos; }));
    std::filesystem::remove(fixture_path);
    std::cout << "Wizky unit tests passed.\n";
}
