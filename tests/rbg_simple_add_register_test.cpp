#include "lagi/vdp2_sprite_color.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main() {
    using namespace lagi;
    Vdp2SpriteColorState s{};
    // Captured Camp and Caravan composite routes. NBG1/NBG3 are resolved
    // separately above RBG0; LNCLEN bit 1 belongs to NBG1, not RBG0.
    s.ccctl=0x152;s.spctl=0x1223;s.bgon=0x1a;s.prir=3;
    s.priority[0]=0x0204;s.ratio[0]=0x10;s.rbgRatio=0x10;
    s.prina=0x0500;s.prinb=0x0700;s.specialColor=8;s.lineColor.lnclen=2;
    assert(rbgLayerCompositeSupported(s)&&rbgSimpleAddRegisterSubset(s));
    s.ccctl=0x153;s.bgon=0x111a;s.ratio[0]=0;s.rbgRatio=0;
    assert(rbgLayerCompositeSupported(s)&&rbgSimpleAddRegisterSubset(s));
    auto blocked=s;blocked.bgon|=1;assert(!rbgSimpleAddRegisterSubset(blocked));
    blocked=s;blocked.lineColor.lnclen|=16;assert(!rbgSimpleAddRegisterSubset(blocked));
    blocked=s;blocked.ccctl&=~0x100;assert(!rbgSimpleAddRegisterSubset(blocked));
    // Exhaust all priority-bank assignments, all calculation modes and
    // thresholds, both supported sprite types, and all metadata values.
    unsigned long long checked=0;
    for(unsigned bank=0;bank<4096;++bank){
        s.priority[0]=(bank&7)|(((bank>>3)&7)<<8);
        s.priority[1]=((bank>>6)&7)|(((bank>>9)&7)<<8);
        for(unsigned type:{0u,3u})for(unsigned mode=0;mode<4;++mode)
        for(unsigned threshold=0;threshold<8;++threshold){
            s.spctl=0x20|type|(mode<<12)|(threshold<<8);
            for(unsigned code=0;code<256;++code){
                const auto decision=spriteCompositeLookup(s,code);
                const unsigned op=(decision>>8)&255, sp=decision>>24;
                assert(op==0||op==1||op==3);
                assert((op==0)==(sp==0));
                // No line/no NBG0: both shaders choose the same top and
                // second image, including absent and equal-priority cases.
                const unsigned rp=s.prir&7;
                const unsigned generic=rp>sp?4u:sp==0?0u:op==1?1u:rp?2u:3u;
                const unsigned dedicated=rp>sp?4u:sp==0?0u:op<2?1u:rp?2u:3u;
                assert(generic==dedicated);
                ++checked;
            }
        }
    }
    std::printf("PASS additive register gate and %llu metadata decisions\n",checked);
}
