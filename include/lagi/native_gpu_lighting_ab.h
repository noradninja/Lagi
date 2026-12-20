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
} // namespace lagi::gpu_light
