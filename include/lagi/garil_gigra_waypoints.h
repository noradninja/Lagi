#pragma once
#include "lagi/garil_gigralyph_initial_motion.h"

namespace lagi {
// 0606C612/0606C65A: cosine interpolation with arithmetic half-delta,
// truncated phase increment and endpoint check BEFORE the phase advances.
struct GigraWaypointCurve {
    GigralyphVec start{},half{},target{},current{};
    std::uint32_t phase{},increment{};
    void begin(const GigralyphVec& from,const GigralyphVec& to,unsigned duration) {
        start=current=from;target=to;phase=0;
        increment=duration?0x08000000u/duration:0;
        for(unsigned i=0;i<3;++i) {
            const auto d=formationSubtract(to[i],from[i]);
            half[i]=d/2-(d<0 && d%2!=0?1:0);
        }
    }
    template<class Cos> bool step(Cos cos) {
        if(phase>=0x08000000u) {
            current=target;phase=0x08000000u;increment=0;return true;
        }
        const auto c=cos((phase>>16)&0xfffu);
        for(unsigned i=0;i<3;++i)current[i]=formationSubtract(
            formationAdd(start[i],half[i]),formationMultiply(c,half[i]));
        phase+=increment;return false;
    }
};
struct GigraWaypointState {
    GigraWaypointCurve curve{};
    std::uint8_t normalPhase{},specialPhase{},index{};
    std::int16_t movementTimer{};
};
// 060591EA, 060592AE, 060594EA. The command-2 initializer really
// increments +140 (specialPhase), not +141 (normalPhase). Preserve it.
template<class Read32,class Pick,class Cos>
void stepGigraWaypoint(GigraWaypointState& s,GigralyphVec& local,
    unsigned form,unsigned command,std::uint8_t& route,Read32 lng,Pick pick,Cos cos) {
    auto read=[&](unsigned ea){GigralyphVec p{};for(unsigned i=0;i<3;++i)p[i]=formationSignedBits(lng(ea+4*i));return p;};
    if(form==1 && route==2) {
        if(s.specialPhase==0) {
            s.curve.begin(local,read(0x060B0848),150);s.movementTimer=0;++s.specialPhase;
        } else if(s.specialPhase==1) {
            if(s.curve.step(cos)){route=0;s.movementTimer=0;s.specialPhase=0;}
            local=s.curve.current;
        }
        return;
    }
    if(form<=1) {
        if(command==2 && s.normalPhase<=1)s.normalPhase=2;
        else if(command!=2 && (s.normalPhase==2||s.normalPhase==3))s.normalPhase=0;
    }
    switch(s.normalPhase) {
    case 0: {
        s.index=static_cast<std::uint8_t>(pick(5));
        if(s.index>=5)return;
        auto target=read(0x060B080C+12*s.index);
        if(form==0)for(auto& v:target)v=formationMultiply(0x2666,v);
        s.curve.begin(local,target,150);s.movementTimer=0;++s.normalPhase;break;
    }
    case 1: case 3:
        if(s.curve.step(cos)){s.movementTimer=0;--s.normalPhase;}
        local=s.curve.current;break;
    case 2:
        s.index=4;s.curve.begin(local,read(0x060B080C+12*4),30);
        s.movementTimer=0;++s.specialPhase;break;
    default:break;
    }
}
}
