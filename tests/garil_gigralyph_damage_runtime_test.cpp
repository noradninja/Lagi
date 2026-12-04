#include "lagi/garil_gigralyph_damage_runtime.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==3);
    auto load=[](const char* path){std::ifstream f(path,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};
    const auto p=load(argv[1]),c=load(argv[2]);
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(l(0x0605c778)==0x10000000 && l(0x0605c77c)==0x80000000);
    assert(l(0x0605c790)==0x80000 && l(0x0605c794)==0xfff7ffff && l(0x0605c798)==0xfffdffff);
    assert(w(0x0605c762)==0xe305 && w(0x0605c774)==150 && w(0x0605c7e6)==0xe20a);
    assert(l(0x0605a150)==0x18000 && l(0x0605a154)==0x20000 && l(0x0605a2d0)==0x40000 && w(0x0605a2c4)==0x290);
    assert(w(0x0605c918)==0x414 && w(0x0605c91a)==0xec && w(0x0605c91c)==0xee);
    assert(w(0x0605c908)==0x3323 && w(0x0605cb58)==0x4315 && w(0x0605ccfe)==0x4021);
    const unsigned bases[]={l(0x0605cbe8),l(0x0605cd44),l(0x0605cd48),l(0x0605cd4c)};
    const unsigned loads[]={0x0605cb96,0x0605cbf4,0x0605cc32,0x0605cc6c};
    const int initialHP[]={1000,2500,2500,3500};
    // Decode the opcode itself, never the archived disassembler's raw
    // displacement text. The adjacent halfword is NOT the HP threshold.
    auto decodedWordEA=[&](unsigned load,unsigned literal) {
        const auto op=w(load);
        assert((op&0xff00)==0x8500);
        return l(literal)+2*(op&15);
    };
    auto cw=[&](unsigned address){const auto i=address-0x00200000;return lagi::gigralyphSignedWord(unsigned(c.at(i))*256+c.at(i+1));};
    const unsigned seeds[][3]={{0x060540fc,0x0605418c,1},{0x060543ba,0x0605442c,1},
        {0x0605454c,0x06054570,2},{0x06054754,0x06054828,4},
        {0x06054b1c,0x06054b80,4},{0x06058ec4,0x06058ef0,0}};
    for(const auto& seed:seeds)assert(decodedWordEA(seed[0],seed[1])==lagi::gigralyphHpWordEA(seed[2]));
    assert(cw(lagi::gigralyphHpWordEA(0))==800);
    assert(decodedWordEA(0x0605ccfc,0x0605cd4c)==lagi::gigralyphThresholdEA(4));
    using namespace lagi;
    for(unsigned form=1;form<=4;++form) {
        const auto ea=gigralyphThresholdEA(form);
        assert((w(loads[form-1])&0xff00)==0x8500);
        assert(ea==bases[form-1]+2*(w(loads[form-1])&15));
        assert(cw(ea)==initialHP[form-1]);
        for(int total=0;total<=initialHP[form-1]+1;++total) {
            auto native=gigralyphPendingDamage({1,static_cast<std::int16_t>(total),0},0,true,form,cw(ea));
            assert(native.display&&native.signal==(total>=initialHP[form-1]?form:0));
            assert(native.finishMeter==(total>=initialHP[form-1]));
            assert(native.setFB7==(form==4&&total>=initialHP[form-1]/2));
        }
        // Runtime thresholds may change; exercise a nonzero threshold
        // independently of the initial COMMON HP and raw threshold values.
        GigralyphDamageState d{1,599,1000};
        auto event=gigralyphPendingDamage(d,0,true,form,600);
        assert(event.display && !event.signal && event.setFB7==(form==4));
        d.cumulative=600;event=gigralyphPendingDamage(d,0,true,form,600);
        assert(event.signal==form && event.finishMeter && event.deathSetup==(form==4));
        assert(event.retireAuxMeter==(form==2||form==3));
        assert(!gigralyphPendingDamage(d,0,false,form,600).display);
        assert(!gigralyphPendingDamage(d,0x10000000,true,form,600).display);
        d.pending=0;assert(!gigralyphPendingDamage(d,0,true,form,600).display);
    }
    GigralyphDamageState state{0,0,1000};
    accountGigralyphHit(state,200);assert(state.hp==800 && state.pending==200 && state.cumulative==200);
    accountGigralyphHit(state,900);assert(state.hp==0 && state.pending==1100 && state.cumulative==1100);
    state.pending=32760;state.cumulative=32760;accountGigralyphHit(state,20);assert(state.pending==-32756 && state.cumulative==-32756);
    assert(gigralyphAcceptHit(0,0x80000) && !gigralyphAcceptHit(0x80000000,0x80000));
    assert(!gigralyphAcceptHit(0x10000000,0x80000) && !gigralyphAcceptHit(0,0x20000));
    auto r=gigralyphHitReaction(1);assert(r.strong && r.flash && r.particle && r.reactionTimer==5 && r.holdTimer==150);
    r=gigralyphHitReaction(2);assert(!r.strong && r.flash && r.particle && r.reactionTimer==10);
    r=gigralyphHitReaction(3);assert(!r.flash && r.particle);assert(!gigralyphHitReaction(0).particle);
    GigralyphVec v{0,0,0};const GigralyphVec i{0x10000,-0x10000,0x8000};
    applyGigralyphHitImpulse(v,i,1);assert((v==GigralyphVec{0x18000,-0x18000,0xc000}));
    applyGigralyphHitImpulse(v,i,2);assert((v==GigralyphVec{0x38000,-0x38000,0x1c000}));
    applyGigralyphHitImpulse(v,i,3);assert((v==GigralyphVec{0x78000,-0x78000,0x3c000}));
    applyGigralyphHitImpulse(v,i,0);assert((v==GigralyphVec{0x78000,-0x78000,0x3c000}));
    state={1,299,0};assert(!gigralyphPendingDamage(state,0,true,4,600).setFB7);
    state.cumulative=300;assert(gigralyphPendingDamage(state,0,true,4,600).setFB7);
    state.cumulative=-2;assert(gigralyphPendingDamage(state,0,true,4,-3).setFB7);
    assert(!gigralyphPendingDamage(state,0,true,0,0).signal);
}
