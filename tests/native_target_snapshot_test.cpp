#include "lagi/native_target_snapshot.h"
#include <array>
#include <cassert>
struct Target {unsigned m50_flags{};};
struct Entry {Target* m4_targetable{};};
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
    a.m4_targetable=nullptr;
    assert(!lagi::nativeLiveTargetAt(selected,0));
    assert(lagi::nativeLiveTargetAt(selected,4)==&weak); // never compact/retarget
}
