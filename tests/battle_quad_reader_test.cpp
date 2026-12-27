#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <fstream>
#include <iterator>
#include <string>
#include "lagi/native_quad_table_extent.h"
using u32=std::uint32_t;
struct sSaturnMemoryFile {
 std::uint8_t* m_data; u32 m_dataSize,m_base;
};
struct sSaturnPtr {
 std::int32_t m_offset;
 sSaturnMemoryFile* m_file;
 sSaturnPtr operator+(int n) const {return {m_offset+n,m_file};}
 sSaturnPtr& operator+=(int n){m_offset+=n;return *this;}
};
static unsigned readSaturnU8(sSaturnPtr p){
 assert(p.m_file && p.m_file->m_data && u32(p.m_offset)>=p.m_file->m_base);
 const auto index=u32(p.m_offset)-p.m_file->m_base;
 assert(index<p.m_file->m_dataSize);
 return p.m_file->m_data[index];
}
static unsigned readSaturnU16(sSaturnPtr p){return readSaturnU8(p)<<8|readSaturnU8(p+1);}
static std::int32_t readSaturnFP(sSaturnPtr p){return std::int32_t(u32(readSaturnU8(p))<<24|u32(readSaturnU8(p+1))<<16|u32(readSaturnU8(p+2))<<8|readSaturnU8(p+3));}
namespace lagi::platform::logging { static void writef(const char*, ...) {} }
struct sVdp1Quad {
 unsigned m0_isLast,m1,m2_CMDCTRL,m4_CMDPMOD,m6_CMDSRCA,m8_CMDSIZE,mA_CMDCOLR;
 std::int32_t mC_width,m10_height,m14_X,m18_Y;
 bool operator==(const sVdp1Quad&)const=default;
};
#include "native.inc"
#include "service.inc"
int main(int argc,char** argv){
 std::uint32_t rng=0xAE712349;
 constexpr u32 base=0x00100000;
 for(unsigned count=1;count<=256;++count){
  std::vector<std::uint8_t> bytes((count+1)*0x1C);
  for(auto& b:bytes){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;b=std::uint8_t(rng);}
  for(unsigned i=0;i<count;++i)bytes[i*0x1C]=i+1==count?1:0;
  sSaturnMemoryFile image{bytes.data(),u32(bytes.size()),base};
  sSaturnPtr source{std::int32_t(base),&image};
  const auto expected=referenceQuadReader(source),actual=initVdp1Quad(source);
  assert(actual==expected && actual.size()==count);
  assert(actual.back().m0_isLast==1);
 }
 // Reject invalid image, truncated records and unrepresentable frame indexes
 // before any reference reader or native consumer is called.
 using lagi::QuadTableStatus;
 std::vector<std::uint8_t> bytes(257*lagi::quad_record_bytes);
 sSaturnMemoryFile image{bytes.data(),u32(bytes.size()),base};
 sSaturnPtr source{std::int32_t(base),&image};
 assert(initVdp1Quad({std::int32_t(base),nullptr}).empty());
 assert(initVdp1Quad({std::int32_t(base-1),&image}).empty());
 assert(initVdp1Quad({std::int32_t(base+image.m_dataSize),&image}).empty());
 assert(initVdp1Quad(source).empty());
 bytes[256*lagi::quad_record_bytes]=1;
 assert(lagi::inspect_quad_table(bytes.data(),bytes.size(),base,base).status==QuadTableStatus::frame_index_limit);
 assert(initVdp1Quad(source).empty());
 bytes[0]=1;image.m_dataSize=27;
 assert(lagi::inspect_quad_table(bytes.data(),27,base,base).status==QuadTableStatus::truncated_record);
 assert(initVdp1Quad(source).empty());
 image.m_dataSize=28;
 assert(initVdp1Quad(source).size()==1);
 image.m_data=nullptr;
 assert(initVdp1Quad(source).empty());
 assert(lagi::inspect_quad_table(bytes.data(),28,0x7ffffff0u,0x7ffffff0u).status==QuadTableStatus::address_range);
 std::puts("PASS: 256 synthetic sequences match the existing reader field-for-field; invalid extents rejected");
 // Optional local input only: compare actual data records and print metadata,
 // never the resource bytes. Expects image path, base, one or more addresses.
 if(argc>1){
  assert(argc>=4);
  std::ifstream input(argv[1],std::ios::binary);
  assert(input);
  std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(input)),{});
  const auto fileBase=static_cast<u32>(std::stoul(argv[2],nullptr,0));
  sSaturnMemoryFile resource{data.data(),u32(data.size()),fileBase};
  for(int i=3;i<argc;++i){
   const auto address=static_cast<u32>(std::stoul(argv[i],nullptr,0));
   const auto e=lagi::inspect_quad_table(data.data(),data.size(),fileBase,address);
   assert(e.valid());
   sSaturnPtr record{std::int32_t(address),&resource};
   assert(initVdp1Quad(record)==referenceQuadReader(record));
   std::printf("PASS record=%08X frames=%u cycleTicks=%u\n",unsigned(address),e.frames,e.cycle_ticks);
  }
 }
}
