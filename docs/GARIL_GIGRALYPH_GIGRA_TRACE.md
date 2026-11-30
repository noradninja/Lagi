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
