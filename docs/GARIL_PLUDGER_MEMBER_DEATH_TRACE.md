# Pludger subordinate death state B

BTL_A5.PRG 0605DEEC..0605E138. Resident math routine 060359A4 independently resolved in 1ST_READ.PRG loaded at 06006000: DMULS.L R4,R4, STS MACH,R1, STS MACL,R0, RTS with XTRCT R1,R0 delay slot. The same resident base resolves 06035644 to signed fixed-point multiply and 060361F4 to RNG. Thus the settling condition uses the signed 16.16 square, not absolute value or floating-point distance.

Entry outer state 0605D66C advances animation and publishes the world position before death state dispatch. State B uses byte +91 for subphase.

0. Life meter +31 OR 1 and 8 (use existing defeated meter service), sound 66. Gravity +34=-160, pitch velocity +48=(rng&3+1)*2D82D8, yaw velocity +4C=(rng&3+1)*5B05B0. Two RNG calls. Advance phase.
1. Pitch decreases, yaw increases. Vertical velocity += gravity, local Y += vertical velocity. Clamp pitch to minimum F8000000. Test previously published world Y, not new local Y: if negative, set world Y to zero and emit impact using NPC slot 6, descriptor 060B056C, scale 10000, all other optional arguments zero. Advance phase. Local Y remains unmodified by the clamp.
2. Variant at +B8 zero skips to phase 4. Nonzero zeroes vertical velocity and seeds X and Z velocities with two RNG words, each (rng&3FFF)-1FFF. Advance phase.
3. X/Z acceleration = fixed-point(-28F*local)-fixed-point(CCC*velocity); add acceleration to velocity and velocity to local. Y velocity unchanged. Consume one RNG word, emit impact if low 3 bits zero. If signed fixed-point sum of X^2+Z^2 <800, advance phase.
4. Set actor flag 40, hide model (+68 OR 1), emit final impact, advance phase.
5. No further death-state actions. Preserve actor work area for controller completion mask; do not immediately destroy the task.

garil_multi_member_death.h implements the typed arithmetic and state transitions, reporting effects for the future native actor wrapper. This is intentionally not a factory hookup. Host tests exercise both variants, ground-contact boundary, rotation clamp, RNG counts, settling and persistent completion. Compiled C++17 with -Wall -Wextra -Werror -fsanitize=address,undefined using local copies of existing arithmetic helpers. Full Vita runtime build remains pending.
