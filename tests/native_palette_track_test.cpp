#include "lagi/native_palette_track.h"
#include <cassert>
#include <cstdio>
#include <array>
int main(){
    std::array<std::uint8_t,2048> data{};
    auto w16=[&](unsigned a,unsigned v){data[a]=v>>8;data[a+1]=v;};
    auto w32=[&](unsigned a,unsigned v){w16(a,v>>16);w16(a+2,v);};
    auto r16=[&](unsigned a){return std::uint16_t(data[a]*256u+data[a+1]);};
    auto r32=[&](unsigned a){return (std::uint32_t(r16(a))<<16)|r16(a+2);};
    auto r8=[&](unsigned a){return data[a];};
    auto valid=[&](unsigned a,unsigned n){return a<=data.size() && n<=data.size()-a;};
    auto parse=[&](lagi::NativePaletteTrack& t){return lagi::read_native_palette_track(16,r16,r32,r8,valid,t);};
    w16(16,64);w32(20,32);data[24]=1;
    w32(32,512);w16(36,20);w32(40,544);w16(44,2);
    lagi::NativePaletteTrack t;assert(parse(t));
    assert(t.offset==0x800 && t.bytes==32 && t.stopAtEnd && t.frames.size()==2);
    std::vector<unsigned> copies;
    auto emit=[&](unsigned a,unsigned offset,unsigned bytes){assert(offset==t.offset && bytes==t.bytes);copies.push_back(a);};
    lagi::NativePaletteClock clock;clock.start(100);
    assert(clock.ticks(false,100)==1 && clock.ticks(false,100)==0);
    assert(clock.ticks(false,97)==3 && clock.ticks(false,100)==0);
    assert(clock.ticks(true,0)==1);
    lagi::NativePaletteCursor c;
    assert(!c.advance(0,t,emit) && copies.empty());
    assert(!c.advance(1,t,emit) && copies==std::vector<unsigned>{512});
    assert(!c.advance(19,t,emit) && copies.size()==1);
    assert(!c.advance(1,t,emit) && copies.size()==2 && copies.back()==544);
    assert(!c.advance(1,t,emit));assert(c.advance(1,t,emit) && copies.size()==2);
    assert(c.advance(10,t,emit) && copies.size()==2);
    data[24]=2;w16(16,3);w16(36,0);w16(44,1);
    assert(parse(t) && t.offset==0x600 && t.bytes==512 && !t.stopAtEnd);
    lagi::NativePaletteCursor loop;copies.clear();
    assert(!loop.advance(5,t,emit));assert((copies==std::vector<unsigned>{512,544,512,544,512}));
    w16(16,8);assert(!parse(t));w16(16,3);w32(40,2000);assert(!parse(t));
    w32(40,544);w32(20,2044);assert(!parse(t));w32(20,48);assert(!parse(t));
    puts("PASS native palette track parsing, CRAM ranges, EPK timing, one-shot and loop");
}
