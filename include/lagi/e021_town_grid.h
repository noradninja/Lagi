#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace lagi {
struct E021TownGrid {
    std::uint32_t setup{},grid{},cell{},script{};
    unsigned slot{},placements{},uniqueMeshes{},vertices{},quads{};
};
// Authored E021 DRAM table has five entries, not three MCB/CGB pairs.
inline constexpr std::array<const char*,5> e021DramNames{
    "COMMON3.MCB","COMMON3.CGB","EVT021MP.MCB","EVT021MP.CGB","DRAGONM1.MCB"};
inline constexpr std::array<unsigned,5> e021DramSizes{284236,20416,5824,51616,101388};
// MAIN06031EEA takes the last entry (slot4) with no character allocation.
// The host allocateNPC already handles a missing following entry.
template<class Bytes,class Size>bool preflightE021Dram(const Bytes& prg,Size fileSize){
    if(prg.base!=0x06054000||!prg.span(0x06054124,4))return false;
    const auto table=prg.longword(0x06054124);
    if(!prg.span(table,24)||prg.longword(table+20)!=0xffffffffu)return false;
    for(unsigned i=0;i<e021DramNames.size();++i){
        std::string name;unsigned size=0;
        if(!prg.filename(prg.longword(table+4*i),name)||name!=e021DramNames[i]||
           !fileSize(name.c_str(),size)||size!=e021DramSizes[i])return false;
    }
    return true;
}
// The shared grid Draw reads a depth-key table and a terminated placement
// list. Validate all records before readTownSetup or get3DModel can read them.
template<class Bytes>bool preflightE021TownGrid(const Bytes& prg,const Bytes& mcb,std::size_t textureBytes,E021TownGrid& out){
    if(prg.base!=0x06054000||mcb.base||mcb.size!=5824||textureBytes!=51616||!prg.span(0x06054140,8))return false;
    E021TownGrid p;p.script=prg.longword(0x06054140);p.setup=prg.longword(0x06054144);
    if(p.script!=0x06054174||!prg.span(p.script,1)||!prg.span(p.setup,12))return false;
    p.slot=prg.byte(p.setup);p.grid=prg.longword(p.setup+4);const auto scripts=prg.longword(p.setup+8);
    if(p.slot!=2||!prg.span(p.grid,20)||!prg.span(scripts,4)||prg.longword(scripts)!=p.script)return false;
    if(prg.longword(p.grid)!=0x01010000||prg.longword(p.grid+4)!=0x400000||prg.longword(p.grid+12)||prg.longword(p.grid+16))return false;
    const auto cells=prg.longword(p.grid+8);if(!prg.span(cells,4))return false;
    p.cell=prg.longword(cells);if(!prg.span(p.cell,24)||prg.longword(p.cell+16)||prg.longword(p.cell+20))return false;
    if(prg.longword(p.cell)!=0x200000||prg.longword(p.cell+4)||prg.longword(p.cell+8)!=0x200000)return false;
    const auto rows=prg.longword(p.cell+12);if(!rows||!prg.span(rows,20*24))return false;
    std::array<bool,6> seen{};
    for(unsigned i=0;i<20;++i){
        const auto row=rows+i*24,table=prg.longword(row);
        if(i==19){for(unsigned j=0;j<24;++j)if(prg.byte(row+j))return false;break;}
        if(!table||!prg.span(table,8))return false;
        const auto key=prg.word(table);
        if(key<12||key>32||key%4||prg.word(table+2)||prg.word(table+4)||prg.word(table+6))return false;
        ++p.placements;const auto index=(key-12)/4;if(seen[index])continue;seen[index]=true;++p.uniqueMeshes;
        if(!mcb.span(key,4))return false;
        const auto mesh=mcb.longword(key);if(!mesh||!mcb.span(mesh,12))return false;
        const auto count=mcb.longword(mesh+4),vertex=mcb.longword(mesh+8);
        if(!count||count>64||!mcb.span(vertex,count*6))return false;
        p.vertices+=count;unsigned q=mesh+12,quads=0;
        for(;;){
            if(!mcb.span(q,8))return false;
            if(!(mcb.word(q)|mcb.word(q+2)|mcb.word(q+4)|mcb.word(q+6)))break;
            if(++quads>64||!mcb.span(q,44)||((mcb.word(q+8)>>8)&3)!=3)return false;
            for(unsigned k=0;k<4;++k)if(mcb.word(q+2*k)>=count)return false;
            if((mcb.word(q+10)&15)!=2||((mcb.word(q+12)>>3)&7)!=1)return false;
            const unsigned src=mcb.word(q+16)*8u,lut=mcb.word(q+14)*8u,size=mcb.word(q+18),w=((size>>8)&63)*8,h=size&255;
            if(!w||!h||src>textureBytes||w*h/2>textureBytes-src||lut>textureBytes||32>textureBytes-lut)return false;
            q+=44;
        }
        p.quads+=quads;
    }
    if(p.placements!=19||p.uniqueMeshes!=6||p.vertices!=116||p.quads!=88)return false;
    out=p;return true;
}
}
