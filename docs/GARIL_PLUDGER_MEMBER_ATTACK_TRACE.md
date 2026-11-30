# Pludger subordinate attack state 1

BTL_A5.PRG 0605DA5C..0605DDDA. The outer member update advances the skeletal animation, then the attack function advances it again. Every attack phase writes the current world position to battle engine +3F4, represented by upstream Azel m3F4_cameraPositionWhileShooting.

Phase 0 (0605DAAA): wait for engine +188 flag 2000. Play sound 68, call 0605DBA0 to compute the heading from dragon +F0 minus actor world position using resident 06036388 (computeLookAt; two output angles, pitch and yaw). Store heading at AC/B0. Calculate velocity X=-3B42*sin(yaw), Z=-3B42*cos(yaw), Y=3B42*sin(pitch). Reset B4 elapsed to zero and enter phase 1. No RNG consumed on this phase.

Phase 1 (0605DAD0): update facing from actor world minus dragon +F0 using computeLookAt, writing actual pitch and yaw and zeroing desired roll +9C. Retain the initial attack heading AC/B0 for movement. Recompute velocity as above. Consume three RNG words in X, Z, Y order; add (rng & FF)-80 to each velocity (ADD #80 sign-extends to -128). Advance local coordinates. Original 06064400 sphere test operates on the previously published world position (actor radius 2000, dragon body +8 radius 3000), through the shared native contact service. On contact, call 060642F8 with dragon targetable +8C, damage 16 hex (22 decimal), actor world position, type 3, velocity vector, trailing argument zero; play sound 67. Enter phase 2. On a miss, increment signed elapsed and compare the old counter against 39; at 41 updates, clear counter and enter phase 2.

Phase 2 (0605DAE6): clear actor flag 4 and both major/subphase bytes (90/91); return to idle.

The helper explicitly delegates native look-at, contact, animation, and camera focus services to the eventual actor wrapper. It does not create a substitute target or independently apply battle damage. Standalone C++17 tests with ASan/UBSan and warnings as errors validated waiting, immediate hit, 41-update miss, exact RNG axis order and count, initial velocity, facing, camera and inner-animation callback counts, and return-to-idle flag preservation. Tests used local copies of shared arithmetic helpers; full runtime linkage remains pending.
