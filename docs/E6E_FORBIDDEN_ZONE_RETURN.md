# E.6E hardware candidate eef3e11

The E.6D run dated 20261224-051603 covers four Lazara formations and three skimmer formations. All 38 enemies registered defeat. No evidence for other groups in that run. BTL_A7_2.PRG remains outside the ordinary battle build. Stop before engaging the center.

## Evidence and scope

- Field battles stay in mode 3. The earlier DragonPaletteBoundary probe sampled menu changes, not all seven exits. Resident video replays disc spans, including CGB data. The in-place generated palette is outside file provenance. Capture the active morph output within the 0x12000..0x15fff dragon allocation, restore it after replay and invalidate only that range. Discard it when the canonical owner evolves. BattlePalette restored=1 means the bytes differed. It does not prove the displayed result. For the recorded level 1 the range is 14C80+2400 bytes.
- Disc 1 BTL_A7.PRG 06058C3A and 06059CDA start loops 6C / 69, with stops through 0602C32A. The 90-tick introductions precede the 45 / 102 clock setup at 060589BC and 06059F02. Enemy-owned actions no longer refill their own clock. Azel still advances during player movement. A7Clock records updates, not seconds.
- STK01.MCB entry 60 resolves to the same mesh as hierarchy 0C. Use the bundle entry, never the decoded file address as a table index. The 0xA0 clip has nine bones. STK02.MCB hierarchy 0C is a separate eight-bone mesh. Preserve its regular pose and hotpoint ownership. 0605A00E..0605A268 separate front counting, flank choice and prepared Ray Blast. A7Mesh records the depth threshold. The test build keeps a single diver and a surface target. Exact multi-actor scheduling, shield state, enemy phase transitions, detection trail spacing and attack timing still need comparison. Mixed, Hellion and Scavenger turns retain their earlier approximations.
- 06059430 and 0605AD50 call 0605EED8 for destruction. Reuse the native per-bone debris task with the resource as parent. Meter defeat remains the only reward path. This covers breakup, not all possible pre-death poses or unique effect variants.
- FLD_A7.PRG 0605C898 uses the signed integer divider with distance and speed 2F68. Prior code computed a reciprocal fixed-point value. Keep sound 70 for the active travel group and 75 at arrival. Check A7Sound command 1 for start and 2 for stop. The log cannot confirm audibility. Angular tracking at 06069106 matches cutsceneTaskInitSub3. Decode five and six records at 06081258 and 06081330, add yaw at +8 and +18 hex, and retain the terminator in the field script vector. Check both camera releases on hardware.

## Verification

Release production cache plus LAGI_FORBIDDEN_ZONE=ON. Tests passed for generated battle startup, A7 selection, bounded dive and survivor logic, disc tables, camera durations, audio routes, and the existing dragon texture evolution return fixture using DRAGON0..5. The evolution fixture does not exercise live CLUT display. Offline report tested against the previous log and synthetic events. Archive verified for 54 entries, CRC, matching SELF, feature markers and production pacing. SHA-256 db8bd57bbd3096a6364775e5664bd4a2b2d75a3ef679dde456bd236d51c58813.

Hardware acceptance pending. Return the fresh log and Lagi_E6E_validation.html report. Compare captures before and after morph only if the colors change.
