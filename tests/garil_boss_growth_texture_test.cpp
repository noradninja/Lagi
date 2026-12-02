#include "lagi/garil_boss_growth_texture.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace lagi;
static std::vector<std::uint8_t> load(const std::string& path) {
    std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
struct Node {Node* m_0{};unsigned m6_size{};};
struct Allocator {Node m8_freeHead;Node* m4_nextNode{};};
int main(int argc,char** argv) {
    assert(argc==4);const auto common=load(argv[1]),main=load(argv[2]);const std::string dir=argv[3];
    auto w=[](const auto& b,unsigned i){return unsigned(b.at(i))*256+b.at(i+1);};
    auto l=[&](unsigned i){return w(common,i)*65536u+w(common,i+2);};
    auto op=[&](unsigned a){return w(main,a-0x06006000);};
    assert(op(0x0600b7e6)==0x85d7 && op(0x0600b7f2)==0x4408 && op(0x0600b7f6)==0x4400);
    assert(op(0x0600b808)==0x4508 && op(0x0600b80a)==0x4500 && op(0x0600b80c)==0x6246 && op(0x0600b810)==0x2622 && op(0x0600b814)==0x7604);
    const unsigned expected[]={0,2400,2464,2496,2464};
    for(unsigned level=0;level<5;++level) {
        auto source=load(dir+"/DRAGON"+std::to_string(level)+".CGB");
        auto live=source;for(auto& byte:live)byte^=0x5a;
        const auto row=0x65e8+0x5c*level,count=l(row),offset=w(common,row+14);
        BossGrowthPaletteRange range;
        assert(bossGrowthPaletteRange(count,offset,source.size(),live.size(),range));
        assert(range.bytes==expected[level]);
        std::vector<std::uint8_t> output;
        assert(prepareBossGrowthTexture(source,live.data(),live.size(),count,offset,output));
        assert(output.size()==source.size());
        for(std::size_t i=0;i<output.size();++i)assert(output[i]==(i>=range.offset && i<range.offset+range.bytes?live[i]:source[i]));
        assert(!prepareBossGrowthTexture(source,live.data(),live.size(),count,offset,output));
        output.clear();
        if(count){assert(!prepareBossGrowthTexture(source,live.data(),range.offset+range.bytes-1,count,offset,output));assert(output.empty());}
    }
    std::vector<std::uint8_t> large(bossGrowthTextureCapacity+1),output;
    assert(!prepareBossGrowthTexture(large,nullptr,0,0,0,output));
    BossGrowthPaletteRange range;assert(!bossGrowthPaletteRange(0xffffffff,0,large.size(),large.size(),range));
    Allocator a;Node first,spare;
    assert(!bossGrowthTextureCanAllocate<Allocator>(nullptr));assert(!bossGrowthTextureCanAllocate(&a));
    a.m8_freeHead.m_0=&first;first.m6_size=0x7ff;assert(!bossGrowthTextureCanAllocate(&a));
    first.m6_size=0x800;assert(bossGrowthTextureCanAllocate(&a));
    first.m6_size=0x801;assert(!bossGrowthTextureCanAllocate(&a));a.m4_nextNode=&spare;assert(bossGrowthTextureCanAllocate(&a));
}
