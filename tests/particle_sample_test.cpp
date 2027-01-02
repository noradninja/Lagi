#include "lagi/particle_sample.h"
#include <cassert>
int main(){
    unsigned p[12]{};
    assert(!lagi::particleSample(nullptr,4,3).valid);
    assert(!lagi::particleSample(p,4,3).valid);
    p[0]=0x00ffffff;
    p[1]=0xff000000;
    p[11]=0xff123456;
    auto dot=lagi::particleSample(p,4,3);
    assert(dot.valid && dot.u==3.5f/4 && dot.v==2.5f/3);
    p[11]=0;
    dot=lagi::particleSample(p,4,3);
    assert(dot.valid && dot.u==1.5f/4 && dot.v==0.5f/3);
}
