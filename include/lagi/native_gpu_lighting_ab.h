#pragma once
#include "lagi/native_gpu_lighting.h"
#include <cstring>

namespace lagi::gpu_light {
// Slot numbers and the captured view/light words are immutable only
// during one gather. Cache the transformed delta, never a shaded normal.
template<unsigned N=4096>
class DeltaCache {
    static_assert(N && !(N&(N-1)));
    struct Entry {
        std::uint32_t epoch=0,slot=0,bits[3]{};
        float delta[3]{};
    };
    Entry table[N]{};
    std::uint32_t epoch=0;
public:
    unsigned hits=0,misses=0;
    void begin(){
        if(!++epoch){
            for(auto& e:table)e.epoch=0;
            epoch=1;
        }
        hits=misses=0;
    }
    template<class State,class Authored>
    bool prepare(Corner& c,unsigned slot,const State& l,const Authored& src,
        unsigned mode,const std::int16_t* row,const float xyz[3]){
        std::uint32_t bits[3];
        std::memcpy(bits,xyz,sizeof(bits));
        std::uint32_t hash=slot*0x9e3779b9u;
        for(auto b:bits)hash=(hash^b)*0x85ebca6bu;
        hash^=hash>>16;hash*=0x7feb352du;hash^=hash>>15;
        auto& e=table[hash&(N-1)];
        if(epoch && e.epoch==epoch && e.slot==slot && !std::memcmp(bits,e.bits,sizeof(bits))){
            ++hits;
            std::memcpy(c.delta,e.delta,sizeof(e.delta));
            prepareMaterial(c,src,mode,row);
            return true;
        }
        ++misses;
        if(!prepareCorner(c,l,src,mode,row,xyz))return false;
        e.epoch=epoch;e.slot=slot;
        std::memcpy(e.bits,bits,sizeof(bits));
        std::memcpy(e.delta,c.delta,sizeof(e.delta));
        return true;
    }
};
// One reference check, then 20 balanced quartets. A skipped render,
// menu, scene change or missing publication cannot bridge a quartet.
struct Schedule {
    enum Path { Off, Check, CPU, GPU };
    static constexpr unsigned interval=81;
    std::uint64_t publication=0;
    unsigned scene=0,phase=0;
    bool complete=false,locked=false;
    Path path=Off;
    unsigned group()const{return phase?(phase-1)/4:0;}
    unsigned step()const{return phase?(phase-1)%4:0;}
    bool reversed()const{return (group()&1)!=0;}
    Path begin(std::uint64_t pub,unsigned mode,bool eligible){
        if(!complete || !eligible || mode!=scene || pub!=publication+1)phase=0;
        complete=false;scene=mode;publication=pub;
        if(!eligible || locked)return path=Off;
        if(!phase)return path=Check;
        const bool middle=step()==1 || step()==2;
        return path=(middle!=reversed()?GPU:CPU);
    }
    void end(bool success){
        complete=success && path!=Off && !locked;
        phase=complete?(phase+1)%interval:0;
    }
};

// Each group starts at a multiple of four, never straddles a row,
// and is read only after its scene retired. Fully overwrite every channel.
struct Decoder {
    float table[32];
    Decoder(){for(int k=0;k<32;++k)table[k]=shade(k);}
    template<class Quad>
    bool read(const volatile std::uint32_t* pixels,unsigned first,Quad& out)const{
        const auto* row=pixels+offset(first);
        const std::uint32_t p[4]={row[0],row[2],row[4],row[6]};
        if(!covered(p[0]&p[1]&p[2]&p[3]))return false;
        for(unsigned c=0;c<4;++c)for(unsigned k=0;k<3;++k)
            out.corner[c][k]=table[unpack(p[c],k)];
        return true;
    }
};
} // namespace lagi::gpu_light
