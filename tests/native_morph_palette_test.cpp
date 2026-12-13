#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
using u8=std::uint8_t;
using u16=std::uint16_t;
using s32=std::int32_t;
using u32=std::uint32_t;
struct Weight { s32 raw; s32 asS32() const { return raw; } };
static Weight morphDragonAccumulator[3]{{65536},{0},{0}};
static unsigned stores=0, notifications=0, notifiedAddress=0, notifiedBytes=0;
static u16 READ_BE_U16(const u16* p) {
    const auto* b=reinterpret_cast<const u8*>(p);
    return u16((unsigned(b[0])<<8)|b[1]);
}
static void WRITE_BE_U16(u16* p,u16 v) {
    auto* b=reinterpret_cast<u8*>(p);
    b[0]=u8(v>>8); b[1]=u8(v); ++stores;
}
alignas(u16) static std::array<u8,0x80000> vram{};
static u8* getVdp1Pointer(u32 address) {
    assert(address==0x25C12000); return vram.data()+0x12000;
}
static void invalidateVdp1TextureRange(u32 address,u32 bytes) {
    ++notifications; notifiedAddress=address; notifiedBytes=bytes;
}
struct Models { unsigned m6_textureOffset; };
struct Level { s32 m0_numMCBEntries; };
#include "production.inc"
int main() {
    constexpr unsigned count=80, words=count*16;
    constexpr unsigned span=words*sizeof(u16);
    alignas(u16) std::array<u8,3*span> mcb{};
    const Models out{0x65c}, a{0}, b{span/8}, c{2*span/8};
    const Level level{count};
    auto* dst=reinterpret_cast<u16*>(vram.data()+0x12000+out.m6_textureOffset*8);
    auto* src=reinterpret_cast<u16*>(mcb.data());
    for(unsigned i=0;i<words;++i) {
        WRITE_BE_U16(src+i,0x001f);
        WRITE_BE_U16(src+words+i,0x03e0);
        WRITE_BE_U16(src+2*words+i,0x7c00);
    }
    auto run=[&] { stores=0; runPalette(&out,&a,&b,&c,mcb.data(),&level); assert(stores==words); };
    run();
    assert(notifications==1 && notifiedAddress==0x25C12000+out.m6_textureOffset*8 && notifiedBytes==span);
    assert(READ_BE_U16(dst)==0x801f && READ_BE_U16(dst+words-1)==0x801f);
    run(); assert(notifications==1);
    // A write from elsewhere, even with an unchanged cursor, must be repaired.
    WRITE_BE_U16(dst+words-1,0x001f);
    run(); assert(notifications==2 && READ_BE_U16(dst+words-1)==0x801f && notifiedBytes==span);
    morphDragonAccumulator[0].raw=32768; morphDragonAccumulator[1].raw=32768;
    run(); assert(notifications==3 && READ_BE_U16(dst)==0x81ef);
    run(); assert(notifications==3);
    // Changed source palette with unchanged weights, only final word differs.
    WRITE_BE_U16(src+words-1,0x001d);
    run(); assert(notifications==4 && READ_BE_U16(dst+words-1)==0x81ee);
    run(); assert(notifications==4);
    assert(vram[0x12000+out.m6_textureOffset*8-1]==0);
    assert(vram[0x12000+out.m6_textureOffset*8+span]==0);
    puts("PASS native palette writes, no-op notification, external overwrite, full span, quantized blend and bounds");
}
