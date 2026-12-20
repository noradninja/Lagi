#include "lagi/vdp2_text_banks.h"
#include <cassert>
#include <cstring>

int main() {
    using lagi::vdp2_snapshot::exchangeEligible;
    for(unsigned mode=0;mode<6;++mode)
        for(unsigned mask=0;mask<16;++mask)
            assert(exchangeEligible(mode,mask&1,mask&2,mask&4,mask&8)==
                   (mode>=1 && mode<=3 && mask==0));
    lagi::vdp2_snapshot::TextBanks<16,4> b;
    auto stage=[&](unsigned value){
        b.beginStage(true);
        std::memset(b.pending().vram,value,16);
        std::memset(b.pending().cram,value+1,4);
    };
    auto check=[&](unsigned value){
        for(auto v:b.front().vram) assert(v==value);
        for(auto v:b.front().cram) assert(v==value+1);
    };
    for(unsigned i=1;i<121;++i){
        stage(i);
        if(i>1) check(i-1);
        auto* before=&b.front();
        const bool enabled=i>=30 && i<90;
        assert(b.exchange(enabled,true)==enabled);
        if(!enabled)b.front()=b.pending();
        assert((&b.front()!=before)==enabled);
        check(i);
        assert(!b.exchange(true,false));
    }
    stage(121);
    stage(122); // skipped publication
    assert(b.exchange(true,true));
    assert(!b.exchange(true,true)); // no new stage
    check(122);
    b.beginStage(false);
    b.pending().vram[4]=42;
    assert(!b.exchange(true,false));
    check(122);
    b.front().vram[4]=b.pending().vram[4];
    assert(!std::memcmp(&b.front(),&b.pending(),sizeof(b.front())));
    stage(123);
    assert(b.exchange(true,true));
    b.restore();
    b.front()={}; // frontend
    b.restore();
    b.front()=b.pending(); // movie or full copy
    check(123);
    for(unsigned i=0;i<240;++i){
        stage(i);
        assert(b.exchange(exchangeEligible(3,false,0,false,0),true));
        check(i);
    }
}
