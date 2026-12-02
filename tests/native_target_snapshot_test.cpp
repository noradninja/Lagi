#include "lagi/native_target_snapshot.h"
#include <array>
#include <cassert>
struct Target {unsigned m50_flags{};};
struct Entry {Target* m4_targetable{};int m0_isActive=1;};
int main() {
    Target live{},retired{0x40000},weak{0x20000},disabled{1};
    Entry a{&live},b{&retired},c{},d{&weak},e{&disabled};
    std::array<Entry*,6> selected{&a,&b,&c,nullptr,&d,&e};
    assert(lagi::nativeLiveTargetAt(selected,0)==&live);
    assert(!lagi::nativeLiveTargetAt(selected,1));
    assert(!lagi::nativeLiveTargetAt(selected,2));
    assert(!lagi::nativeLiveTargetAt(selected,3));
    assert(lagi::nativeLiveTargetAt(selected,4)==&weak);
    // Preserve the original root's retirement-bit predicate. The laser
    // Init owns other eligibility checks (disabled, invulnerable, etc.).
    assert(lagi::nativeLiveTargetAt(selected,5)==&disabled);
    assert(!lagi::nativeLiveTargetAt(selected,6));
    assert(lagi::nativeActiveTargetAt(selected,0)==&live);
    assert(!lagi::nativeActiveTargetAt(selected,1));
    assert(!lagi::nativeActiveTargetAt(selected,2));
    assert(!lagi::nativeActiveTargetAt(selected,3));
    assert(lagi::nativeActiveTargetAt(selected,4)==&weak);
    assert(!lagi::nativeActiveTargetAt(selected,6));
    assert(!lagi::nativeActiveTargetAt(selected,static_cast<std::size_t>(-1)));
    d.m0_isActive=0;
    assert(!lagi::nativeActiveTargetAt(selected,4));
    assert(lagi::nativeLiveTargetAt(selected,4)==&weak);
    d.m0_isActive=-1;
    assert(!lagi::nativeActiveTargetAt(selected,4));
    d.m0_isActive=2;
    assert(lagi::nativeActiveTargetAt(selected,4)==&weak);
    a.m4_targetable=nullptr;
    assert(!lagi::nativeLiveTargetAt(selected,0));
    assert(!lagi::nativeActiveTargetAt(selected,0));
    assert(lagi::nativeLiveTargetAt(selected,4)==&weak); // never compact/retarget
    // Last slot of tri-burst: adjacent indices cannot wrap or overflow.
    assert(lagi::nativeActiveTargetAt(selected,5)==&disabled);
    assert(!lagi::nativeActiveTargetAt(selected,5+1));
    assert(!lagi::nativeActiveTargetAt(selected,5+2));
}
