#include "lagi/vdp1_retain_color_probe.h"
#include <cassert>
using namespace lagi::retain_probe;
int main(){
    constexpr unsigned w=960,h=544;
    unsigned counts[4]{};
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
        const auto a=expected(x,y,w,h,0),b=expected(x,y,w,h,1);
        const auto c=expected(x,y,w,h,2),d=expected(x,y,w,h,3);
        assert(a==b);
        assert((a!=c)==drawnInPhase(x,y,2));
        assert((c!=d)==drawnInPhase(x,y,3));
        for(unsigned phase=0;phase<4;++phase)counts[phase]+=drawnInPhase(x,y,phase);
    }
    assert(counts[0]==522240 && counts[1]==0);
    assert(counts[2]==102*78+58*60+6*6 && counts[3]==102*56);
    assert((seedColor(0,0,w,h)>>24)==0);
    assert((seedColor(959,543,w,h)>>24)==0xfe);
    assert(expected(55,48,w,h,3)==overlap.rgba);
    Result r{};
    r.observe(1,2,0x00123456,0x01123456,false);
    r.observe(3,4,0x07123457,0x07123456,true);
    r.observe(5,6,0x08123457,0x07123456,true);
    r.observe(7,8,0x09123456,0x09123456,false);
    assert(r.mismatch==3 && r.rgb==2 && r.alpha==2 && r.untouched==1 && r.drawn==2);
    assert(r.firstX==1 && r.firstY==2 && r.firstActual==0x00123456 && r.firstExpected==0x01123456);
}
