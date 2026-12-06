#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include <utility>
#include <algorithm>
namespace lagi {
struct E021SpriteFrame {
    unsigned delay{},ctrl{},pmod{},src{},size{},color{};
    std::array<std::int32_t,4> geometry{}; // width,height,x,y
};
struct E021SpritePlan {
    unsigned slot{},repeat{};
    std::array<std::int32_t,3> position{};
    std::vector<E021SpriteFrame> frames;
};
inline std::int32_t e021EffectS32(std::uint32_t v){return v<=0x7fffffffu?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000ll);}
// Bytes uses the existing E021Bytes checked span/BE reader interface.
template<class Bytes>bool decodeE021Sprite(const Bytes& prg,std::uint32_t address,std::size_t textureBytes,E021SpritePlan& out){
    if(address<0x0605ef9c||address>=0x0606028c||!prg.span(address,24))return false;
    E021SpritePlan p;p.slot=prg.word(address);p.repeat=prg.word(address+20);
    if(p.slot!=2||prg.word(address+2)!=0||p.repeat!=1||prg.word(address+22)!=0)return false;
    for(unsigned i=0;i<3;++i)p.position[i]=e021EffectS32(prg.longword(address+4+4*i));
    const auto table=prg.longword(address+16);
    constexpr std::array<std::pair<std::uint32_t,unsigned>,5> tables{{{0x0605e810,15},{0x0605e9b4,9},{0x0605eab0,14},{0x0605ec38,11},{0x0605ed6c,16}}};
    const auto match=std::find_if(tables.begin(),tables.end(),[&](const auto& t){return t.first==table;});
    if(match==tables.end()||!prg.span(table,28*match->second))return false;
    for(unsigned i=0;i<match->second;++i){
        auto a=table+28*i;E021SpriteFrame f;
        if(prg.byte(a)!=(i+1==match->second?1u:0u))return false;
        f.delay=prg.byte(a+1);f.ctrl=prg.word(a+2);f.pmod=prg.word(a+4);f.src=prg.word(a+6);f.size=prg.word(a+8);f.color=prg.word(a+10);
        const auto mode=(f.pmod>>3)&7,w=((f.size>>8)&63)*8,h=f.size&255;
        if(!f.delay||f.ctrl!=0x1001||(mode!=0&&mode!=1)||!w||!h||f.src*8u>textureBytes||w*h/2u>textureBytes-f.src*8u)return false;
        if(mode==1&&(f.color*8u>textureBytes||32>textureBytes-f.color*8u))return false;
        for(unsigned j=0;j<4;++j)f.geometry[j]=e021EffectS32(prg.longword(a+12+4*j));
        if(f.geometry[0]<=0||f.geometry[1]<=0)return false;
        p.frames.push_back(f);
    }
    out=std::move(p);return true;
}
struct E021SpriteClock {
    int remaining{},repeat{};unsigned index{},delay{},phase{};bool finished{};
    bool start(int half,unsigned repeats){if(half<0||half>3450||repeats>32767)return false;remaining=half+1;repeat=int(repeats);return true;}
    bool update(const E021SpritePlan& p,bool done,int half){
        if(finished)return true;
        if(p.frames.empty()||(!done&&(half<0||half>remaining||half>3450)))return false;
        unsigned ticks=done?1u:unsigned(remaining-half);if(!done)remaining=half;
        while(ticks--&&!finished){
            if(phase==0){index=delay=0;phase=1;continue;}
            if(phase==2){finished=true;break;}
            // MAIN0602CF38 increments BEFORE comparing to the frame delay.
            if(++delay>=p.frames[index].delay){delay=0;if(++index==p.frames.size()){
                index=0;if(--repeat<0)phase=2;
            }}
        }
        return true;
    }
};
// MAIN0602D836 uses inner reject limits and outer clamp limits. Preserve
// the original two-corner scaled sprite geometry, not a distorted quad.
struct E021SpriteClip {int minX,maxX,minY,maxY,outerMinX,outerMaxX,outerMinY,outerMaxY;};
inline bool e021ClipSprite(std::array<std::int32_t,4>& xy,const E021SpriteClip& c){
    unsigned mask=0;
    auto bound=[&](std::int32_t& v,int lo,int hi,int outerLo,int outerHi,unsigned lowBit,unsigned highBit,bool second){
        if(v<lo){if(second&&(mask&lowBit))return false;mask|=lowBit;v=std::max(v,outerLo);}
        else if(v>hi){if(second&&(mask&highBit))return false;mask|=highBit;v=std::min(v,outerHi);}
        return true;
    };
    return bound(xy[0],c.minX,c.maxX,c.outerMinX,c.outerMaxX,1,2,false)&&bound(xy[2],c.minX,c.maxX,c.outerMinX,c.outerMaxX,1,2,true)&&
           bound(xy[1],c.minY,c.maxY,c.outerMinY,c.outerMaxY,4,8,false)&&bound(xy[3],c.minY,c.maxY,c.outerMinY,c.outerMaxY,4,8,true);
}
inline std::uint16_t e021SpriteBucket(std::uint32_t z,std::uint32_t reciprocal){return std::uint16_t((z*reciprocal)>>16);}
}
