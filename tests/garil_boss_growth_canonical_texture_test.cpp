#include "lagi/garil_boss_growth_canonical_texture.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace lagi;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const std::string& name){std::ifstream f(name,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(f),{});}
int main(int argc,char** argv){
    assert(argc==2);const std::string dir=std::string(argv[1])+"/";
    std::vector<Bytes> textures;
    for(unsigned l=1;l<=5;++l){textures.push_back(read(dir+"DRAGON"+std::to_string(l)+".CGB"));assert(!textures.back().empty());}
    for(const auto& old: textures)for(const auto& next:textures){
        constexpr auto start=bossGrowthCanonicalTextureOffset,capacity=bossGrowthCanonicalTextureCapacity;
        Bytes vram(0x18800,0xa5);std::copy(old.begin(),old.end(),vram.begin()+start);
        const auto before=vram;auto expected=before;std::copy(next.begin(),next.end(),expected.begin()+start);
        unsigned calls=0;
        auto invalidate=[&](std::size_t offset,std::size_t size){assert(offset==start&&size==next.size());++calls;};
        {
            BossGrowthCanonicalTextureTransaction tx(invalidate);
            assert(!tx.apply(nullptr,capacity,next));assert(!tx.apply(vram.data()+start,capacity-1,next));
            assert(!tx.apply(vram.data()+start,capacity,{}));assert(!tx.apply(vram.data()+start,capacity,Bytes(capacity+1)));
            assert(vram==before&&!calls);
            assert(tx.apply(vram.data()+start,capacity,next));assert(!tx.apply(vram.data()+start,capacity,next));
            assert(vram==expected&&calls==1);
        }
        assert(vram==before&&calls==2);
        {
            BossGrowthCanonicalTextureTransaction tx(invalidate);assert(tx.apply(vram.data()+start,capacity,next));
            assert(tx.commit());assert(!tx.commit());tx.rollback();assert(!tx.apply(vram.data()+start,capacity,next));
        }
        assert(vram==expected&&calls==3);
    }
}
