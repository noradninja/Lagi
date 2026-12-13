#include "lagi/menu_backing_cache.h"
#include <cassert>
#include <cstdio>

int main() {
    static lagi::MenuBackingCache cache;
    static std::array<std::uint8_t,lagi::MenuBackingCache::vramBytes> vram{};
    static std::array<std::uint8_t,4096> cram{};
    auto* palette=cram.data()+0xC00;
    const lagi::MenuBackingCache::Key key{0,0,0,0};
    assert(!cache.matches(key,vram.data(),palette));
    cache.begin();
    cache.read(0x71800,2);cache.read(0x71000,2);
    cache.read(1022,4);cache.read(1022,4);
    cache.read(vram.size()-1,4);cache.read(vram.size(),4);
    assert(cache.blocks()==5);
    cache.seal(key,vram.data(),palette);
    assert(cache.matches(key,vram.data(),palette));
    vram[0x6000]=1;cram[0xE00]=1; // text outside backing dependencies
    assert(cache.matches(key,vram.data(),palette));
    for(auto offset:{0x71800u,0x71000u,1022u,1024u,0x7FFFFu}) {
        vram[offset]^=1;assert(!cache.matches(key,vram.data(),palette));
        vram[offset]^=1;assert(cache.matches(key,vram.data(),palette));
    }
    palette[511]=1;assert(!cache.matches(key,vram.data(),palette));palette[511]=0;
    for(unsigned i=0;i<4;++i){auto changed=key;changed[i]=1;assert(!cache.matches(changed,vram.data(),palette));}
    // A changed map selects a different character; rebuild the read set.
    vram[0x71800]=1;cache.begin();cache.read(0x71800,2);cache.read(0x20000,4);
    cache.seal(key,vram.data(),palette);
    vram[1022]=3;assert(cache.matches(key,vram.data(),palette));
    vram[0x20000]=3;assert(!cache.matches(key,vram.data(),palette));
    cache.invalidate();assert(!cache.matches(key,vram.data(),palette));
    // All blocks, including last byte, without overflowing the list.
    cache.begin();cache.read(0,vram.size());assert(cache.blocks()==cache.blockCount);
    cache.seal(key,vram.data(),palette);assert(cache.matches(key,vram.data(),palette));
    vram.back()^=1;assert(!cache.matches(key,vram.data(),palette));
    std::puts("PASS exact menu backing dependencies, scroll, palette, remapping, bounds and invalidation");
}
