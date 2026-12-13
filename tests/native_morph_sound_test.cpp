#include "lagi/native_morph_sound.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>
using namespace lagi;
using P=MorphSoundPacket;
int main()
{
    for(int x=-2048;x<=2048;++x){
        const auto p=morph_sound_parameters(x,0);
        assert((p[0]==P{9,6,0x80,0,64} && p[1]==P{9,6,0x81,0,64}));
        assert(p[2].p4==120+(x<0?20*x/2048:0));
        assert(p[3].p4==120-(x>0?20*x/2048:0));
    }
    for(int y=-2048;y<=2048;++y){
        const auto p=morph_sound_parameters(0,y);
        assert(p[0].p4==64+50*y/2048 && p[1].p4==p[0].p4);
        assert((p[2]==P{9,3,0x80,7,120} && p[3]==P{9,3,0x81,7,120}));
    }
    assert(morph_sound_parameters(std::numeric_limits<int>::min(),std::numeric_limits<int>::max())==morph_sound_parameters(-2048,2048));
    MorphSoundTransaction tx;
    std::vector<P> packets;
    auto emit=[&](P p){packets.push_back(p);};
    const MorphSoundVolumes volume{{-1,12,34,56,78,99,127,128}};
    assert(!tx.begin(0,volume,emit));
    assert(tx.begin(17,volume,emit));
    assert(tx.owner()==17 && tx.phase()==MorphSoundTransaction::Phase::Primed);
    assert(packets.size()==9 && (packets.front()==P{5,4,127,0,0}) && (packets.back()==P{1,4,1,16,0}));
    unsigned idx=1;
    for(unsigned i=0;i<8;++i)if(i!=4)assert((packets[idx++]==P{5,static_cast<std::uint8_t>(i),100,2,0}));
    assert(!tx.begin(18,volume,emit) && !tx.trigger(18,0,0,emit) && !tx.update(17,0,0,emit));
    packets.clear();
    assert(tx.trigger(17,-2048,2048,emit));
    assert(packets.size()==6 && (packets[0]==P{9,6,0x80,0,114}) && (packets[2]==P{9,3,0x80,7,100}));
    assert((packets[4]==P{9,1,0x80,57,127} && packets[5]==P{9,1,0x81,57,127}));
    assert(!tx.trigger(17,0,0,emit));
    packets.clear();
    assert(tx.update(17,2048,-2048,emit));
    assert(packets.size()==4 && (packets[1]==P{9,6,0x81,0,14}) && (packets[3]==P{9,3,0x81,7,100}));
    assert(!tx.restore(17,emit) && !tx.release(18,emit));
    packets.clear();
    assert(tx.release(17,emit) && !tx.release(17,emit) && !tx.update(17,0,0,emit));
    assert(packets.size()==2 && (packets[0]==P{9,0,0x80,57,127}) && (packets[1]==P{9,0,0x81,57,127}));
    packets.clear();
    assert(tx.restore(17,emit) && !tx.restore(17,emit) && tx.owner()==0);
    assert(packets.size()==8);
    for(unsigned i=0;i<8;++i)assert((packets[i]==P{5,static_cast<std::uint8_t>(i),static_cast<std::uint8_t>(volume[i]<0?127:volume[i]),2,0}));
    assert(tx.begin(18,volume,emit));
    packets.clear();
    assert(!tx.release(17,emit) && tx.abort(emit) && packets.size()==10 && !tx.abort(emit));
    assert(tx.begin(19,volume,emit) && tx.trigger(19,0,0,emit));
    assert(tx.release(19,emit));
    packets.clear();
    assert(tx.abort(emit) && packets.size()==8); // released already: no duplicate note-off
    puts("PASS morph protocol: complete axes, packet order, owner, release and eight-volume restore");
}
