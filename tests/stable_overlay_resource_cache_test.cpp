#include "lagi/stable_overlay_resource_cache.h"
#include <cassert>
#include <cstdint>
#include <type_traits>
#include <vector>

struct Image { unsigned tag; };
using Frames = std::vector<unsigned>;
using Cache = lagi::StableOverlayResourceCache<Image,Frames>;

int main() {
    static_assert(!std::is_copy_constructible_v<Cache>);
    static_assert(!std::is_move_constructible_v<Cache>);
    Cache cache;
    Image a{1}, b{2};
    unsigned loads=0;
    constexpr std::uint32_t first=0x1000;
    auto load=[&](unsigned v) { ++loads; return Frames{v,v+1}; };
    const Frames* retained=&cache.get(&a,first,[&]{return load(10);});
    const auto* payload=retained->data();
    assert(loads==1);
    const Frames* other=&cache.get(&b,first,[&]{return load(50);});
    assert(other!=retained && other->front()==50 && loads==2);
    for(std::uint32_t i=1;i<=4096;++i) {
        (void)cache.get(&a,first+i*28,[&]{return load(i);});
        (void)cache.get(&b,first+i*28,[&]{return load(i+10000);});
    }
    assert(loads==8194);
    assert(retained==&cache.get(&a,first,[&]{return load(99);}));
    assert(other==&cache.get(&b,first,[&]{return load(99);}));
    assert(retained->data()==payload && *retained==Frames({10,11}));
    assert(*other==Frames({50,51}) && loads==8194);
}
