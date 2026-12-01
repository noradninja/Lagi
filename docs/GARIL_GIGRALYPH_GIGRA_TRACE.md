# Gigralyph / Gigra native encounter boundary (2D.2)

Disc 1 BTL_A5_2.PRG, load base 06054000. COMMON.DAT at base 00200000, overlay setup table 002005DC, entry stride 14 hex, identifies this overlay as 11 hex. The name table at 060AED20 contains pointers 060AE9F8 ("Gigralyph"), 060AEA02 ("Gigra"), then Morphic Form, Mobile Form, Defensive Form and Complete Form. The RAHAB asset filenames are not the on-screen enemy names.

Original factory 06054078 allocates a 100-hex-byte controller (callback descriptor 060AEF24: no Init, Update 06054122, Draw 0605432C, Delete 06054356), copies 20 hex bytes from 060AEF04 to CRAM address 25F00240, and allocates NPC slot 8. Delete releases slot 8. Both child tasks are created immediately, not by a separate encounter dispatch:
- Controller +74: factory 0605A948, size 4C4, descriptor 060B0908: no Init, Update 0605B0A2, Draw 0605B654, Delete 0605B710. Life meter call 0605B06C uses entry 18 hex = 24 decimal.
- Controller +78: factory 060584BC, size 198, descriptor 060B07D8: no Init, Update 06058718, Draw 06058A24, Delete 06058AE8. Entry 17 hex = 23 decimal; initial life meter allocation at 060586E4..06058702 is gated by controller byte F9 == 1. Verify activation and model hierarchy mapping in the child callbacks.

Controller 06054122 increments engine formation count, then dispatches byte +70:
- 0: 06055774 (initial sequence).
- 1: byte F9 selects 0605435C, 06054434, 0605470A, 06054A84, 06054ED2.
- 3: 06055326.
- 4: wait for 06064A42 then return to mode 1.
- 5: 06054210 clears turn-control counters; only on byte F3 == FF does it signal engine flag 100 and finish the controller.

Important producer/consumer handshake: at 06058E94..06058EC6, positive accumulated damage (+142) with nonpositive HP (+EE), engine gate and F9 == 0 causes the smaller child to publish controller F3 = 7, reset its HP using COMMON word at 00201852 (entry 23), recreate the meter, and play effect 6D. Controller 0605435C recognizes F3 == 7 only when 06064A42 permits; it sets F1 = 13 decimal, enters battle mode 7 / controller mode 3, sets turn interval 135, resets turn counters and sets FA = 1. This is not generic actor death or a formation completion signal. Trace command 13 to its actual animation/movement consumers before implementing the consumption sequence. The larger child's later form transitions publish F3 values 1..4 at 0605C536..0605C596. Final F3 = FF is written at 06061E42..06061E54 when a displacement accumulator reaches 280000 hex, followed by the next child substate. Do not replace that cinematic gate with an immediate HP-based victory.

At branch a424a18, BTL_A5_2_data.cpp dispatch 06054078 is still an upstream Unimplemented call with no corresponding native replacement in CMakeLists.txt. The environment dispatch 060629FC is separate and already implemented. A loaded arena and completed battle intro therefore do not establish that either boss actor has been implemented.

Remaining implementation: trace both model/animation resource layouts, exact F1 command consumers and F9 form activation, targeting/HP/rewards transfer, every attack and death callback; port as typed scheduled tasks under the original resource ownership. Keep a single live formation through the scripted handoff. Activate only when the original controller can run the complete sequence. This document records disassembly boundaries, not a live boss implementation or a Vita validation.


## 2D.2A — initial rig and construction services (c58ca27, 0ae38f3)

The native 0605A948 factory starts with form byte +3BE=1 and +3BF=2. It initializes the core at +230 first (0605A998), then four groups at +F0, native stride 50 hex (0605A9D0..0605AD84). Model and pose keys come from the first entries of their tables; hotpoint/position entries use initial form index 1. Do not assume these table rows have the same indexing scheme.

| Model | Hierarchy key | Pose key | Hotpoint EA | Bones | Points | Initial group-local XYZ (raw hex) |
|---|---:|---:|---:|---:|---:|---|
| Large core | 4 | 584 | none | 1 | 0 | n/a |
| Group 0 | 8 | 588 | 060AF0A8 | 1 | 1 | 0, FFFF94CD, 1000 |
| Group 1 | 1C | 59C | 060AF17C | 2 | 6 | 999, 0, 1000 |
| Group 2 | 30 | 5B0 | 060AF39C | 2 | 6 | FFFFF667, 0, 1000 |
| Group 3 | 44 | 5C4 | 060AF5BC | 6 | 6 | 0, FFFFFB34, FFFFF99A |
| Small actor | A8 | 628 | 060AF850 | 1 | 4 | actor position separate |

Model table pointer array 060AF8B8; pose array 060AFA44; hotpoint array 060AFC54; position array 060AFBAC. Core model/pose words 060AFEAC/060AFEAE. Smaller factory 060584BC uses form index 0 (model word table 060AFC64; pose longs 060AFCB4) and calls 06021798 at 06058534 before registering targets. All six initial model calls use zero flags, null animation/color animation.

Initial larger-target allocation is custom: arrays at +2F0/+300/+310, counts +320. In 0605AE08..0605AF9E allocate target records (native stride 100 decimal), 12-byte positions and 2-byte hit values for each of four groups. RNG-derived hit values at 0605AEE4..0605AEF8 are performModulo2(10,randomNumber())+20. Smaller actor target and position arrays +100/+104 are allocated in 06058594..06058676, with hit weight 20. Do not reuse generic target registration without implementing these differences. Smaller HP starts at 600 before its F9==1-gated meter; large meter entry 24, small meter entry 23. Controller HP source is COMMON 0020185A (read word +2 of literal 00201858). The large actor and small actor must share the original controller and resource lifetime.

Added typed rig loader and host fixture; the fixture passed with C++17 ASan/UBSan on actual BTL_A5_2.PRG and RAHAB.MCB. Added native resource/model construction services in lagi_gigralyph_initial_models.inc (included in battle-model integration TU); isolated syntax check with supplied Azel headers and a minimal host prelude passed. Controller-owned NPC slot 8 is conservatively required to be free. Caller must handle partial resource/model initialization failure without awarding victory. The services are not yet called by a scheduled boss factory. Full Vita build, live actor/controller, target/reward ownership, form transition, attack and cinematic integration remain outstanding. Dispatch remains disabled.
