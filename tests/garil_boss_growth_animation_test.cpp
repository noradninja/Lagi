#include "lagi/garil_boss_growth_animation.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){const auto i=a-0x06054000;return unsigned(b.at(i))*256+b.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(w(0x060a07d0)==0x905d && w(0x060a088e)==0x01c4);
    assert(w(0x060a07d4)==0xc840 && w(0x060a07d6)==0x8d1c && w(0x060a07d8)==0xe502);
    assert(w(0x060a07e4)==0x8902 && w(0x060a07ec)==0xe200);
    assert(w(0x060a07ee)==0x72ff && w(0x060a07f0)==0x3323 && w(0x060a07f2)==0x8b05);
    assert(w(0x060a07f6)==0x0e55 && w(0x060a07fa)==0xe500 && l(0x060a0894)==0x0609f47a);
    assert(l(0x060a0898)==0x0609f45c && w(0x060a080e)==0x422b);
    assert(w(0x0609f4ae)==0xafd5); // init tail branches into the same advance service
    assert(w(0x060613a2)==0xe240 && w(0x060613b2)==0x212b && w(0x060613b4)==0x0316);
    assert(w(0x060610ee)==0xe2bf && w(0x060610f6)==0x2129 && w(0x060610f8)==0x0316);
    for(int count=0;count<=64;++count)for(int previous=-2;previous<=65;++previous) {
        int current=17;std::vector<int> events;
        lagi::stepBossGrowthAnimation(count,previous,[&](int anim,int interpolation){
            assert(anim==2 && interpolation==0);current=anim;events.push_back(1);
            events.push_back(2); // native start performs one animation advance
        },[&]{events.push_back(2);});
        if(previous>=count-1) {assert(current==2 && (events==std::vector<int>{1,2,2}));}
        else {assert(current==17 && (events==std::vector<int>{2}));}
    }
}
