#pragma once
#include "lagi/e021_scene_preflight.h"
namespace lagi {
// Original E021 RBG0 Init 06054C3C. Decode bounded setup records and
// addresses before any native graphics register or video memory is changed.
struct E021BackgroundPlan {
    struct Copy{std::uint32_t source{},destination{},length{};};
    struct File{std::string name;std::uint32_t destination{};};
    struct Setting{unsigned type{};std::uint32_t value{};};
    std::array<Copy,3> palettes;
    std::array<File,3> files;
    std::array<std::vector<Setting>,4> config;
    std::array<std::array<std::uint32_t,16>,2> maps;
    std::array<std::uint16_t,7> priorities{};
    std::uint32_t scale{},cycleA0{},lineColor{},backColor{};
    std::uint16_t ramctlLow{},overPattern{};
};
inline bool decodeE021Background(const E021Bytes& prg,E021BackgroundPlan& out){
    if(prg.base!=0x06054000||!prg.span(0x06054c3c,0x298))return false;
    E021BackgroundPlan p;
    for(unsigned i=0;i<3;++i){
        const auto a=0x06054d80u+i*8;
        auto& c=p.palettes[i];const auto destination=prg.longword(a);
        c.source=prg.longword(a+4);c.length=i<2?prg.word(0x06054d5c):0x20;
        if(destination<0x25f00000u||destination>=0x25f01000u||!c.length||
           c.length>0x25f01000u-destination||!prg.span(c.source,c.length))return false;
        c.destination=destination-0x25f00000u;
    }
    constexpr std::array<std::uint32_t,3> fileDest{0x40000,0x60000,0x64000};
    for(unsigned i=0;i<3;++i){
        const auto a=0x06054db4u+i*8;
        if(prg.longword(a)!=0x25e00000u+fileDest[i]||!prg.filename(prg.longword(a+4),p.files[i].name))return false;
        p.files[i].destination=fileDest[i];
    }
    constexpr std::array<std::uint32_t,4> configPointers{0x06054d98,0x06054da0,0x06054da8,0x06054ec0};
    constexpr std::array<unsigned,4> counts{8,2,2,1};
    for(unsigned i=0;i<4;++i){
        const auto a=prg.longword(configPointers[i]);
        // Terminating enum is a single longword, not a complete pair.
        if(!prg.span(a,counts[i]*8+4)||prg.longword(a+counts[i]*8)!=0)return false;
        for(unsigned j=0;j<counts[i];++j){
            const auto type=prg.longword(a+8*j),value=prg.longword(a+8*j+4);
            if(type==0||type>46||value>15)return false;
            p.config[i].push_back({type,value});
        }
    }
    for(unsigned i=0;i<2;++i){
        const auto a=prg.longword(i?0x06054de0:0x06054dd8);
        if(!prg.span(a,64))return false;
        for(unsigned j=0;j<16;++j){
            const auto address=prg.longword(a+4*j);
            if(address<0x25e60000u||address>=0x25e80000u||(address&0x7ff))return false;
            p.maps[i][j]=address-0x25e00000u;
        }
    }
    p.scale=prg.longword(0x06054eb8);p.cycleA0=prg.longword(0x06054dd4);
    p.lineColor=prg.longword(0x06054e04);p.backColor=prg.longword(0x06054e0c);
    p.ramctlLow=prg.word(0x06054d5e);p.overPattern=prg.word(0x06054eb2);
    p.priorities={static_cast<std::uint16_t>(prg.word(0x06054d6a)),static_cast<std::uint16_t>(prg.word(0x06054d6c)),
        static_cast<std::uint16_t>(prg.word(0x06054d6e)),static_cast<std::uint16_t>(prg.word(0x06054d6e)),
        static_cast<std::uint16_t>(prg.word(0x06054d70)),static_cast<std::uint16_t>(prg.word(0x06054ea6)),3};
    if(!p.scale||p.lineColor>=0x40000||p.backColor>=0x40000||p.ramctlLow>255)return false;
    out=std::move(p);return true;
}
}
