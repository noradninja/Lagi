#include "lagi/e021_palette_sequence.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    constexpr unsigned base=0x06054000;
    constexpr std::array<unsigned,5> descriptors{0x6061974,0x6061a00,0x6061a8c,0x6061b18,0x6061ba4};
    constexpr std::array<unsigned,5> destinations{0,0,0x20,0x40,0x60},delays{2,2,1,3,3},sources{0x6060f94,0x6060db4,0x6061174,0x6061714,0x6061534};
    constexpr std::array<bool,5> oneShot{true,false,false,true,true};
    unsigned tested=0;
    for(unsigned i=0;i<5;++i){
        E021PaletteSequence p;auto decode=[&]{return decodeE021PaletteSequence({bytes.data(),bytes.size(),base},descriptors[i],p);};assert(decode());
        assert(p.destination==destinations[i]&&p.length==0x20&&p.oneShot==oneShot[i]&&p.frames.size()==15);
        for(unsigned j=0;j<15;++j)assert(p.frames[j].source==sources[i]+j*32&&p.frames[j].delay==delays[i]);
        // Original table advances on a negative countdown, retaining delay+1
        // updates between frames. Compare batched half-position changes with
        // an independently calculated frame-index sequence.
        for(unsigned stride=1;stride<=16;++stride){
            E021PaletteSequenceState state;assert(state.start(200));std::vector<unsigned> writes;unsigned tick=0;
            auto copy=[&](unsigned src,unsigned dst,unsigned len){assert(dst==p.destination&&len==0x20);writes.push_back(src);};
            auto verify=[&]{const auto count=(tick+delays[i])/(delays[i]+1);assert(writes.size()==(oneShot[i]?std::min(count,15u):count));for(unsigned k=0;k<writes.size();++k)assert(writes[k]==sources[i]+(k%15)*32);assert(state.finished==(oneShot[i]&&tick>=15*(delays[i]+1)+1));};
            unsigned half=200;
            assert(state.update(p,false,half,copy));++tick;verify();
            assert(state.update(p,false,half,copy));verify(); // no playback progress
            while(half){unsigned n=std::min(half,stride);half-=n;tick+=n;assert(state.update(p,false,half,copy));verify();}
            for(unsigned j=0;j<20;++j){++tick;assert(state.update(p,true,0,copy));verify();}
            ++tested;
        }
        auto invalid=[&](unsigned a,std::uint8_t v){auto& b=bytes.at(a-base);auto old=b;b=v;assert(!decode());assert(p.frames.size()==15);b=old;};
        invalid(descriptors[i]+8,0x80);invalid(descriptors[i],0xff);invalid(descriptors[i]+4,0xff);
        const auto table=E021Bytes{bytes.data(),bytes.size(),base}.longword(descriptors[i]+4);
        invalid(table,0xff);invalid(table+15*8,6);
    }
    assert(tested==80);
    E021PaletteSequence p;assert(decodeE021PaletteSequence({bytes.data(),bytes.size(),base},descriptors[0],p));
    E021PaletteSequenceState s;assert(!s.start(-1)&&!s.start(INT32_MAX)&&s.start(3));unsigned calls=0;auto copy=[&](auto,auto,auto){++calls;};
    assert(!s.update(p,false,-1,copy)&&!s.update(p,false,5,copy)&&!calls&&s.remaining==4);
}
