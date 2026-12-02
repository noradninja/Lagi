#include "lagi/native_gigralyph_fault_cleanup.h"
#include <cassert>
#include <vector>
struct Engine {
    int m418{},m424{},other{};
    int* m3D4_pCurrentCameraPosition=&other,*m3D8_pDesiredCameraPosition=&other;
    struct {bool m800{},m100_attackAnimationFinished{};} m188_flags;
};
int main() {
    Engine e;
    for(unsigned mode=0;mode<6;++mode)for(unsigned phase=0;phase<8;++phase)
    for(unsigned flags=0;flags<8;++flags) {
        e.m188_flags.m800=bool(flags&1);
        e.m3D4_pCurrentCameraPosition=flags&2?&e.m418:&e.other;
        e.m3D8_pDesiredCameraPosition=flags&4?&e.m424:&e.other;
        const bool expected=(mode==3||mode==5||(mode==0&&phase>=1&&phase<=5))&&(flags&1)&&(flags&6);
        assert(lagi::gigralyphOwnsFaultCamera(e,mode,phase)==expected);
    }
    bool contained=false;
    std::vector<int> order;
    auto camera=[&](){order.push_back(1);};
    auto dialogue=[&](){order.push_back(2);};
    auto resource=[&](){order.push_back(3);};
    auto log=[&](){order.push_back(0);};
    for(unsigned i=0;i<100;++i)lagi::containGigralyphFault(contained,camera,dialogue,resource,log);
    assert(contained && (order==std::vector<int>{0,1,2,3}));
    assert(!e.m188_flags.m100_attackAnimationFinished);
}
