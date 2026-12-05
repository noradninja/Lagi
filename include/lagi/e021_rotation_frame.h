#pragma once
#include <array>
#include <cstdint>
namespace lagi {
// E021 06054ED4/06055044. Use explicit SH-2 low-word arithmetic: no
// signed-overflow or negative-left-shift UB in host translation terms.
inline std::int32_t e021S32(std::uint32_t u){return u<=0x7fffffffu?std::int32_t(u):std::int32_t(std::int64_t(u)-0x100000000ll);}
inline std::int16_t e021S16(std::uint32_t u){u&=0xffffu;return u<=0x7fffu?std::int16_t(u):std::int16_t(std::int32_t(u)-0x10000);}
inline std::int32_t e021MulFP(std::int32_t a,std::int32_t b){
    const auto p=std::int64_t(a)*b;
    return e021S32(std::uint32_t(p/65536-(p<0&&p%65536!=0)));
}
struct E021RotationFrame {
    std::array<std::int32_t,3> position{};
    std::array<std::int16_t,3> rotation{};
    std::array<std::int16_t,4> clipping{};
    std::array<std::int16_t,2> projection{};
    std::int32_t scale{},groundOffset{};
};
struct E021RotationPass {
    std::int32_t focal{},pitch{},yaw{},roll{},scale{};
    std::int16_t pivotX{},pivotY{},pivotZ{};
    std::array<std::int32_t,3> baseTranslation{};
};
inline bool makeE021RotationPass(const E021RotationFrame& f,unsigned plane,E021RotationPass& out){
    if(plane>1||f.projection[0]<=0||f.projection[1]<=0||f.scale<=0)return false;
    E021RotationPass p;
    p.focal=(std::int32_t(f.projection[1])*65536)/f.projection[0];
    p.pitch=e021S32(0xfc000000u-std::uint32_t(std::int32_t(f.rotation[0])*65536));
    p.yaw=e021S32(0u-std::uint32_t(std::int32_t(f.rotation[1])*65536));
    p.roll=e021S32(0u-std::uint32_t(std::int32_t(f.rotation[2])*65536));
    p.scale=f.scale;
    p.pivotX=std::int16_t((std::int32_t(f.clipping[0])+f.clipping[2])/2);
    p.pivotY=std::int16_t((std::int32_t(f.clipping[1])+f.clipping[3])/2);
    p.pivotZ=f.projection[1];
    p.baseTranslation={e021MulFP(f.scale,e021S32(std::uint32_t(f.position[0])*16u)),
        e021MulFP(f.scale,e021S32(std::uint32_t(f.position[2])*16u)),
        e021S32((std::uint32_t(f.position[1])-std::uint32_t(f.groundOffset)+(plane?0xfff40b34u:0u))*16u)};
    out=p;return true;
}
inline std::array<std::int32_t,3> e021RotationTranslation(const E021RotationPass& p,const std::array<std::int32_t,3>& matrixColumnZ){
    // Px=Cx, Py=Cy, Cz=0: only the Z difference survives the three dot terms.
    const std::array<std::int32_t,3> center{p.pivotX,p.pivotY,0};
    std::array<std::int32_t,3> v{};
    for(unsigned i=0;i<3;++i)v[i]=e021S32(std::uint32_t(p.baseTranslation[i])-std::uint32_t(matrixColumnZ[i])*std::uint32_t(p.pivotZ)-std::uint32_t(center[i])*65536u);
    return v;
}
struct E021HorizonStrip {
    // Native VDP1 command coordinates, already Y-negated by 0602CAF4.
    std::array<std::int16_t,8> coordinates{};
    std::uint16_t ctrl{0x1004},pmod{0x0400},color{0x8000};
    std::uint32_t sortDepth{0x7fffffffu};
};
inline E021HorizonStrip e021HorizonStrip(std::int32_t horizon){
    const auto a=e021S16(std::uint32_t(horizon)-114u),b=e021S16(std::uint32_t(horizon)-110u);
    E021HorizonStrip s;s.coordinates={-176,a,176,a,176,b,-176,b};return s;
}
inline std::array<std::uint16_t,4> e021Window(const E021RotationFrame& f){
    return {std::uint16_t(std::int32_t(f.clipping[0])*2),std::uint16_t(f.clipping[1]),
        std::uint16_t(std::int32_t(f.clipping[2])*2),std::uint16_t(f.clipping[3])};
}
}
