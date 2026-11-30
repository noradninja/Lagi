# Pludger central actor mode 3

Disc 1 BTL_A5.PRG 060568D0..06056D56. Step primary animation every update. Except in phase 5, add 199 to camera reference Y, calculate reference X/Z using sine/cosine of (orientation<<26)+camera phase D0 times 28000, increment D0 by B60B6, and call 06081CA8.

Phase 0 consumes two RNG values for signed 28-bit camera phase (bit 08000000 of the first determines mask of second). Set reference Y to actor world Y, recalculate reference X/Z, focus on lead with Y+0A000, call 06081A20, 060819F2, 060816BE. Advance phase. Phase 1 waits for engine 188 flag 2000. Phase 2 selects animation 214, sound 6F, calls 0601E0B4, 06083704 with (0,31,31), 0608340A with (30, grid +1CC vector); set attachment at original model offset D8 hidden bit, zero effect frame AC and set repeat counter AE=4.

Phase 3 selects an eight-entry table 060AD6D4 indexed by old AC&7, then increments AC. Original 0601DF14 receives grid +280 vector and table value; 0601E200 receives attachment hotpoint with scale A000; matrix transform via 06036038 and calls 0602CF38/0602CF7C update the effect. These remain runtime service bindings, not substitutes. When animation frame >= count-1, decrement repeat counter, set flag 800 and call camera update when counter equals 2. At negative count call 0601E0EC, restore grid vector +1CC from +1D8, clear attachment hidden bit, select animation 210, advance phase. Phase 4 clears actor flag 10. Phase 5 returns to idle without orbit update.

Host CMake Release ASan/UBSan tests 9/9 passed (phase gates, signed RNG, 8-entry wrap, counter edges, attachment visibility and camera callback order). The helper is not a wired actor or full Vita runtime implementation.
