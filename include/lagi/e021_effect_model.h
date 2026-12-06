#pragma once
#include "lagi/e021_effect_sprite.h"
#include "lagi/garil_boss_growth_replacement.h"
namespace lagi {
struct E021ModelEffectPlan{
    unsigned slot{},hierarchy{},pose{},animation{},repeat{};
    std::array<std::int32_t,3> position{},rotation{};
};
template<class Bytes>bool decodeE021ModelEffect(const Bytes& prg,std::uint32_t address,E021ModelEffectPlan& out){
    if(address<0x06060274||address>0x0606034c||(address-0x06060274)%36||!prg.span(address,36))return false;
    E021ModelEffectPlan p;p.slot=prg.word(address);p.hierarchy=prg.word(address+28);p.animation=prg.word(address+30);p.pose=prg.word(address+32);p.repeat=prg.word(address+34);
    if(p.slot!=2||prg.word(address+2)||p.hierarchy!=4||p.animation!=0x28||p.pose!=0x24||p.repeat!=1)return false;
    for(unsigned i=0;i<3;++i){p.position[i]=e021EffectS32(prg.longword(address+4+4*i));p.rotation[i]=e021EffectS32(prg.longword(address+16+4*i));}
    out=p;return true;
}
// Reuse the bounds-checked mesh/hierarchy/animation readers from growth;
// E021 uses the same 4bpp LUT mesh format, but not the dragon asset layout.
inline bool preflightE021EffectModel(const std::vector<std::uint8_t>& mcb,std::size_t cgbSize,const E021ModelEffectPlan& p){
    using namespace growth_replacement_detail;
    if(mcb.size()!=5824||cgbSize!=51616||p.hierarchy!=4||p.animation!=0x28||p.pose!=0x24)return false;
    const Reader r{mcb};BossGrowthReplacementInfo info{};std::size_t root=0,anim=0,pose=0;unsigned bones=0;
    if(!r.key(p.hierarchy,root)||!r.key(p.animation,anim)||!r.key(p.pose,pose)||
       !animation(r,anim,bones)||bones!=1||r.u16(anim)!=0x38||r.u16(anim+4)!=11||!r.span(pose,36)||
       !hierarchy(r,root,cgbSize,bones,info)||info.quads!=15)return false;
    // The actual decoder reads nine full, uncompressed tracks (11 samples).
    const auto track=anim+r.u32(anim+8);
    for(unsigned t=0;t<9;++t)if(r.u16(track+t*2)!=11)return false;
    return true;
}
struct E021ModelEffectClock{
    int remaining{},repeat{};unsigned phase{};bool finished{};
    bool start(int half,unsigned repeats){if(half<0||half>3450||repeats>32767)return false;remaining=half+1;repeat=int(repeats);return true;}
    template<class Step>bool update(bool done,int half,unsigned frames,Step step){
        if(finished)return true;
        if(!frames||(!done&&(half<0||half>remaining||half>3450)))return false;
        unsigned ticks=done?1u:unsigned(remaining-half);if(!done)remaining=half;
        while(ticks--&&!finished){
            // Unlike the sprite initializer, model phase0 falls straight into
            // stepAnimation on the same tick (06058346 -> 0605834E).
            if(phase==2){finished=true;break;}
            phase=1;const auto frame=step();if(frame>=frames)return false;
            if(frame==frames-1&&--repeat<0)phase=2;
        }
        return true;
    }
};
}
