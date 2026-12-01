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


## 2D.2A/B follow-up — task tree, initial target data, motion and life meters

Commits 903577e, c0ac4de, 7f95d06. Controller construction now owns typed shared state (+EE, F0/F1/F3/F9, quadrant, FA=1/FB=2), a dedicated slot-8 resource child, then the larger and smaller actor tasks beneath that resource. Original actors were children of the controller with slot 8 acquired explicitly; the Vita resource-child adaptation ensures child deletion before bundle cleanup. The task factory is internal and deliberately not dispatched until all required callbacks exist.

Original target registration at 0605AEA4..0605AF68 and 060585EC..0605866C:
- Group/bone/point traversal; each 20-byte metadata record supplies flags +0 and radius +10 hex. Large groups contain 1,6,6,6 points; small contains four. The large radius is 3000 hex, small 1000 hex. Entity index is 0 for large and 1 for small, param7=0, initial target weight 10 or 20 respectively. Group 3 point 0 has flags F0000001 (disabled), so reserve 23 registry entries but only 22 enabled targets.
- 0605AEE4..0605AEF8 calls RNG and performModulo2(10, word)+20 once before each large target registration. Keep this per-point signed-word hit-value buffer distinct from target m60. 06059D60 after all registrations updates m60 from 060B0854 + 16*form + 4*group + absolute quadrant; form 1 values all ten. Small actor copies its model hotpoint positions via 06058B1E at end of constructor.
- The new native target groups own stable typed record/position/hit-value arrays. Validate metadata against model caches; check engine capacity and successful registration. Delete retires only records actually registered. These initial arrays have at most six points per group; do not assume later model forms fit without checking the authored counts and lifetime of retired pointers.

Original factory motion and meter:
- 060620B8 steps groups 0..3, then core before allocation of target arrays. Group scales start at 10000 hex on all axes.
- 0605AFA8 sets actor flags 80 hex; 0605AFAE..0605AFC4 writes desired Y zero / Z FFC00000 and current Y FFC00000, with other current/desired/velocity components initially zero. 06059DEC sees controller F9=0, sets bob phase step and amplitude to zero. Each axis adds fixed-point spring (desired-current)*028F to velocity, then subtracts damping of the resulting velocity times 3333, then adds velocity to local. The first Y/Z velocities are 33537/-33536 (fixed-point raw units). World is battle center plus current local; meter anchor adds core root translation (original core static pose has zero translation) and the initial zero bob. Publish anchor to controller +E0.
- 0605AFC6 increments large mode to 1. 0605AFD2..0605B028 copies speed table 060B08A4 indexed by model form 1: 32000,50000,46000,50000 hex. 0605B068..0605B076 creates meter 24 using actor +74 anchor and controller +EE HP. COMMON 0020185A (seed) is zero; meter creation loads 0020185C=1000. 0605B078 calls 06064B12 (danger mask F); 06059A1A copies form-1 dragon altitude table 060AFDDC (46000,50000,23000,50000 hex).
- 06058678..060586E2 initializes small actor local Y 17000 hex, rotation Y 08000000 hex, world = battle center plus local, desired rotation equal to rotation, HP 600, mode 1, copies target positions. 060586E4 gate F9==1 is false for initial form 0; no small meter is allocated initially. Its later entry 23 HP at 00201854 is 800. Neither actor's initial factory creates a defeat reward or advances the story.
- Source construction is now wired internally with model and target helpers, initial spring/anchor, initial meter, speed/altitude tables and resource/target teardown. It has no complete actor Update/Draw or active controller state machine; factory remains inaccessible from the actual overlay. Recoverable failure route and future-form target storage/retirement still require audit. Full Vita compilation and hardware acceptance remain pending.

Validation: ran both new C++17 fixtures using ASan/UBSan with original BTL_A5_2.PRG, COMMON.DAT and RAHAB.MCB. Isolated C++20 syntax-only compilation of the construction adapters passed with supplied Azel headers/minimal host prelude. Committed hashes were checked against tested local sources. No full runtime link/build or hardware test.


## 2D.2B/C — body, shadow and signed damage boundaries

Commits 7685ecd, aa850b1, cd25ff8.

- Large Draw 0605B654/0605B216 translates to actor +74 anchor, rotates by +80 in Y-X-Z order (06035D70), then translates and scales each of four groups. Core +230 is a pose driver, not a visible fifth group. 0605C3B8 copies hotpoints after all four body draws. Conditional light uses the current form/quadrant value. 0605B2C8 draws static shadow hierarchy/pose table pairs from 060AF8F0/060AFAA4 indexed by group and form; gate anchor Y above floor minus 5000 hex, position anchor+group local with Y=0, flatten Y then rotate, use native static hierarchy draw (060211D2). The adapter currently draws model form 1 only.
- Small Draw 06058A24 selects a model key from 060AFC64 using frame index 0..39, rotates Y-X-Z, draws body and copies target positions through 06058B1E. Static shadow model 1C8, pose 748 hex, flattened Y at zero. Frame increment at 060589EA is after damage processing, wraps at 40.
- Large 06059DEC common body spring uses existing initial motion helper. F9=1 selects bob phase increment 2D82D8 hex and amplitude 2000 hex; other controller forms select zero. Phase wraps at 28 bits, sine index phase>>16, root-pose translation and bob added to anchor, not local motion. 06059FDC rotation uses engine +18 rotation plus offset, spring CCC hex then damping 3333 hex applied to resulting velocity. Corrected initial target weight table stride to 16*form + 4*group + quadrant.
- Small 06058920..060589E0 updates phase by 666666 hex, world=center+local, clamps Y to floor+14000 hex then adds sine*1000 hex. 06058F78..060591D8 clamps desired rotation X/Z to +/-1555555 hex and Y to 06AAAAAB..09555555 hex. Spring 3333 then damping 8000 hex; independently restore desired rotation to base table 060B0800 with the same recurrence. The pose methods are present, but actor Update is not wired pending actual movement/mode/effect ordering.

Small actor damage 06058BDA..06058F4E:
- Actor flag 10000000 hex skips damage routine; 80000000 hex skips fresh hits but still evaluates pending sum. Target flag 80000 hex signals hit; clear 80000 and 20000 hex. Decrement signed-word budget +114 for every hit, including other impact types. Types 1/2/3 call 06059888 burst when postdecrement budget positive, else clamp budget zero; then 0607B7DC hit effect with target +28 position, null velocity, scale 10000 hex, type 1. Types 1/2 set 800000 hex flash and capture target position via +4 pointer. All hits apply 06035686 impulse to desired angles +88..90, play 6F, subtract signed-word damage from HP +EE and clamp nonpositive to zero. Form 1 calls 0606576E per-hit; add signed-word damage to +142. Any fresh hit in form 1 ORs meter byte +31 with 2.
- Pending processing at 06058E82 requires engine 1000 hex and positive signed sum. Form zero nonlethal just clears; lethal publishes F3=7, restores HP using COMMON 00201852, calls meter factory 0606B764 entry 23, plays 6D. Other forms display sum through 06065704; nonpositive HP publishes F3=1, sets actor flag 80000000 hex and meter bits 1 and 8. After actual callbacks reset pending sum to zero and budget to 6. No actor retirement or reward here. Signed accounting and decision helpers preserve wrap, flags and gates; pending callbacks and particle/impulse side effects are not integrated.
- Next: resolve 06059888/0605992E burst RNG and 06055F18 effect factory, 0607B7DC overlay-specific particle dispatch, and 06035686 fixed multiply/divide semantics; connect small damage without losing calls/RNG ordering. Trace 060591EA/060592AE/060594EA movement and 0605921A effects. Larger 0605B0A2 update mode 1 calls 06061EF4 then 0605A2E0 (damage/reaction); trace before connecting. 0605C4E4 includes debug input; do not mistake debug force-form logic for authored controller transitions.

Validation: C++17 -Wall -Wextra -Werror ASan/UBSan fixtures for pose, initial target weights and small damage passed on actual BTL_A5_2.PRG/RAHAB.MCB inputs. Pose fixture tests shadow keys and bounded MCB pointers, with injected sine; it does not establish rendering parity or all 40 mesh hierarchies. Isolated C++20 syntax-only task adapter check passed against supplied Azel headers/minimal prelude. No full runtime build or hardware test. Internal Draw callbacks are connected, Update callbacks still null and factory dispatch remains disabled.
