#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include "lagi/rbg_coefficient_address.h"
#include "lagi/rbg_coefficient_span.h"

namespace lagi {
// RG32F: R retains the exact binary fixed-point value, G the native invalid
// bit. Never use half precision: it moves projected source-pixel boundaries.
struct RbgCoefficientRow {float scale=1.0f, invalid=0.0f;};
using RbgCoefficientRows=std::array<RbgCoefficientRow,256>;
inline RbgCoefficientRow decodeRbgCoefficient(const unsigned char* raw,
    unsigned address,unsigned size) {
    auto byte=[&](unsigned offset){return unsigned(raw[(address+offset)&0x7ffff]);};
    if(size==2) {
        const unsigned word=byte(0)|(byte(1)<<8);
        int value=int(word&0x7fff);
        if(value&0x4000)value-=0x8000;
        return {float(value)/1024.0f,word&0x8000?1.0f:0.0f};
    }
    const unsigned word=byte(0)|(byte(1)<<8)|(byte(2)<<16)|(byte(3)<<24);
    int value=int(word&0xffffff);
    if(value&0x800000)value-=0x1000000;
    return {float(value)/65536.0f,word&0x80000000?1.0f:0.0f};
}
inline bool buildRbgCoefficientRows(const unsigned char* raw,const float* coefficient,
    unsigned base,unsigned size,bool enabled,RbgCoefficientRows& output) {
    if(!enabled) {output.fill({1,0});return true;}
    if(!raw || (size!=2 && size!=4) || coefficient[2]!=0 ||
       !std::isfinite(coefficient[0]) || !std::isfinite(coefficient[1]) ||
       coefficient[0]<0 || coefficient[0]>65536 ||
       std::abs(coefficient[1])>32768)return false;
    RbgCoefficientRows next{};
    for(unsigned y=0;y<224;++y) {
        const double exact=double(coefficient[0])+double(coefficient[1])*y;
        // Preserve both fused and unfused FP32 shader evaluation. Reject any
        // index near a rounding boundary instead of changing its source word.
        volatile float product=coefficient[1]*float(y);
        const float separate=coefficient[0]+product;
        const float fused=std::fma(coefficient[1],float(y),coefficient[0]);
        const double index=std::floor(exact);
        if(std::floor(double(separate))!=index || std::floor(double(fused))!=index)
            return false;
        const unsigned wrapped=static_cast<unsigned>(static_cast<std::int64_t>(index))&0xffff;
        next[y]=decodeRbgCoefficient(raw,base+wrapped*size,size);
    }
    output=next;
    return true;
}
inline bool buildRbgFixedCoefficientRows(const unsigned char* raw,const RbgFixedCoefficient& c,
    unsigned base,unsigned size,bool enabled,RbgCoefficientRows& output) {
    if(!enabled){output.fill({1,0});return true;}
    if(!raw||!c.valid||c.dot||(size!=2&&size!=4))return false;
    RbgCoefficientRows next{};
    for(unsigned y=0;y<224;++y)
        next[y]=decodeRbgCoefficient(raw,rbgFixedCoefficientAddress(c,base,size,y,0),size);
    output=next;return true;
}
// Four RG32F rows: A and B native-line values (or origins/steps), followed
// by A and B bounded coefficient tables. Row-only and per-dot parameters
// may coexist. No raw byte decode is needed in the fragment program.
using RbgCoefficientLookup=std::array<RbgCoefficientRow,rbgCoefficientLookupWidth*4>;
inline bool buildRbgCoefficientLookupPlane(const unsigned char* raw,
    const RbgFixedCoefficient& c,unsigned base,unsigned size,bool enabled,
    unsigned plane,int xMin,int xMax,RbgCoefficientLookup& out) {
    if(plane>1||(enabled&&(!raw||!c.valid||(size!=2&&size!=4))))return false;
    auto* head=out.data()+plane*rbgCoefficientLookupWidth;
    auto* lut=out.data()+(plane+2)*rbgCoefficientLookupWidth;
    if(!enabled) {std::fill_n(head,224,RbgCoefficientRow{});return true;}
    if(!c.dot) {
        for(unsigned y=0;y<224;++y)
            head[y]=decodeRbgCoefficient(raw,rbgFixedCoefficientAddress(c,base,size,y,0),size);
        return true;
    }
    RbgCoefficientSpan span;
    if(!buildRbgCoefficientSpan(c,xMin,xMax,span))return false;
    for(unsigned y=0;y<224;++y)head[y]={span.origin[y],span.step};
    for(unsigned i=0;i<span.count;++i)
        lut[i]=decodeRbgCoefficient(raw,(unsigned(std::uint16_t(span.first+i))*size)&0x7ffffu,size);
    return true;
}
} // namespace lagi
