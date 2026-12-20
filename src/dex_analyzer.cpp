#include "abridge/dex_analyzer.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <set>
#include <bit>
#include <string>
namespace abridge {
namespace {
std::uint32_t r32(const std::vector<std::uint8_t>& b, std::size_t p) {
 return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p+1])<<8) |
 (static_cast<std::uint32_t>(b[p+2])<<16) | (static_cast<std::uint32_t>(b[p+3])<<24);
}
std::uint16_t r16(const std::vector<std::uint8_t>& b, std::size_t p) {
 return static_cast<std::uint16_t>(b[p]) | static_cast<std::uint16_t>(b[p+1]<<8);
}
std::array<std::uint8_t,20> sha1(const std::vector<std::uint8_t>& b, std::size_t begin, std::size_t end) {
 std::uint32_t h0=0x67452301u,h1=0xefcdab89u,h2=0x98badcfeu,h3=0x10325476u,h4=0xc3d2e1f0u;
 auto process=[&](const std::uint8_t* block){
  std::uint32_t w[80]{};
  for(int i=0;i<16;++i) w[i]=(static_cast<std::uint32_t>(block[i*4])<<24)|(static_cast<std::uint32_t>(block[i*4+1])<<16)|(static_cast<std::uint32_t>(block[i*4+2])<<8)|block[i*4+3];
  for(int i=16;i<80;++i) w[i]=std::rotl(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
  std::uint32_t a=h0,bb=h1,c=h2,dd=h3,e=h4;
  for(int i=0;i<80;++i){std::uint32_t f,k;if(i<20){f=(bb&c)|((~bb)&dd);k=0x5a827999u;}else if(i<40){f=bb^c^dd;k=0x6ed9eba1u;}else if(i<60){f=(bb&c)|(bb&dd)|(c&dd);k=0x8f1bbcdcu;}else{f=bb^c^dd;k=0xca62c1d6u;}const auto z=std::rotl(a,5)+f+e+k+w[i];e=dd;dd=c;c=std::rotl(bb,30);bb=a;a=z;}
  h0+=a;h1+=bb;h2+=c;h3+=dd;h4+=e;
 };
 std::size_t p=begin;
 while(end-p>=64){process(b.data()+p);p+=64;}
 std::array<std::uint8_t,128> tail{};const std::size_t rem=end-p;
 for(std::size_t i=0;i<rem;++i)tail[i]=b[p+i];
 tail[rem]=0x80;const std::size_t padded=rem<56?64:128;
 const std::uint64_t bits=static_cast<std::uint64_t>(end-begin)*8u;
 for(int i=0;i<8;++i)tail[padded-1-i]=static_cast<std::uint8_t>(bits>>(i*8));
 process(tail.data());if(padded==128)process(tail.data()+64);
 std::array<std::uint8_t,20> out{};const std::uint32_t state[5]={h0,h1,h2,h3,h4};
 for(std::size_t i=0;i<5;++i)for(int j=0;j<4;++j)out[i*4+j]=static_cast<std::uint8_t>(state[i]>>(24-j*8));
 return out;
}
std::uint32_t adler32(const std::vector<std::uint8_t>& b, std::size_t begin, std::size_t end) {
 constexpr std::uint32_t mod=65521; std::uint32_t a=1, sum=0;
 for(std::size_t i=begin;i<end;++i){ a=(a+b[i])%mod; sum=(sum+a)%mod; }
 return (sum<<16)|a;
}
struct Table { const char* name; std::size_t size_pos, off_pos; std::uint32_t width; std::uint16_t type; };
}
DexInfo DexAnalyzer::inspect_header(const std::vector<std::uint8_t>& b, std::uint64_t actual_file_size) const {
 DexInfo out;
 if (b.size()<112) { out.warnings.emplace_back("DEX header is shorter than 112 bytes."); return out; }
 if (b[0]!='d'||b[1]!='e'||b[2]!='x'||b[3]!='\n'||b[7]!=0) { out.warnings.emplace_back("Invalid DEX magic."); return out; }
 out.version.assign(reinterpret_cast<const char*>(b.data()+4),3);
 const bool v41=out.version=="041";
 if (out.version!="035"&&out.version!="037"&&out.version!="038"&&out.version!="039"&&out.version!="040"&&!v41) {
  out.warnings.emplace_back("DEX version is not in the supported version list."); return out;
 }
 const std::uint32_t hs=v41?120u:112u;
 if(b.size()<hs) { out.warnings.emplace_back("DEX header is truncated for its declared version."); return out; }
 out.file_size=r32(b,32); out.header_size=r32(b,36);
 if(out.header_size!=hs) { out.warnings.emplace_back("Unexpected DEX header size for its version."); return out; }
 if(r32(b,40)!=0x12345678u) { out.warnings.emplace_back("Unsupported or invalid DEX endian tag."); return out; }
 if(actual_file_size==0) actual_file_size=b.size();
 std::uint64_t limit=out.file_size, base=0;
 if(v41) {
  const auto container=r32(b,112); base=r32(b,116);
  if(container==0||container>actual_file_size||base!=0||base>container||out.file_size<hs||
     out.file_size>container-base||base+hs>container) {
   out.warnings.emplace_back("DEX 041 container_size, file_size, or header_offset is inconsistent."); return out;
  }
  limit=container;
 } else if(out.file_size<hs||out.file_size>actual_file_size) {
  out.warnings.emplace_back("DEX file_size is inconsistent with the archive entry size."); return out;
 }
 if(limit>b.size()) { out.warnings.emplace_back("The supplied DEX bytes do not cover the declared file/container size."); return out; }
 out.header_valid=true;
 const auto checksum_begin=static_cast<std::size_t>(base+12);
 const auto checksum_end=static_cast<std::size_t>(base+out.file_size);
 const auto signature=sha1(b,static_cast<std::size_t>(base)+32,checksum_end);
 out.signature_valid=true;
 for(std::size_t i=0;i<signature.size();++i)
  if(b[static_cast<std::size_t>(base)+12+i]!=signature[i]) { out.signature_valid=false; break; }
 if(!out.signature_valid) out.warnings.emplace_back("DEX SHA-1 signature does not match the file contents.");
 out.checksum_valid=checksum_end<=b.size() && adler32(b,checksum_begin,checksum_end)==r32(b,static_cast<std::size_t>(base)+8);
 if(!out.checksum_valid) out.warnings.emplace_back("DEX Adler-32 checksum does not match the file contents.");
 constexpr std::array<Table,6> tables{{
  {"string_ids",56,60,4,1},{"type_ids",64,68,4,2},{"proto_ids",72,76,12,3},
  {"field_ids",80,84,8,4},{"method_ids",88,92,8,5},{"class_defs",96,100,32,6}}};
 const std::uint64_t minoff=base+hs; bool valid=true;
 for(const auto& t:tables) {
  auto n=r32(b,t.size_pos), off=r32(b,t.off_pos);
  bool ok=n==0?off==0:(off>=minoff&&off%4==0&&off<=limit&&static_cast<std::uint64_t>(n)*t.width<=limit-off);
  out.sections.push_back({t.name,n,off,ok});
  if(!ok){valid=false;out.warnings.emplace_back(std::string("Invalid DEX section bounds or alignment: ")+t.name);}
 }
 out.string_count=r32(b,56);out.type_count=r32(b,64);out.method_count=r32(b,88);out.class_count=r32(b,96);
 auto ls=r32(b,44),lo=r32(b,48);
 if(!(ls==0?lo==0:(lo>=minoff&&lo<=limit&&ls<=limit-lo))){valid=false;out.warnings.emplace_back("Invalid DEX link section bounds.");}
 auto mo=r32(b,52);
 if(mo<minoff||mo%4!=0||mo>limit||limit-mo<4){valid=false;out.warnings.emplace_back("Invalid or missing DEX map_list offset.");}
 else {
  auto count=r32(b,mo);
  if(count==0||count>(limit-mo-4)/12){valid=false;out.warnings.emplace_back("DEX map_list count exceeds file bounds.");}
  else {
   std::set<std::uint16_t> types; std::uint64_t prev=0; bool mapok=true,hasmap=false,hasheader=false;
   std::array<bool,6> has{};
   for(std::uint32_t i=0;i<count;++i){
    std::size_t p=static_cast<std::size_t>(mo+4+static_cast<std::uint64_t>(i)*12);
    auto type=r16(b,p),unused=r16(b,p+2); auto n=r32(b,p+4),off=r32(b,p+8);
    std::uint32_t alignment=1;
    switch(type){
      case 0x0000: case 0x0001: case 0x0002: case 0x0003: case 0x0004:
      case 0x0005: case 0x0006: case 0x0007: case 0x0008:
      case 0x1000: case 0x1001: case 0x1002: case 0x1003:
      case 0x2001: case 0x2006: alignment=4; break;
      default: alignment=1; break;
    }
    if(unused||!n||(type==0?off!=base:(off<minoff||off>=limit))||
       off%alignment||(i&&off<=prev)||!types.insert(type).second){mapok=false;break;}
    prev=off;
    if(type==0) hasheader=n==1&&off==base;
    if(type==0x1000) hasmap=n==1&&off==mo;
    for(std::size_t j=0;j<tables.size();++j) if(type==tables[j].type)
      has[j]=n==r32(b,tables[j].size_pos)&&off==r32(b,tables[j].off_pos);
    std::uint32_t width=0;
    switch(type){case 0:width=hs;break;case 1:case 2:width=4;break;case 3:width=12;break;
     case 4:case 5:width=8;break;case 6:width=32;break;case 7:width=4;break;case 8:width=8;break;default:break;}
    std::uint64_t item_end=off;
    if(width) item_end+=static_cast<std::uint64_t>(n)*width;
    else if(type==0x1000) item_end+=4+static_cast<std::uint64_t>(count)*12;
    if(item_end>limit){mapok=false;break;}
    if(!v41 && type>=0x1000){
      const auto data_size=r32(b,104),data_off=r32(b,108);
      if(data_size==0||off<data_off||item_end>static_cast<std::uint64_t>(data_off)+data_size){mapok=false;break;}
    }
    if(!v41 && type>=0x0001 && type<=0x0008 && width){
      const auto data_off=r32(b,108);
      if(item_end>data_off){mapok=false;break;}
    }
    if(i+1<count){
      const auto next_off=r32(b,p+20);
      if(item_end>next_off){mapok=false;break;}
    }
   }
   if(!mapok||!hasmap||!hasheader){valid=false;out.warnings.emplace_back("DEX map_list has invalid, duplicate, unordered, or inconsistent entries.");}
   for(std::size_t j=0;j<tables.size();++j) if((r32(b,tables[j].size_pos)!=0&&!has[j])||(r32(b,tables[j].size_pos)==0&&has[j])){
    valid=false;out.warnings.emplace_back(std::string("DEX map_list does not match header table: ")+tables[j].name);}
  }
 }
 if(!v41){
  auto ds=r32(b,104),doo=r32(b,108);
  const bool data_ok=ds!=0&&doo>=minoff&&doo%4==0&&doo<=limit&&ds<=limit-doo&&ds%4==0;
  if(!data_ok){valid=false;out.warnings.emplace_back("Invalid DEX data section bounds or alignment.");}
  else {
   if(mo<doo||mo>=static_cast<std::uint64_t>(doo)+ds){valid=false;out.warnings.emplace_back("DEX map_list is outside the declared data section.");}
   for(std::size_t i=0;i<tables.size();++i){
    const auto n=r32(b,tables[i].size_pos),off=r32(b,tables[i].off_pos);
    if(n&&static_cast<std::uint64_t>(off)+static_cast<std::uint64_t>(n)*tables[i].width>doo){
     valid=false;out.warnings.emplace_back(std::string("DEX identifier table overlaps the data section: ")+tables[i].name);
    }
   }
  }
 }
 out.sections_valid=valid; return out;
}
}
