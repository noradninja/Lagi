#pragma once
#include "lagi/e021_scene_preflight.h"
namespace lagi {
struct E021PaletteSequence {
    std::uint32_t destination{},length{};
    bool oneShot{};
    struct Frame{std::uint32_t source{};unsigned delay{};};
    std::vector<Frame> frames;
};
inline bool decodeE021PaletteSequence(const E021Bytes& prg,std::uint32_t address,E021PaletteSequence& out){
    constexpr std::array<std::uint32_t,5> descriptors{0x06061974,0x06061a00,0x06061a8c,0x06061b18,0x06061ba4};
    if(std::find(descriptors.begin(),descriptors.end(),address)==descriptors.end()||!prg.span(address,12))return false;
    const auto slot=prg.word(address),flags=prg.byte(address+8),table=prg.longword(address+4);
    if(flags&~3u)return false;
    E021PaletteSequence p;p.length=(flags&2)?0x200:0x20;p.destination=slot*p.length;p.oneShot=(flags&1)!=0;
    if(p.destination>=0x1000||p.length>0x1000-p.destination)return false;
    for(unsigned i=0;i<=15;++i){
        const auto a=table+i*8;
        if(a<table||!prg.span(a,8))return false;
        const auto source=prg.longword(a);
        if(!source){if(i!=15)return false;out=std::move(p);return true;}
        if(i==15||!prg.span(source,p.length))return false;
        p.frames.push_back({source,prg.word(a+4)});
    }
    return false;
}
struct E021PaletteSequenceState{
    std::int32_t remaining{},delay{};
    unsigned index{};
    bool finished{};
    bool start(std::int32_t half){if(half<0||half>3450)return false;remaining=half+1;return true;}
    // Original060577D0: completed playback supplies one tick per update;
    // otherwise use old minus current remaining half-position, not elapsed
    // host time. A backwards or impossible counter is rejected, not spun.
    template<class Copy>bool update(const E021PaletteSequence& p,bool done,std::int32_t half,Copy copy){
        if(finished)return true;
        if(p.frames.empty()||(!done&&(half<0||half>remaining||half>3450)))return false;
        unsigned ticks=done?1u:unsigned(remaining-half);
        if(!done)remaining=half;
        while(ticks--&&!finished){
            if(--delay>=0)continue;
            if(index==p.frames.size()){
                if(p.oneShot){finished=true;break;}
                index=0;
            }
            const auto& f=p.frames[index++];copy(f.source,p.destination,p.length);delay=static_cast<std::int32_t>(f.delay);
        }
        return true;
    }
};
}
