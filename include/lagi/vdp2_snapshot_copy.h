#pragma once
#include "vdp2_dirty_audit.h"
#include <cstring>
namespace lagi::vdp2_snapshot {
// Producer-owned debt, independent of the physical published generation
// arrays. A block changed in the shadow invalidates both destinations;
// copying one destination cannot clear another destination's debt.
struct CopyDebt {
    vdp2_dirty::Mask stale[2]{};
    CopyDebt(){stale[0].all();stale[1].all();}
    void changed(unsigned block){stale[0].set(block);stale[1].set(block);}
    void invalidate(unsigned bank){stale[bank].all();}
    bool needs(unsigned bank,unsigned block)const{return stale[bank].has(block);}
    void completed(unsigned bank){stale[bank].clear();}
};
inline unsigned copyMarked(unsigned char* destination,const unsigned char* source,
    const vdp2_dirty::Mask& mask,unsigned first,unsigned count){
    unsigned copied=0;
    for(unsigned i=0;i<count;){
        if(!mask.has(first+i)){++i;continue;}
        const unsigned start=i++;
        while(i<count && mask.has(first+i))++i;
        const auto bytes=(i-start)*vdp2_dirty::blockBytes;
        std::memcpy(destination+start*vdp2_dirty::blockBytes,
            source+start*vdp2_dirty::blockBytes,bytes);
        copied+=i-start;
    }
    return copied;
}
// Diagnostic reference comparison. Repair before publication, and let the
// caller latch full copies for the rest of the process.
inline bool repairMismatch(unsigned char* destination,const unsigned char* source,std::size_t bytes){
    if(std::memcmp(destination,source,bytes)==0)return false;
    std::memcpy(destination,source,bytes);return true;
}
inline void merge(vdp2_dirty::Mask& a,const vdp2_dirty::Mask& b){
    for(unsigned i=0;i<3;++i)a.words[i]|=b.words[i];
}
}
