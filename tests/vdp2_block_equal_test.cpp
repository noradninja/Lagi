#include "lagi/vdp2_block_equal.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
using lagi::vdp2BlockEqual;
int main() {
    std::mt19937 rng(0x56445032u);
    std::vector<unsigned char> a(4096+32),b(a.size());
    for(auto& v:a)v=static_cast<unsigned char>(rng());
    b=a;assert(vdp2BlockEqual(a.data(),b.data(),4096));
    for(unsigned offset=0;offset<16;++offset)
        for(unsigned i=0;i<4096;++i) {
            b[offset+i]^=static_cast<unsigned char>(1u<<(i%8));
            assert(!vdp2BlockEqual(a.data()+offset,b.data()+offset,4096));
            b[offset+i]^=static_cast<unsigned char>(1u<<(i%8));
        }
    for(unsigned n=0;n<20000;++n) {
        const unsigned length=rng()%4097,oa=rng()%16,ob=rng()%16;
        std::copy_n(a.data()+oa,length,b.data()+ob);
        if(length && (n&1))b[ob+rng()%length]^=1;
        assert(vdp2BlockEqual(a.data()+oa,b.data()+ob,length)==
            (std::memcmp(a.data()+oa,b.data()+ob,length)==0));
    }
    // Model the real two staging buffers plus producer-only shadow.
    // Compare unchanged/change decisions, generation words and published
    // bytes against the original memcmp pipeline; consumer never writes.
    constexpr unsigned block=4096,count=129,bytes=block*count;
    struct Snapshot {
        std::vector<unsigned char> banks[2]={std::vector<unsigned char>(bytes),std::vector<unsigned char>(bytes)};
        std::vector<unsigned char> shadow=std::vector<unsigned char>(bytes);
        std::array<std::uint32_t,count> gens{},bankGen[2]{};
        unsigned pending=0,published=1;bool initialized=false,dirty=false;
        void stage(const std::vector<unsigned char>& source,bool exact) {
            banks[pending]=source;
            for(unsigned i=0;i<count;++i) {
                const auto off=i*block;
                const bool equal=exact?vdp2BlockEqual(shadow.data()+off,banks[pending].data()+off,block):
                    std::memcmp(shadow.data()+off,banks[pending].data()+off,block)==0;
                if(!initialized || !equal) {
                    std::copy_n(banks[pending].data()+off,block,shadow.data()+off);
                    if(++gens[i]==0)++gens[i];
                }
                bankGen[pending][i]=gens[i];
            }
            initialized=true;dirty=true;
        }
        void publish(){if(dirty){std::swap(pending,published);dirty=false;}}
    };
    Snapshot old,candidate;std::vector<unsigned char> live(bytes);
    for(unsigned frame=0;frame<240;++frame) {
        if(frame==30){old.gens[0]=candidate.gens[0]=UINT32_MAX;live[0]^=1;}
        for(unsigned j=0;j<frame%5;++j)live[rng()%bytes]^=1;
        const auto publishedBefore=candidate.banks[candidate.published];
        const auto generationsBefore=candidate.bankGen[candidate.published];
        if(frame%11!=0) {old.stage(live,false);candidate.stage(live,true);}
        assert(candidate.banks[candidate.published]==publishedBefore);
        assert(candidate.bankGen[candidate.published]==generationsBefore);
        if(frame%17!=0){old.publish();candidate.publish();}
        assert(old.banks[old.published]==candidate.banks[candidate.published]);
        assert(old.bankGen[old.published]==candidate.bankGen[candidate.published]);
        assert(old.gens==candidate.gens && old.shadow==candidate.shadow);
    }
    std::printf("VDP2 exact comparison PASS backend=%s; 65536 single-byte mutations, 20000 randomized ranges, 240 snapshot frames\n",lagi::vdp2BlockCompareBackend());
}
