#include "lagi/native_clear_schedule.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main() {
    for(unsigned long long base : {0ULL, 4294967280ULL}) {
        unsigned early=0, sampled=0;
        for(unsigned i=0;i<120;++i) {
            const auto pub=base+i;
            const bool overlap=lagi::clear_trial_overlap(pub);
            assert(overlap==(i>=30 && i<90));
            early+=overlap;
            sampled+=overlap && pub%5==2;
        }
        assert(early==60 && sampled==12);
    }
    for(bool early : {true,false})for(int rc : {-1,0,1}){
        unsigned work=0,fences=0;
        bool bound=false;
        const auto light=[&](){assert(!bound && !fences);++work;};
        const bool ok=lagi::retire_native_clear(early,light,[&](){
            assert(work==unsigned(early) && !bound);
            ++fences;
            return rc;
        });
        assert(fences==1 && ok==(rc>=0));
        if(ok){
            bound=true;
            if(!early)++work;
            assert(work==1);
        }else assert(!bound && work==unsigned(early));
    }
    std::puts("Clear schedule PASS");
}
