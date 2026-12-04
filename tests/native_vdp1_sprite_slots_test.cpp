#include "lagi/native_vdp1_sprite_slots.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

// Model the actual shared counter and independent vertex arrays used by
// drawPublishedVdp1Ui. No SGX or shader assumptions in this host fixture.
enum Kind {Textured,Solid,Polyline,Gouraud};
struct Pool {
    unsigned next=0;
    std::vector<unsigned> texture=std::vector<unsigned>(4u*lagi::kNativeVdp1SpriteSlots,0);
    std::vector<unsigned> color=std::vector<unsigned>(4u*lagi::kNativeVdp1SpriteSlots,0);
    std::vector<unsigned> gouraud=std::vector<unsigned>(4u*lagi::kNativeVdp1SpriteSlots,0);
    bool draw(Kind kind,unsigned id) {
        unsigned slot=~0u;
        if(!lagi::reserveNativeVdp1SpriteSlot(next,slot)) {
            assert(slot==~0u);return false;
        }
        auto& vertices=kind==Textured?texture:kind==Gouraud?gouraud:color;
        for(unsigned i=0;i<4;++i){assert(vertices.at(4u*slot+i)==0);vertices[4u*slot+i]=id;}
        return true;
    }
    void expect(Kind kind,unsigned slot,unsigned id) const {
        const auto& vertices=kind==Textured?texture:kind==Gouraud?gouraud:color;
        for(unsigned i=0;i<4;++i)assert(vertices.at(4u*slot+i)==id);
    }
};
int main() {
    // Observed log: 128 draws, all world-tagged, 252 textured skips.
    // Construct a 380-command stress sequence, not a reconstruction of
    // the unknown exact per-command composition of that hardware frame.
    Pool p;assert(p.draw(Solid,1));
    for(unsigned i=1;i<350;++i)assert(p.draw(i%2?Textured:Gouraud,i+1));
    for(unsigned i=350;i<380;++i)assert(p.draw(i%3==0?Solid:i%3==1?Textured:Gouraud,i+1));
    assert(p.next==380);
    for(unsigned i=350;i<380;++i)p.expect(i%3==0?Solid:i%3==1?Textured:Gouraud,i,i+1);
    p.expect(Solid,0,1);p.expect(Textured,1,2);
    // Fill both upstream context capacities. One extra primitive must
    // not write a vertex or consume a slot. Verify all earlier slices.
    for(unsigned i=380;i<lagi::kNativeVdp1SpriteSlots;++i)assert(p.draw(static_cast<Kind>(i%4),i+1));
    for(unsigned i=380;i<lagi::kNativeVdp1SpriteSlots;++i)p.expect(static_cast<Kind>(i%4),i,i+1);
    for(unsigned i=0;i<4;++i)assert(!p.draw(static_cast<Kind>(i),99999));
    assert(p.next==2048);
    // A new frame starts at slot zero after the previous GPU work ends.
    unsigned next=0,slot=999;assert(lagi::reserveNativeVdp1SpriteSlot(next,slot)&&slot==0&&next==1);
    std::puts("PASS: 380-command HUD starvation regression, 2048 immutable slots, primitive paths and overflow");
}
