#pragma once

namespace lagi {
// BTL_A3 060A07DA..060A0810: wait for the current animation's last
// frame, select animation 2 without interpolation, then always advance.
// The start service itself advances once (0609F47A -> 0609F45C).
template<class Start,class Advance>
void stepBossGrowthAnimation(int numFrames,int previousFrame,Start start,Advance advance) {
    if(numFrames-1<=previousFrame)start(2,0);
    advance();
}
}
