# Pludger lead projectile attack, mode 1

Disc 1 BTL_A5.PRG 06055B56..06055F96. Every update first advances primary animation and calls 06055FAA, which tests one RNG bit, conditionally reads a second bit to select an attachment, and conditionally spawns an ambient effect (factory 0605602E, additional RNG inside). Do not omit this when binding runtime services.

0. Set camera focus and reference from lead B8/BC/C0, offset reference X/Z by orientation-dependent native sine/cosine times F000, call 06081A20, 060819F2, 060816BE, 060718E6 (orientation), 06081CA8.
1. Wait for engine 188 flag 2000.
2. Select descriptor 060AD058 animation-list offset 8 (key 220).
3. When current animation frame >= frame count minus one, select list offset E (key 22C), clear projectile pointer C4, advance.
4. On animation end, select idle key 210, consume 2000/4000 turn flags in that order, advance phase. Then read current animation frame; on 29, derive launch target from dragon position and signed absolute-quadrant distance at engine 45C plus X/Z offsets 164/16C. Call projectile factory 06056144 with lead B8/BC/C0 source and target. Store returned pointer at C4 and play sound 6A. Poll 06071890 even when no projectile was launched on this update.
5. Poll until projectile no longer active, clear flags 4/8, call 060817B4 to release camera/engine control, advance.
6. Clear mode/subphase.

The helper and tests implement the phase control, target arithmetic, and turn flags. The camera, ambient-effect creation, actual projectile factory and resource ownership remain native-service bindings to implement. No runtime factory is connected yet. The CMake host suite compiled and passed 7/7 tests with ASan/UBSan and warnings as errors; this is not a Vita build.
