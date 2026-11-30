# Pludger subordinate actor state 0

Disc 1 BTL_A5.PRG, load base 06054000. Continuation of GARIL_PLUDGER_ACTOR_TRACE.md.

0605D66C: update model/target state, publish world position from local position + battle center, check damage at 0605E19E, then dispatch major state 0 (idle), 1 (attack), or B (death). Major state 1/B also call the native animation step before dispatch; major state 1 calls it again internally. Do not silently normalize these update counts.

Correction to prior actor trace: 0605D574..0605D580 writes 04000000 minus orbit phase to +98 (desired yaw), not +20 (roll). The seed helper yaw value initializes desired yaw. +CC is the bob angular step, not the running phase; +C8 begins at zero, +D0 bob acceleration begins at zero.

0605D71C..0605D7B2: shared word 060501B8+74 bit 1 sets actor flag 4000, bit 2 clears it (clear wins). Derive desired yaw before moving orbit. Increment bob phase by bob step and add half the difference of successive sine samples to the target Y.

Phase byte BD:
- 0: clear desired pitch/roll, advance animation; at frame 31 consume an RNG word and if upper 16 bits <2000 enter phase 1. Increment drift elapsed C0. If abs(bob step CC)>AAAAAA set timer C2=15 and acceleration D0 opposite the bob step (91A2). If elapsed > timer, consume three RNG calls: sign, magnitude masked/extended, and timer high five bits; multiply signed magnitude by 20. Reset elapsed. Add acceleration to step.
- 1: RNG upper 16 bits to C4, phase 2, frame counter BE=1.
- 2: roll +16C16C if C4>8000, otherwise subtract. When counter >20 set phase 3 and counter 1, then increment. This results in 21 windup updates and phase 3 beginning at frame 2.
- 3: orbit +/-2D82D8 according to C4, derive target X/Z from authored radius and native trig tables, increment counter; at >=40 set phase 4, counter 1. 38 updates.
- 4: reverse the roll step, when counter >20 zero roll and return phase 0, then increment. 21 updates.

0605DDDC: velocity=(target-local)*0CCC; add velocity to local. Pitch/yaw use signed 28-bit wrapped target-current multiplied by 147A. Roll angular velocity is explicitly zeroed, leaving directly authored roll intact. The original reads a third stack scratch word before zeroing the result; no meaningful third-angle output is consumed.

0605DA04..2A: after smoothing, flag 2 takes priority; call 060717E8 on the model group (target retirement boundary), enter B/subphase 0. Else flag 4 enters state 1/subphase 0. Typed helper reports transition requests rather than touching target ownership itself.

Host tests exercise interpolation, wrapped angle, a full negative-direction turn sequence, timer/RNG boundaries and transition priority. Tested with C++17, warnings as errors, ASan/UBSan, using local copies of the three existing formation arithmetic helpers. Full generated-runtime compilation and wiring not yet performed.
