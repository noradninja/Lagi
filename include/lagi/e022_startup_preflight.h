#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace lagi {
// Original English Disc 1 startup record. This does not execute the overlay.
struct E022StartupPlan {
    static constexpr std::uint32_t base=0x06054000;
    static constexpr std::array<const char*,4> names{{"COMMON3.MCB","COMMON3.CGB","CAMPMP3.MCB","CAMPMP3.CGB"}};
    static constexpr std::array<std::uint32_t,4> sizes{{284236,20416,7676,22688}};
    std::uint32_t script{},setup{},grid{},cell{},lightAngles{},lightColors{};
    std::uint32_t dramBytes{},vdp1Address{},vdp1Bytes{},projection{};
    unsigned dragonLevel{};
};
// ResourceSize(name) must query the same mounted disc and return zero on failure.
// Only publish a plan after all the referenced records and files are checked.
template<class ResourceSize>bool preflightE022Startup(const std::uint8_t* prg,std::size_t size,
                                                       ResourceSize resourceSize,E022StartupPlan& out){
    constexpr auto base=E022StartupPlan::base;
    if(!prg||size!=49208)return false;
    auto span=[&](std::uint32_t ea,std::size_t n){return ea>=base&&ea-base<=size&&n<=size-(ea-base);};
    auto word=[&](std::uint32_t ea){const auto* p=prg+(ea-base);return unsigned(p[0])*256u+p[1];};
    auto lng=[&](std::uint32_t ea){return (std::uint32_t(word(ea))<<16)|word(ea+2);};
    auto literal=[&](std::uint32_t ea,std::uint32_t expected){
        if(!span(ea,2))return false;
        const auto insn=word(ea);
        if(insn>>12!=13)return false;
        const auto pool=((ea+4)&~3u)+4*(insn&255u);
        return span(pool,4)&&lng(pool)==expected;
    };
    constexpr std::array<std::array<std::uint32_t,2>,15> literals{{
        {{0x06054068,0x0605dc74}},{{0x0605406c,0x000b0000}},{{0x0605406e,0x00250000}},
        {{0x06054070,0x060314e2}},{{0x06054076,0x00063800}},{{0x06054078,0x25c18800}},
        {{0x0605407a,0x060316e8}},{{0x06054082,0x06054158}},{{0x06054084,0x0605e008}},
        {{0x06054086,0x0600cbfc}},{{0x0605408c,0x0603050a}},{{0x0605409e,0x01c71c71}},
        {{0x060540a0,0x06056b90}},{{0x060540a6,0x0605bb2c}},{{0x060540ac,0x0600b3c6}}
    }};
    constexpr std::array<unsigned,15> instructions{{0xd727,0xd627,0xd528,0xd328,0xd628,0xd528,0xd229,
        0xd528,0xd428,0xd329,0xd228,0xd427,0xd327,0xd227,0xd326}};
    for(unsigned i=0;i<literals.size();++i){
        const auto& pair=literals[i];
        if(word(pair[0])!=instructions[i]||!literal(pair[0],pair[1]))return false;
    }
    if(word(0x060540ae)!=0x430b||word(0x060540b0)!=0xe401)return false;
    E022StartupPlan plan;
    plan.script=0x06054158;plan.setup=0x0605e008;
    plan.dramBytes=0xb0000;plan.vdp1Address=0x25c18800;plan.vdp1Bytes=0x63800;
    plan.projection=0x01c71c71;plan.dragonLevel=1;
    constexpr std::uint32_t files=0x0605dc74;
    if(!span(files,20)||lng(files+16)!=0)return false;
    for(unsigned i=0;i<plan.names.size();++i){
        const auto ptr=lng(files+4*i);const auto n=std::strlen(plan.names[i])+1;
        if(!span(ptr,n)||std::memcmp(prg+(ptr-base),plan.names[i],n)||resourceSize(plan.names[i])!=plan.sizes[i])return false;
    }
    if(!span(plan.setup,12)||lng(plan.setup)!=0x02000000)return false;
    plan.grid=lng(plan.setup+4);const auto scripts=lng(plan.setup+8);
    if(plan.grid!=0x0605dff0||!span(plan.grid,20)||lng(plan.grid)!=0x01010000||
       lng(plan.grid+4)!=0x100000||!span(scripts,4)||lng(scripts)!=plan.script)return false;
    const auto cells=lng(plan.grid+8);
    if(!span(cells,4))return false;
    plan.cell=lng(cells);
    if(plan.cell!=0x0605df80||!span(plan.cell,16))return false;
    // First camera setup callback in the authored script (two arguments).
    // Check the actual instruction, pointer arguments and accessible data.
    if(!span(0x06054185,15)||prg[0x185]!=7||prg[0x186]!=2||
       lng(0x06054188)!=0x0605bbb8)return false;
    plan.lightAngles=lng(0x0605418c);plan.lightColors=lng(0x06054190);
    if(plan.lightAngles!=0x0605e048||plan.lightColors!=0x0605e050||
       !span(plan.lightAngles,8)||!span(plan.lightColors,12))return false;
    out=plan;return true;
}
}
