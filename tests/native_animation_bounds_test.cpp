#include "lagi/native_animation_bounds.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    using lagi::nativeAnimationBounds;
    std::array<std::uint8_t,96> a{};
    a[3]=4; // entry -> header
    a[5]=1; a[7]=1; a[9]=1; a[15]=12; // one bone, headers relative to animation
    a[17]=1; a[39]=80; // one 16-bit sample, track offset relative to animation
    assert(nativeAnimationBounds(a.data(),a.size(),0));
    a[39]=91; assert(!nativeAnimationBounds(a.data(),a.size(),0));
    a[39]=80; a[15]=90; assert(!nativeAnimationBounds(a.data(),a.size(),0));
    a[15]=12; a[0]=0xff; assert(!nativeAnimationBounds(a.data(),a.size(),0));
    assert(!nativeAnimationBounds(a.data(),3,0));
    assert(!nativeAnimationBounds(nullptr,96,0));
    a[0]=0;a[5]=0;assert(nativeAnimationBounds(a.data(),6,0));
    if(argc==2){
        std::ifstream file(argv[1],std::ios::binary);
        std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(file)),{});
        assert(!b.empty());
        assert(!nativeAnimationBounds(b.data(),b.size(),0x7b78));
        // COMMON3 entries referenced by the authored scripted table, excluding
        // entry zero (shadow model, not animation).
        for(unsigned i=0x5c;i<=0x21c;i+=4)
            assert(nativeAnimationBounds(b.data(),b.size(),i));
    }
    puts("PASS animation parser bounds and COMMON3 scripted-animation entries");
}
