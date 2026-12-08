#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace lagi {
struct E022BackgroundPlan {
    static constexpr std::uint32_t base=0x06054000;
    static constexpr std::array<unsigned,2> paletteSource{0x0605e05c,0x0605e25c};
    static constexpr std::array<unsigned,2> paletteDest{0xa00,0};
    static constexpr std::array<unsigned,2> fileDest{0x40000,0x60000};
    static constexpr std::array<unsigned,2> fileSize{131072,4096};
    static constexpr std::array<const char*,2> files{"CAMPSCR2.SCB","CAMPSCR2.PNB"};
    std::array<std::array<std::uint32_t,16>,2> maps{};
};
inline bool decodeE022Background(const std::uint8_t* data,std::size_t size,E022BackgroundPlan& out){
    constexpr auto base=E022BackgroundPlan::base;
    if(!data||size!=49208)return false;
    auto w=[&](unsigned a){auto p=data+(a-base);return unsigned(p[0])*256+p[1];};
    auto l=[&](unsigned a){return (std::uint32_t(w(a))<<16)|w(a+2);};
    constexpr std::array<std::array<unsigned,2>,18> refs{{
        {0x6054480,0x25f00a00},{0x6054484,0x605e05c},{0x605448c,0x25f00000},{0x6054490,0x605e25c},
        {0x6054494,0x605e4dc},{0x605449c,0x605e520},{0x60544a4,0x605e52c},
        {0x60544ac,0x25e40000},{0x60544b0,0x605e540},{0x60544b8,0x25e60000},{0x60544bc,0x605e550},
        {0x60544c8,0x13ff57ff},{0x60544cc,0x605e45c},{0x60544d4,0x605e49c},
        {0x60544d8,0x25e20000},{0x60544e4,0x25e24000},{0x60544f4,0x12800},{0x6054500,0x12801}
    }};
    for(auto v:refs)if(l(v[0])!=v[1])return false;
    if(w(0x6054462)!=0x200||w(0x6054464)!=0xb4||l(0x605457c)!=0x100000)return false;
    constexpr unsigned cfg[]={2,1,5,1,6,1,7,0,27,2,11,8,34,1,37,1,0,31,1,0,0};
    for(unsigned i=0;i<sizeof(cfg)/sizeof(cfg[0]);++i)if(l(0x605e4dc+4*i)!=cfg[i])return false;
    E022BackgroundPlan p;
    for(unsigned i=0;i<2;++i){
        const auto name=p.files[i];if(std::memcmp(data+0xa540+i*16,name,std::strlen(name)+1))return false;
        for(unsigned j=0;j<16;++j){
            const auto map=l(0x605e45c+i*64+j*4);
            if(map!=0x25e60000+i*0x800)return false;
            p.maps[i][j]=map;
        }
    }
    out=p;return true;
}
// Only the authored register fields are modified; no Camp CCCTL/CCRR setup.
template<class R>void applyE022BackgroundRegisters(R& r){
    r.mE_RAMCTL=(r.mE_RAMCTL&0xff00u)|0xb4u;r.m10_CYCA0=0x13ff57ffu;
    r.mA8_LCTA=(r.mA8_LCTA&0xfff80000u)|0x12800u;
    r.mAC_BKTA=(r.mAC_BKTA&0xfff80000u)|0x12801u;
    r.mE0_SPCTL=(r.mE0_SPCTL&0xfff0u)|3u;
    r.mE0_SPCTL=(r.mE0_SPCTL&0xf8ffu)|0x200u;
    r.mE0_SPCTL=(r.mE0_SPCTL&0xcfffu)|0x1000u;
    r.mF0_PRISA=0x204;r.mF2_PRISB=0x407;r.mF4_PRISC=r.mF6_PRISD=0x404;
    r.mF8_PRINA=0x600;r.mFA_PRINB=0x700;r.mFC_PRIR=3;r.mB8_OVPNRA=0;
}
inline std::int32_t e022Wrap(std::uint32_t x){return x<=0x7fffffffu?std::int32_t(x):std::int32_t(std::int64_t(x)-0x100000000ll);}
inline std::int32_t e022FloorDiv(std::int32_t a,std::int32_t b){return a/b-(a<0&&a%b!=0);}
struct E022BackgroundFrame {
    std::array<std::int32_t,3> position{},rotation{}; // full fixed-point camera angles
    std::array<std::int16_t,4> clipping{};
    std::array<std::int16_t,2> projection{};
    std::int32_t ground{};
};
struct E022RotationFrame {
    std::int32_t pitch{},yaw{},roll{},scale{0x40000};
    std::int16_t pivotX{},pivotY{},pivotZ{};
    std::array<std::int32_t,3> base{};
    std::array<std::uint16_t,4> window{};
};
inline bool makeE022RotationFrame(const E022BackgroundFrame& f,E022RotationFrame& out){
    if(f.projection[0]<=0||f.projection[1]<=0||f.clipping[2]<=f.clipping[0]||f.clipping[3]<=f.clipping[1])return false;
    E022RotationFrame p;
    p.pitch=e022Wrap(0xfc000000u-std::uint32_t(f.rotation[0]));p.yaw=e022Wrap(0u-std::uint32_t(f.rotation[1]));p.roll=e022Wrap(0u-std::uint32_t(f.rotation[2]));
    p.pivotX=std::int16_t((std::int32_t(f.clipping[0])+f.clipping[2])/2);
    p.pivotY=std::int16_t((std::int32_t(f.clipping[1])+f.clipping[3])/2);p.pivotZ=f.projection[1];
    // 16.16 multiplication by 0x100000 after the original shift-left 4.
    p.base={e022Wrap(std::uint32_t(f.position[0])*256u),e022Wrap(std::uint32_t(f.position[2])*256u),e022Wrap((std::uint32_t(f.position[1])-std::uint32_t(f.ground))*64u)};
    p.window={std::uint16_t(std::int32_t(f.clipping[0])*2),std::uint16_t(f.clipping[1]),std::uint16_t(std::int32_t(f.clipping[2])*2),std::uint16_t(f.clipping[3])};out=p;return true;
}
inline std::array<std::int32_t,3> e022GroundTranslation(const E022RotationFrame& p,const std::array<std::int32_t,3>& z){
    return {e022Wrap(std::uint32_t(p.base[0])-std::uint32_t(z[0])*std::uint32_t(p.pivotZ)-std::uint32_t(p.pivotX)*65536u),
            e022Wrap(std::uint32_t(p.base[1])-std::uint32_t(z[1])*std::uint32_t(p.pivotZ)-std::uint32_t(p.pivotY)*65536u),
            e022Wrap(std::uint32_t(p.base[2])-std::uint32_t(z[2])*std::uint32_t(p.pivotZ))};
}
inline std::array<std::int32_t,2> e022SkyScroll(std::int32_t yaw,std::int32_t horizon){
    return {e022Wrap(0u-std::uint32_t(e022FloorDiv(yaw,4096))*1024u),e022Wrap((511u-std::uint32_t(horizon))*65536u)};
}
}
