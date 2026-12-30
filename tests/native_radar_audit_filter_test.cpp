#include "lagi/native_radar_audit_filter.h"
#include <cassert>

int main() {
    lagi::NativeRadarAuditFilter filter;
    using S=lagi::RadarAuditSignature;
    const S repeated[]={{"Safety",0,14,14,1}, {"Danger",14,30,1,1},
        {"Safety",30,16,0,1}, {"Danger",16,0,0,1}};
    unsigned emitted=0;
    for(int i=0;i<192;++i)
        for(const auto& s: repeated)
            emitted+=filter.observe({14,1,1},s).emit;
    assert(emitted==4);
    const auto newMode=filter.observe({14,2,1},repeated[0]);
    assert(newMode.emit && newMode.priorSuppressed==764);
    assert(!filter.observe({14,2,1},repeated[0]).emit);
    const auto newQ=filter.observe({14,2,2},repeated[0]);
    assert(newQ.emit && newQ.priorSuppressed==1);
    filter.reset();
    assert(filter.observe({14,2,2},repeated[0]).emit);
    // Bound distinct signatures in one epoch; an epoch change restores capacity.
    filter.reset();
    for(unsigned i=0;i<32;++i) assert(filter.observe({0,0,0},{"test",i,0,0,0}).emit);
    assert(!filter.observe({0,0,0},{"test",32,0,0,0}).emit);
    assert(filter.observe({0,1,0},{"test",32,0,0,0}).priorSuppressed==1);
}
