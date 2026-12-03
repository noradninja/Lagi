#pragma once

namespace lagi {
// 0605F7DA/EE overwrites the two meter slots, even when signal1 originated
// in Gigra rather than the large actor's damage callback. The host must
// retire any superseded dragon-owned borrower before reusing shared HP.
// This is ownership containment, not an additional authored defeat/reward.
template<class Meter,class Live,class Detach>
bool retireSupersededGigralyphMeter(Meter*& meter,Live live,Detach detach) {
    if(!meter)return true;
    if(!live(meter)){meter=nullptr;return true;}
    // Existing reward bit, if any, remains the meter's responsibility.
    // Only request retirement; never synthesize bit1.
    return detach(meter,8);
}
}
