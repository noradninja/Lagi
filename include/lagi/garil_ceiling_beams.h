#pragma once
#include "lagi/native_formation_motion.h"
#include <algorithm>
#include <limits>

namespace lagi {
using GarilBeamVec=std::array<std::int32_t,3>;
using GarilBeamLine=std::array<GarilBeamVec,2>;
using GarilBeamQuad=std::array<std::array<std::int32_t,2>,4>;
constexpr std::uint32_t garilBeamTable=0x060B1820;
constexpr std::uint16_t garilBeamSource=0x54,garilBeamSize=0x0250,
    garilBeamColor=0x2220,garilBeamMode=0x0580,garilBeamControl=0x1002;
constexpr std::array<std::int32_t,4> garilBeamAngles{0x71c71c,0x9f49f4,0xcccccc,0xfa4fa4};
constexpr std::int32_t garilBeamLength=-0x1e000;
// 06062BE0..D38 and 06062D50..E3E: the eight rows are contiguous;
// initial sweep uses 7..0, then row7 at the fixed forward Z. Later
// spawn decrements the signed short at +78 (low byte at +79).
template<class Read>
GarilBeamVec garilBeamPosition(const GarilBeamVec& dragon,unsigned row,bool forward,Read read) {
    const auto ea=garilBeamTable+12*row;
    return {formationAdd(dragon[0],read(ea)),read(ea+4),
        formationAdd(dragon[2],forward?-0x280000:read(ea+8))};
}
constexpr unsigned nextGarilBeamRow(unsigned row){return row?row-1:7;}
inline bool garilBeamPassed(std::int32_t dragonZ,std::int32_t originZ,std::int32_t distance) {
    return dragonZ<formationSubtract(originZ,distance);
}
// MAIN0602EBF0/0602ECF6 clip BOTH near and far planes using the
// signed full-product divider (06035686), not rayDisplay's quantized
// near-only clip. Exact boundary is inside; reject two outside endpoints.
inline bool clipGarilBeamPlane(GarilBeamLine& line,std::int32_t bound,bool lower) {
    const bool a=lower?line[0][2]<bound:line[0][2]>bound;
    const bool b=lower?line[1][2]<bound:line[1][2]>bound;
    if(a&&b)return false;
    if(a||b) {
        auto& outside=line[a?0:1];const auto& inside=line[a?1:0];
        const auto numerator=formationSubtract(bound,inside[2]);
        const auto denominator=formationSubtract(outside[2],inside[2]);
        if(!denominator)return false;
        for(unsigned axis=0;axis<2;++axis) {
            const auto product=std::int64_t(formationSubtract(outside[axis],inside[axis]))*numerator;
            outside[axis]=formationAdd(inside[axis],formationSignedBits(std::uint32_t(product/denominator)));
        }
        outside[2]=bound;
    }
    return true;
}
struct GarilBeamBounds {std::int32_t left,right,bottom,top;};
// MAIN0602EDF6: each corner is independently clamped only beyond
// the corresponding guard bound; reject when all four were clamped.
inline bool clipGarilBeamScreen(GarilBeamQuad& quad,const GarilBeamBounds& visible,const GarilBeamBounds& guard) {
    unsigned clipped=0;
    for(auto& p:quad) {
        bool changed=false;
        if(p[0]<visible.left&&p[0]<guard.left){p[0]=guard.left;changed=true;}
        else if(p[0]>visible.right&&p[0]>guard.right){p[0]=guard.right;changed=true;}
        if(p[1]<visible.bottom&&p[1]<guard.bottom){p[1]=guard.bottom;changed=true;}
        else if(p[1]>visible.top&&p[1]>guard.top){p[1]=guard.top;changed=true;}
        clipped+=changed;
    }
    return clipped!=4;
}
// MAIN0602F3E4: angle from the UNPROJECTED, depth-clipped XY delta.
// The four corners use sin +/- cos, so this is not the usual tapered
// laser strip (which would omit the extension along the beam axis).
// Projection widths and heights are native raw integer scale words.
template<class Angle,class Sin,class Cos>
bool projectGarilBeam(GarilBeamLine& line,std::int32_t width0,std::int32_t width1,
    std::int32_t near,std::int32_t far,std::int32_t scaleX,std::int32_t scaleY,
    const GarilBeamBounds& visible,const GarilBeamBounds& guard,
    Angle angle,Sin sin,Cos cos,GarilBeamQuad& quad) {
    if(near<=0||far<near||!clipGarilBeamPlane(line,near,true)||!clipGarilBeamPlane(line,far,false))return false;
    const auto theta=angle(formationSubtract(line[0][1],line[1][1]),formationSubtract(line[0][0],line[1][0]));
    const auto s=sin(theta),c=cos(theta);
    const auto minus=formationSubtract(s,c),plus=formationAdd(s,c);
    const auto a=formationMultiply(width0,minus),b=formationMultiply(width0,plus);
    const auto d=formationMultiply(width1,minus),e=formationMultiply(width1,plus);
    const auto& p=line[0];const auto& q=line[1];
    const auto reciprocal=[](std::int32_t z){return std::int32_t(std::min<std::int64_t>(0x100000000ll/z,std::numeric_limits<std::int32_t>::max()));};
    const auto r0=reciprocal(p[2]),r1=reciprocal(q[2]);
    const auto project=[](std::int32_t scale,std::int32_t v,std::int32_t ratio){return formationMultiply(scale,formationMultiply(v,ratio));};
    quad={{{project(scaleX,formationSubtract(p[0],a),r0),project(scaleY,formationAdd(p[1],b),r0)},
           {project(scaleX,formationAdd(p[0],b),r0),project(scaleY,formationAdd(p[1],a),r0)},
           {project(scaleX,formationAdd(q[0],d),r1),project(scaleY,formationSubtract(q[1],e),r1)},
           {project(scaleX,formationSubtract(q[0],e),r1),project(scaleY,formationSubtract(q[1],d),r1)}}};
    return clipGarilBeamScreen(quad,visible,guard);
}
// Original packet sorting uses clipped second depth and low MACL word.
inline std::uint16_t garilBeamBucket(std::int32_t z,std::int32_t inverseFar) {
    return std::uint16_t((std::uint32_t(z)*std::uint32_t(inverseFar))>>16);
}
}
