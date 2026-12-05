#pragma once
#include "lagi/garil_boss_growth_particle.h"

namespace lagi {
// 0602CA08/5C/A4: SH2 DIV0S (screen) or DIV0U (near), eight DIV1
// instructions, ROTCL, EXTU.B, SHLL8. Keep the 8-bit ratio and signed
// division rounding rather than substituting a floating-point intersection.
constexpr std::int32_t bossGrowthClipWeight(std::int32_t numerator,std::int32_t denominator,bool signedDivision) {
    auto n=std::uint32_t(numerator)<<8;const auto d=std::uint32_t(denominator)<<8;
    bool q=signedDivision && (n>>31),m=signedDivision && (d>>31),t=q!=m;
    for(unsigned i=0;i<8;++i){
        const bool oldQ=q;q=(n>>31)!=0;n=(n<<1)|unsigned(t);
        const auto before=n;bool carry=false;
        if(oldQ==m){n-=d;carry=n>before;}else{n+=d;carry=n<before;}
        q=carry^q^m;t=q==m;
    }
    return static_cast<std::int32_t>(((n<<1)|unsigned(t))&255u)<<8;
}
template<std::size_t N>
constexpr bool bossGrowthClipAxis(std::array<std::array<std::int32_t,N>,2>& p,unsigned axis,std::int32_t bound,bool upper,bool signedDivision){
    const bool a=upper?p[0][axis]>bound:p[0][axis]<bound;
    const bool b=upper?p[1][axis]>bound:p[1][axis]<bound;
    if(a&&b)return false;
    if(a||b){
        auto& out=p[a?0:1];const auto& in=p[a?1:0];
        const auto w=bossGrowthClipWeight(growthEffectSub(bound,out[axis]),growthEffectSub(in[axis],out[axis]),signedDivision);
        for(unsigned i=0;i<N;++i)if(i!=axis)out[i]=growthEffectAdd(out[i],growthEffectMul(w,growthEffectSub(in[i],out[i])));
        out[axis]=bound;
    }
    return true;
}
struct BossGrowthLineProjection {
    std::int32_t nearZ{},farZ{},widthScale{},heightScale{};
    std::int32_t left{},right{},bottom{},top{};
};
using BossGrowthScreenLine=std::array<std::array<std::int32_t,2>,2>;
constexpr std::int32_t bossGrowthLineReciprocal(std::int32_t z){
    if(z<=0)return std::numeric_limits<std::int32_t>::max();
    const auto q=0x100000000ll/z;
    return q>std::numeric_limits<std::int32_t>::max()?std::numeric_limits<std::int32_t>::max():static_cast<std::int32_t>(q);
}
// 0602CCFC: near clipping first; unlike near, far rejects if either
// endpoint >= far. Project through two fixed multiplies with raw integer
// scale, then clip in screen order +X,-X,+Y,-Y. Y inversion is packet-side.
constexpr bool projectBossGrowthLine(BossGrowthParticleLine line,const BossGrowthLineProjection& p,BossGrowthScreenLine& screen){
    if(p.nearZ<=0 || p.farZ<=p.nearZ || p.left>p.right || p.bottom>p.top)return false;
    if(!bossGrowthClipAxis(line,2,p.nearZ,false,false))return false;
    if(line[0][2]>=p.farZ || line[1][2]>=p.farZ)return false;
    for(unsigned i=0;i<2;++i){
        const auto inv=bossGrowthLineReciprocal(line[i][2]);
        screen[i][0]=growthEffectMul(p.widthScale,growthEffectMul(line[i][0],inv));
        screen[i][1]=growthEffectMul(p.heightScale,growthEffectMul(line[i][1],inv));
    }
    return bossGrowthClipAxis(screen,0,p.right,true,true) && bossGrowthClipAxis(screen,0,p.left,false,true) &&
        bossGrowthClipAxis(screen,1,p.top,true,true) && bossGrowthClipAxis(screen,1,p.bottom,false,true);
}
} // namespace lagi
