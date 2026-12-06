#pragma once
#include <cstdint>
namespace lagi {
// The admitted stream contains only these default-model packet extents.
// Validate the live header before creating a native actor or allocating VRAM.
inline bool e021ActorPacket(unsigned entity,unsigned total,unsigned split,unsigned hierarchy,unsigned pose){
    if(entity>=15||split<=16||split>=total||(total&3)||(split&3)||hierarchy!=4)return false;
    struct Shape{unsigned model,texture,pose;};
    constexpr Shape shapes[]={{15964,13472,0x88},{15964,13440,0x88},{6208,5408,0x34},{5532,7328,0x2c},{8812,32288,0x38},{1772,2240,0x14},{776,1536,0xc},{8504,832,0xec},{1168,3104,0x24}};
    const unsigned index=entity==0?0:entity==1?1:entity<=4?entity:entity<=11?5:entity-6;
    const auto& s=shapes[index];
    return split-16==s.model&&pose==s.pose&&(total-split==s.texture||(entity==1&&total-split==13472));
}
// Match vdp1Allocate's first-fit split. It dereferences m4_nextNode on a
// split without a null check; reject exhaustion before calling it.
template<class Allocator>bool e021CanAllocateTexture(const Allocator* allocator,unsigned bytes){
    if(!allocator||!bytes||bytes>0x80000)return false;
    const unsigned units=((bytes+31u)&~31u)>>3;
    unsigned visited=0;
    for(auto* node=allocator->m8_freeHead.m_0;node&&visited++<64;node=node->m_0){
        if(node->m6_size>=units){
            const unsigned start=unsigned(node->m4_vdp1Memory)+node->m6_size-units;
            return start<=0xffff&&units<=0x10000u-start&&(node->m6_size==units||allocator->m4_nextNode);
        }
    }
    return false;
}
}
