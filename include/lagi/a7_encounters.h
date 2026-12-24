#pragma once
#include <array>
#include <cstdint>

namespace lagi::a7 {
using Weights=std::array<std::int16_t,4>;
// BTL_A7 0605816C, 06058FFA, 0605A690..A6D2, 06054CD4.
// These are damage factors in tenths, shared by damage and the WEAK HUD.
constexpr Weights weights(int slot,int variant) {
    switch(slot) {
    case 14: return {20,10,1,10};
    case 16: return {20,10,20,10};
    case 18: return variant==2 ? Weights{12,10,10,10} : Weights{0,10,12,10};
    default: return {10,10,10,10};
    }
}

// The six-skimmer factory writes +F000 both to current and target Y
// (06059D48..50). The paired formation has its own altitude table.
constexpr int centerLift(unsigned factory) {return factory==0x06059d14 ? 0xf000 : 0;}
constexpr int diveStep=0x999;
constexpr int diveBottom=-0xd000;
constexpr int depth(int old,bool diving) {
    if (diving) return old<diveBottom+diveStep ? diveBottom : old-diveStep;
    return old>-diveStep ? 0 : old+diveStep;
}
constexpr int liveIndex(unsigned mask,unsigned first) {
    for(unsigned i=0;i<8;++i) if(mask & (1u<<((first+i)&7)))return (first+i)&7;
    return -1;
}

// Values are overlay text IDs. Turn ordering is provisional.
enum Move { Wait=-2, Dive=-1, Laser=2, Storm=3, Evade=4, Shield=5, Poor=6, Ray=9, Sphere=10,
    Slash=13, Beam=16, Provoke=17, PairLaser=19, PairStorm=20, PairEvade=21,
    PairRay=22, Stream=23, PairPoor=25 };
struct Action {Move name; unsigned shooters; int shift=0;};
// 0605A00E..A0D6 keeps separate front and flank counters. A prepared
// rear attack is resolved before the next quadrant decision (0605A15A).
struct SkimmerTurns {
    unsigned front=0;
    bool flank=false, ready=false;
    constexpr Action step(unsigned actors,unsigned cursor,int q) {
        const int first=liveIndex(actors,cursor);
        if(first<0)return {Wait,0};
        const unsigned one=1u<<first;
        if(ready) {
            ready=false;
            return {Ray,one};
        }
        if(q==0) {
            if(++front<=5)return {Wait,0};
            front=0;
        } else if(q==1 || q==3) {
            flank=!flank;
            if(flank)return {Sphere,actors};
        }
        // The final survivor can fire without leaving an empty target list.
        if(actors==one)return {Ray,one};
        ready=true;
        return {Dive,0};
    }
};
constexpr Action plan(int slot,bool mixed,unsigned live,unsigned turn,int q,
                      unsigned cursor,bool primed,int pattern) {
    if(!live)return {Poor,0};
    const unsigned one=1u<<liveIndex(live,cursor);
    const int side=q==1?2:q==3?1:0;
    if(mixed) {
        const unsigned air=live&15, water=live&240;
        if(side && air && water)return {PairEvade,0,side};
        if(side && !air && turn%2==0)return {PairPoor,0};
        const unsigned group=(!air || (water && turn%4>=2))?water:air;
        const unsigned lead=1u<<liveIndex(group,cursor);
        if(group==air)return turn%2?Action{PairStorm,air}:Action{PairLaser,lead};
        return turn%2?Action{Stream,water}:Action{PairRay,lead};
    }
    if(slot==12)return {Slash,one};
    if(slot==14) {
        if(q==2 && primed)return {Beam,live};
        if(!q && turn%6==5)return {Provoke,0};
        return {Provoke,0,pattern==0?1:pattern==1?2:3};
    }
    // Standalone skimmers are handled by SkimmerTurns before this dispatch.
    if(side)return live&1?Action{Evade,0,side}:Action{Poor,0};
    if(q==2)return {Shield,0};
    return turn%2 && (live&1)?Action{Storm,live}:Action{Laser,one};
}
} // namespace lagi
