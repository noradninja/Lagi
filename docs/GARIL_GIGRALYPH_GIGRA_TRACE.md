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


## 2D.2C — small actor scheduled Update (79095e9, 1a3326d)

- 060591EA selects 060594EA only when F9==1 and F2==2; otherwise 060592AE. Normal phase +141 0 selects one of five vectors from 060B080C with performModulo2(5,RNG); form 0 multiplies each component by 2666 hex, initializes 150-duration cosine interpolation and advances phase. 0606C612 arithmetic-shifts each signed delta right once, starts phase zero, increments by truncated 08000000/duration. 0606C65A checks old phase >=08000000 before forcing endpoint, else evaluates start+half-cos(phase>>16)*half and advances. With durations 150 and 30, endpoint return occurs on step call 152 and 32 respectively after initialization, not on a rounded timer. 06059400 phase 1/3 decrements +141 on completion. Command 2 sets normal phase 2; 06059464 selects waypoint 4, duration 30, increments +140 (not +141) at 060594D6; preserve even the repeated initialization while command 2 remains set. 060594EA route 2 selects vector 060B0848 and duration 150, clears F2/+140 on completion.
- 0605921A emits two 06059794 particles per pass on command 2, else increments signed old counter +F2 in actor work area and emits 060596A0 when old>2 then clears it. Only controller forms 0/1. Use actor prior world anchor; scroll velocity from engine +1A0. Ambient X/Z jitter modulo 2AA minus 155 hex; command 2 uses modulo 555 minus 2AA. Both jitter position X/Z via RNG&3FFF minus 2000, then choose type 6..8 via modulo 3. Hit burst 06059888 loops 30 times, jitters Y then X then Z velocity with modulo 555 minus 2AA, jitters position X/Z, chooses type, invokes factory before next iteration.
- 06055F18 type 6/7/8 selects quad 060AFF38/060AFF54/060AFF70, slot 8, scale 10000, Y acceleration -44, lifetime 70+performModulo2(40,RNG), no initial animation advance. 06056224 updates velocity then position and finishes when old signed lifetime negative or position Y<0. 060561E6 draws scaled quad. 1ST_READ 060310B0 creates a sibling (walks workarea-E8 sibling pointer); implement as createSiblingTaskWithCopy under shared resource owner rather than a child of the retiring actor. On allocation failure original factory skips the lifetime RNG. The resource/cache guards are host-only.
- Small 06058718 mode 1 sees F3==5, sets mode 5 and emits 30-particle burst per target using 060669E6 (target+10 world position); on next pass mode 5 marks finished. Otherwise flag 20000000 hex decrements hold counter, only clears flag and shared F4 once old counter negative, then moves/emits. Common pose/damage/frame tail still executes. Modes 0,3,4 enter common tail without these callbacks; debug controller branch omitted. Native task exposes smallRetired, not victory. Remaining controller must check retirement before accessing small actor pointer.
- 06058BDA integration uses target+28 impact position for bursts and generic hit effect. 0607B7DC type1 and overlay !=1 selects table 060B4514 index 4 (060B6F98); 0607AD20 matches existing native particle service, slot0, lifetime0 and scale10000. Type1/2 flash saves *target+4. 06035686 in 1ST_READ DMULS of R4/R5 then writes signed 64-bit numerator and R6 divisor to SH2 division registers: impact angle is full 222222*1000 hex divided by the component, not FP multiply. Host helper saturates on zero/overflow; zero follows Azel FP_Div, overflow behavior remains to be hardware checked. Native hit display 0606576E and damage display 06065704 reuse existing services. Initial form HP zero creates meter23 via COMMON 00201852 seed, publishes F3=7 and plays 6D. Nonzero-form lethal publishes F3=1 and sets actor 80000000 / meter1|8. Host detaches meter with stable zero HP and copied anchor so dragon-owned fading task never dereferences a dead actor or stale pointer. No direct victory.
- All seven existing boss fixtures recompiled with C++17 ASan/UBSan and passed against actual original inputs. Isolated C++20 syntax-only task check passed using supplied Azel headers/minimal host prelude; exact committed task blob matches local checked file. Full Vita runtime compilation, rendering/physics parity, scheduler execution and boss state transitions not yet validated. Factory remains disabled. Next 06061EF4/0605A2E0 large actor command/damage and original controller handshake.


## 2D.2B/D — large actor ambient, damage and command-13 timing (fcaa65b, e83fb05, a657e09)

Rechecked original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578 and COMMON.DAT SHA256 c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3 using the supplied Azel disassembler. Earlier references to 0605A2E0 as damage were incorrect.

- 0605A1C0 ground pass selects one random target per group via modulo count, tests world Y<=0, sets Y=0 and adds two RNG modulo 3000 hex minus 1000 to X/Z; type 1 or 11, zero velocity. 0605A2E0 model form +3BE=0 returns; form 1 calls ground unless controller F1=13; other forms use type 11. Airborne pass selects another target in each group, strict Y>5000 hex for form 1 or F000 hex otherwise, group !=0, RNG&F==0 then same X/Z jitter, type 13. Keep factory RNG interleaved. Task adapter stepAmbientEffects uses target m10_position; called later by actual mode-one Update, not Draw.
- Original 06055F18 types 1/11 use quad 060B014C/060B03D0, scale 8000+mod(9999) / 9999+mod(6666), 060561A4 advances animation then integrates, completion bit2 retires. Type 13 uses quad 060B06A8, gravity -176, RNG lifetime 70+mod(40) then scale 8000+mod(3333), 0605628C integrates then advances animation then tests old signed lifetime or Y<0. Types 6/7/8 all keep gravity -44; type 8 assignment at 060560B8 is executed in the delay slot. Reused existing slot-8 sibling ownership.
- Large damage routine 0605C4E4: debug force-form branch followed by normal 0605C644. Flag 10000000 hex blocks all; 80000000 hex skips new hits only. Group/point order, hit flag 80000; clear 80000/20000, sound 70. Impact 1 particle type0 scale8000, flags 20000000/800000, copies target+1C reaction pos, timers +3BC=5/+3AC=150; impact 2 flash and +3BC=10, particle; impact 3 particle only. All known impacts add fixed impulse to angular velocity +290 (not rotation offset), scale 18000/20000/40000 respectively. Unknown impact kind has no defined native impulse scratch; helper conservatively applies none.
- 0605C820 creates sibling model hit effect via 0606558E: impact world position +28, impact vector +34, scale limit40000, scale increment8000, NPC8, hierarchy158, animation8A4, pose6D8, lifetime35. Update 0606538E animates and scales, then spawns bone debris via 06065DBC. Still to translate full task and verify debris service arguments. After hit effect/impulse, set 40000000 flag and display hit, add signed damage to pending +414 and cumulative controller +EC, subtract from controller +EE unless HP<damage (then zero). Form-specific animation branches follow. Added actor accounting/decision seam, not live hit loop.
- 0605CB3C pending display gate engine 1000 and signed sum>0. Display sum then clear, compare cumulative +EC against signed current COMMON 0020185A/62/6A/72 for forms 1/2/3/4 (raw Disc 1 values 0,0,0,600; adjacent HP 1000,2500,2500,3500; do not substitute or freeze). Threshold reached => main meter bits1|8, F3=form, forms 2/3 auxiliary meter bit8. Form4 additionally sets flags 80000000/10000000, sound72, clears four timers and publishes quadrant masks0,0,F and altitude callback 060599D4. At cumulative >= signed arithmetic half of form4 threshold set FB=7. Decisions are not victory/retirement, and actual meter/altitude callbacks still require integration.
- 06061EF4 BRAF jump table at 06061F10 selects command 0..15; 0/9/10 no-op, 7 dispatches by controller F9 (1=0605F370,2=0605F888,3=0605FEA4). Command 13 resolves to 06061064, command12 06060978. 13 predecrements signed sound timer, reset60 and sound69 on negative. Phase0 waits engine flag2000, sets timer180, sound68, delta 400000/180 (23301 raw), camera setup and offsets Z -200000/-A000, two interpolation callbacks then sound6D. Phase1 camera update before timer decrement; >90 X+=555, ==90 event060739A0(1,1,11), <=90 clamp negative timer, Z=(timer*(-180000)/90)-80000, X-=AAA, second camera Z-=555. Shared displacement +DC adds delta until nonnegative, then zero displacement/delta and timer60, phase2. Ground callback type11 each phase1/2 pass. Phase2 camera then signed predecrement, on negative phase3 and camera reset 060621DA; phase3 0605CD20 clears command F1, timer and subphase. New helper uses explicit hooks and caller-owned displacement, not a standalone replacement cinematic.
- Host fixtures ambient, damage and commands passed with C++17 ASan/UBSan against original PRG/COMMON as applicable. Tested new helpers and fixture blobs verified before branch advance; reduced equivalent fixed-point/vector dependency headers used in isolated compilation. Actual task adapter not built; no complete runtime link, Vita run or full regression rerun. Large Update is still null, actual camera hooks, model hit-effect, form-specific callbacks and controller ownership unfinished. Factory remains disabled.

## Work follow-up — native special model hit effect (0606558E)

Implemented the actual060B1A10 sibling descriptor (null Init/Delete,
Update0606538E, Draw06065544), using slot8 RAHAB hierarchy158, pose6D8,
animation8A4. Original assets validate six bones, flags10 and30 animation frames.
Factory initializes and steps the model once. Update steps animation, adds8000
to initial10000 scale, and explodes only after scale>40000: the seventh update
with the authored inputs. The35-hex lifetime is passed to debris, not a model
timer. Debris uses06065DBC via existing createBoneDebris: resource-owned,
gravity-44, angular mask1FFFFF, null random-vector pointer (nativeFFF defaults),
no impact sprite/bounces, actual final scale48000. Autoscroll is applied after
the finishing handoff as on Saturn. Descriptor vector+10 is copied to rotation;
zero-initialized scratch+E4 supplies the separate debris-velocity impulse.

`garil_gigralyph_hit_effect_test.cpp` passes against original PRG/RAHAB bytes
with MSVC C++17 /W4 /WX and the actual checkout arithmetic header. It checks
callbacks, caller constants, assets, strict scale equality, scroll/handoff order,
nonzero-mode behavior and wrap. No sanitizer run on this Windows fixture.
Full actual Vita compile/link/SELF/VPK passed inbuild/phase2d-20261201; no
reduced dependency headers. The helper is included in the real task TU, but
live damage must invoke it next. Large Update and factory dispatch stay disabled.
This checkpoint is not complete2D.2 and does not request hardware testing.

## Work follow-up — large live damage callback0605C4E4

Implemented normal0605C644 through0605CD0C inside the typed large actor:
group/point hit order, clearing80000/20000, sound70, generic type0 hit particle
(slot0 table index2, scale8000), original reaction timers/position/flags,
special model hit effect, angular-velocity impulse, hit display, signed pending/
cumulative/HP accounting. Unknown impact kinds retain the documented no-impulse
host policy rather than read undefined native scratch.

Form2 resets groups3,2,1,0 then core from060AF900/060AFE3C, stepping each.
Forms3/4 clear group0 bits100/200 and select its variant animation from060AF980;
form3 honors800 suppression and the original quadrant1/group2 and quadrant3/
group1 side reactions,400 flags, controllerFB/FC and names0F/26. Existing native
animation and text services are reused.

Pending display remains engine1000 plus positive signed sum. COMMON thresholds
are read at runtime; threshold decisions signal forms, not victory. Main meter
bits1|8 and auxiliary8 stay native meter operations. Detached meters receive HP
in their own task heap and a copied anchor, avoiding future-form HP/dangling
actor references while preserving the native reward owner. Form4 sets death
flags, sound72, clears four timers, publishes safety0/attack0/dangerF and fills
all enemy altitudes with the current quadrant's dragon altitude (060599D4).
Half-threshold FB=7 remains distinct from death.

The production damage.inc executes in a C++17 MSVC /W4 /WX fixture with original
PRG/COMMON and mocked animation/particle/meter/text services; tests verify effect
order, signed accounting, fresh-hit suppression with pending processing, reverse
animation reset order, side reactions, HP snapshot lifetime and form4 preparation.
Actual Vita TU compile/link/SELF/VPK passed; no sanitizer or hardware test.
The callback is ready for the ordered large Update tail, which remains unbound
pending command/controller completion. Encounter factory stays disabled.

## Work follow-up — command13 native camera binding

Bound06061064 timing hooks to the existing native battle camera services:
attack-camera enable, preset1, reference copy/delta clear, camera world transform
06064DB0 (battleEngineSub1_UpdateSub2), engine-owned m418/m424 pointer binding,
interpolation reset and060621DA default/preset0 restoration. The three original
preset rows at060B4A98 are byte-identical to shared BTL_A3 data060AC478.
The midpoint060739A0(1,1,11) is displayFormationName, not a guessed visual effect.
Ground0605A1C0 argument0 emits native particle type11 through the existing emitter.

Verified+DC is actor DESIRED Z (D4/D8/DC); current body position is290/294/298.
Command13 now modifies the same motion.desired[2] consumed by the common body
spring, not an independent cinematic counter/current-position override. Native
68/6C counters are synchronized with named shared form timers. The actual
CMP/PL at06061082 reloads sound on predecremented ZERO as well as negative;
corrected the earlier helper boundary and added its original-opcode assertion.

Existing original-data command fixture and a new fixture executing the actual
camera.inc pass (MSVC C++17 /W4 /WX). The latter mocks native camera/particle
services and checks preset bytes, pointer/reference lifetime, dragon/body anchors,
181 desired-position increments, unchanged current position, midpoint, signed
61-pass tail,242 ground emissions and native reset. Actual Vita TU compile/link/
SELF/VPK passed. Controller and remaining commands are still pending; large
Update/factory remain unbound. No hardware test requested at this checkpoint.

### 0605C0B6 animation tail (Work 2026-12-01)

`06062096` compares signed previous frame against animation frame-count minus
one (a null animation supplies zero frames). `060620B8` steps groups 3,2,1,0
then core. Morph flag `10` skips the animation tail entirely. Form 1 only
clears fresh-hit flag `40000000`. Form 2 holds reaction animations until group
0 completes, then resets groups in reverse order and core `AFE38`; every pass
steps once. Form 3 bit `800` on group 0 steps only core then group 3. Otherwise
group-3 completion restores unheld side groups according to controller FB/FC,
then core `AFE40`; group-0 bit `100` changes its completion source as authored.
Form 4 normal looping tests group 0 independently. Death flag `80000000` plus
fresh-hit flag selects reverse-group `AF960` animations and core `AFE5C` once,
then continues stepping. `AF9E4` points to group default tables, indexed by
actor model form, not controller F9.

### 0605B7A8 two-source model morph (Work 2026-12-01)

Destination group hierarchy remains model row 0. Native model form `3BE`
selects source A and variant `3BF` source B. `368` weights A; `10000-368`
weights B. MAIN `06013638` reduces signed weights by arithmetic shift two,
accumulates signed short products, shifts left two/right sixteen and stores
low word. MAIN `06013676` accumulates long products before one XTRCT; rounding
individual products separately changes the result. Pose blending skips root
bone. Group translation is `form + mul(complement, variant-form)`, using the
original `AFBAC` table, not a sum of separately rounded endpoint products.
Models/poses come from `AF8B8/AFA44`. The unrolled native loop is represented
by reverse group traversal. Type-1 extra streams contain one normal triplet
plus padding; type 2 contains four normal/color pairs; type 3 four normals.
After morph work (or no morph request), flag `80` clears model bit 1 and allows
form-2 sound 69 on timer `6C <= 0`; otherwise model bit 1 is set. Request bit
10 clears at exit. No hotpoint/form-construction or encounter completion is
implied by this service.

### 06060CA6 command 14 (Work 2026-12-01)

Phase0 tests group2/group1 flags400; unheld sides select AFEB8+20/+1E. Both
held jumps directly to phase4. Neither held locks group0 target flag100000,
requests engine bit2 sorting and plays76, before the common phase0 body which
sets group0 flag800, selects AFEB8+1C and steps groups0,1,2, then plays76 again.
Phase1 steps those same groups and waits group0 completion. Phase2 waits engine
bit20 clear, sets battle mode7, selects +22/+26/+24 for core-side sequence,
steps groups0,1,2 and enters3. Phase3 waits group0 completion after stepping,
then transitions groups0,2,1,3 to AF9E4 defaults over nine frames, skipping held
sides, unlocks group0 and requests sorting. Phase4 runs update-and-interpolate
for all four groups in forward order; signed timer <=0 clears command/phase/
timer and group0 bit800. MAIN06021E04 requires setupModelAnimation semantics;
its hidden hotpoint-only interpolation branch060219F8 is now adapted in owned
code. Native camera and renderer ownership are unchanged.

### 0605D220 command 2 (Work 2026-12-01)

Wait engine2000, text6, phase1, timer68=0, frame3F8=0, duration3FA=20, native
attack camera(center,3C000,0,0). Phase1 increments signed frame first; through
20 it samples sine of `4000000 * frame / duration`, using native 12-bit phase.
Frame21 clamps to20, copies second endpoint and enters2. Phase2 decrements
first, samples through zero, then on negative copies first endpoint and tests
OLD timer68 >=2. Old0/1 restarts phase1 at frame0; old2 zeros timer and enters3.
Phase3 invokes CD20 command completion. Only scales at3C8/3D4/3E0 change;
group3's scale is retained. No generic attack, damage or consumption is added.

### 0605D7AA command 3 (Work 2026-12-01)

Native interpolation at478 is the three-component `sVec2FPInterpolator` service
0606C612/0606C65A (the historical type name is misleading). Start Y488 copies
engine274; target Y4A0 is target-system floor204 minusA000; length4B0=30.
Camera eye local=(0,28000,-3C000), eye yaw=quadrant*4000000, target local zero.
Phase1 updates camera before stepping interpolation. On completion, sound68,
flag80, timer6C=0, phase2; all enemy quadrant altitudes copy OLD engine274,
safeF/danger0 and camera restore run; then engine274 receives current tween Y.
Each group samples a target even above ground, emits type11 with Y=0 if Y<=0,
without jitter, also on finishing pass. Phase2 requests engine sort bit2 then
CD20 command completion. These details are covered by the production-callback
host fixture; actual native service compilation and Vita packaging also pass.

### 0605EC1C consumption command 6 (Work 2026-12-01)

Phase0 waits2000, selects AFEB8 words0/2/4 for groups0..2, steps those then
core, signal6, CD84 camera begin. Eye local=(0,0,-46000); target=(0,-A000,
-28000); eye angles=(-E38E38,4000000,0), angular step=(1EF29,-452D4,0).
Both camera transforms use engine battle center, unlike command13's dragon/
meter anchors. 62182 adds angular velocities before phase1..4 camera updates.
Phase1 reaches86 then route2/phase2; phase2 reaches86 then selects words8/A/C,
phase3; both phases step groups0,1,2,core. Phase3 reaches86 then selects10/12/14,
phase4. At counter65 (after transition check) signal5, sound73, text14 and
three RNG modulo16C16C minusB60B6 angular impulses occur. 84C14 adds impulses
to grid84 and clamps each axis to +/-16C16C. Phase3/4 step groups only. Phase4
holds90 updates then phase6. Phase6 updates camera without angular advance,
clears command via CD20 and leaves engine-owned pointers for controller handoff.
No animation completion or HP shortcut replaces these authored counters.

### 06059CA8 and 06059AAC form state (Work 2026-12-01)

All AFC54 groups/form1..4 retain 1/6/6/6 target count. Group bone counts remain
1/2/2/6 with point layouts [1], [0,6], [0,6], [1,1,1,1,1,1]. Native59CA8
rewrites flags50 from new hotpoint descriptors only: no initTargetable, RNG,
radius update or target storage reallocation. Typed replacement validates the
whole new set before swapping actor-owned deserializers and flags in reverse
group order. Stable native target identities survive the engine traversal.
Native59AAC publishes auto-scroll Z1A8, dragon Y108 and quadrant speeds45C,
using `variantValue - mul(weight, variantValue-formValue)`; it does not round
and sum endpoint products separately. Altitude rows are AFDDC/AFDFC/AFE0C/
AFE1C for forms1..4. Constructor A994 adds signedA9 to3BF to address368 and
writes10000: the morph weight is not initially zero.

### 0605F370 command7, controller F9=1 (Work 2026-12-01)

Every pass sets morph10, advances62182 angles and projects both camera points
around battle center, then620B8 at exit. Phase0 tests OLD timer68 >10; selects
engine230=2,text3,variantFA,new dragon altitude row, reverse-group AF910
animations,sound75. EyeZ=-3C000,targetYZ=0,eye anglesXY=1555555/2AAAAAA,
velocitiesXY=-369D0/-6D3A0; reprojects/binds camera. Phase1 subtracts28F from
weight368, clamps at0, saves auto-scrollZ to backup1B4 when complete; velocityX
29C=mul(weight,-1C71C71), then59AAC. While weight positive, first group3
completion selects reverse-group variant defaults and coreAFE38 once. Phase2
OLD timer >10 commits new hotpoints/flags, weight10000, form=variant and meters
25 then26 at the same live HP address; safe4/danger1, camera restore, clear
fresh-hit flag. All phase2 passes run62140 then620B8. Phase3 sort bit2 +CD20.

### 0605F888 command7, controller F9=2 (Work 2026-12-01)

Morph10 set every pass. Phase0 waits2000; variant=FA,59A1A altitudes before
text4 (variant3) or5 (other authored branch). Reverse group transitions AF920/
AF940 and coreAFE4C/AFE54, sound75; CD84 camera begin. Eye=(0,0,-3C000), target
zero, eye angles=(1555555,2000000,0), velocity=(-369D0,-51EB8,0). Phase1/2
advance62182 and center camera. Phase1 weight-=28F; endpoint saves scrollZ
backup and calls59AAC. Positive-weight first group3 completion selects variant
defaults, coreAFE44 if variant4 elseAFE40. Phase2 OLD timer >10 commits hotpoint
flags,weight10000,form=variant; form4 meter27,safeE/danger1; form3 no meter,
safe4/danger0. Restore camera and clear fresh-hit flag. Phase3 sort bit2/CD20.
620B8 runs once every pass, including start-gate waits; no62140 settle double
step. Full encounter activation still requires the subsequent meter/controller
lifetime trace, remaining attacks and authored result callback.

### 0605FEA4 command7, controller F9=3 (Work 2026-12-01)

The original state-machine instructions match F888 apart from authored start
and default-core choices and the reversion danger mask. Variant4 chooses
AF950/AFE58/text5; alternate return chooses AF930/AFE50/text3. Default core is
AFE44 for4, AFE38 otherwise. On commit, variant4 creates meter27,safeE/danger1;
return form sets safe4/danger1. Start gate2000, camera constants, phase1/2
angular update, 28F decrement, scroll backup, 59AAC, hotpoint replacement and
old settle counter >10 remain identical. No interpolated double step occurs.

### 06060978 command12 turn roll (Work 2026-12-01)

Engine350 supplies duration68; native phase4B4 and increment4B8 use8000000/
duration. q0..3, direction1..5 select codes [0,1,6,2,3], [0,0,6,4,4],
[1,0,6,3,2], [1,1,6,5,5]. Codes2/3 use half duration and two sine phases;
0/1/4/5 start phase2 directly. Code6 zeros increment/amplitude and enters3
for forms2..4. First amplitude positive for0/2/4, second positive for0/3/4,
otherwise negative1555555. Phase1 completion does not write roll that pass;
phase2 completion writes sine(0). Model rotationZ88 receives the native product.
Command only clears when engine400000 clears, including phase3 waits. Duration
zero fails closed rather than invoking host division by zero.

## 2026-12-01: native particle types 2 and 12

Recovered original 06055F18 jump-table entries: type 2 uses quad 060B0248, scale 9999 + random modulo 6666; type 12 uses 060B0590, scale 6666 + random modulo 6666. Both retain animation-owned retirement, zero gravity and one post-allocation scale RNG draw. These are dependencies for the remaining attack/death callbacks, not encounter activation. Original-data host fixture passed with MSVC /W4 /WX; integrated Vita Release compile/link and SELF/VPK packaging passed. Hardware validation remains pending and factory dispatch remains disabled.

## 2026-12-01: original death emitter 06061468

Added the native airborne death-emission helper: one target selection per group, positive world Y gate, velocity XYZ draws followed by position YXZ jitter, immediate type-12 factory call preserving interleaved RNG. Ground-level/below-ground selections consume no effect draws. Original-data host fixture (/W4 /WX) checks gates, count and distinct ordered samples; integrated Vita Release compile/link and SELF/VPK passed. Command 15 and encounter activation remain outstanding.

## 2026-12-01: authored final death command 15

Ported 06061886 using native altitude interpolation (200 updates), camera center/actor anchors, 060AF970 reverse-group death animations plus core 060AFE60, and shared formation dialogue task with original 060B0920 table. Preserved airborne type-12 emission, signed 60 hold (61 updates), periodic 110 threshold sound and camera impulse RNG; desired Z advances 2000 until 280000 before publishing controller F3=FF and restoring the camera. No HP-based victory or progression shortcut. Production-callback fixture with controlled interpolation/camera/task seams passes /W4 /WX; verifies descent, hold, animation order, dialogue, RNG and 320 retreat updates. Integrated Vita Release compile/link and SELF/VPK packaging pass. This is source integration, not scheduler/hardware acceptance. Remaining attacks/controller still block encounter factory activation.

## 2026-12-01: native altitude return command 5

Ported 0605E196: original AFDEC quadrant target plus floor, 30-update native interpolation, variant-specific X velocity, dragon/actor camera anchors and camera offset Y velocity via native FP_Div. Preserved positive-altitude flag clearing, OLD altitude publication to all quadrants before tween output, safe/danger masks for variants 1/2, camera restoration and no-jitter type-11 selected ground emissions including the completion pass. Added typed native +428 camera offset velocity. Production-callback fixture with controlled interpolation/camera services checks both variants, per-pass RNG and completion ordering (/W4 /WX); actual integrated Vita Release compile/link/SELF/VPK passed. Encounter activation and hardware acceptance remain pending.

## 2026-12-01: native projectile trail dependency

Recovered 060595B4: passed velocity plus native scroll, X/Z modulo-222 minus 111 velocity jitter, then masked X/Z position jitter; immediate type-5 factory preserves lifetime RNG ordering. Added original type 0 (AFF8C animation-owned, fixed scale) and type 5 (AFF1C timer-owned, zero gravity) to the existing sibling particle factory. Original-data host fixture checks pointers, modes and ordered RNG; actual Vita Release compile/link/SELF/VPK passed. Shared model projectile 06056308 (Update 0605652E, Draw 06056FA0) remains to be integrated before commands 8/11 and factory activation.

## 2026-12-01: shared native model projectile 06056308

Ported slot-8 model factory, Update 0605652E and Draw 06056FA0 for commands 8/11. Preserves random source offsets/launch angles, 11 growth passes, authored animation switch, launch velocity/acceleration, view-space sphere impact, target retirement and actor +3FD completion counter, dragon-guard bounce with same-pass second integration, signed timers, drawn-hotpoint smoke, terminal five-particle burst and model draw transform. Added a view-space wrapper around the existing native sphere contact service; no change to world-space callers. Production callback fixture checks original PRG task/model keys and controlled growth/launch/timeout/impact/bounce/RNG/hotpoint behavior (/W4 /WX). Updated older projectile fixture mock owner/container types to current production contracts; complete shared projectile/homing/charge regression fixture passes, including negative odd view-contact midpoint. Actual Vita Release compile/link and SELF/VPK passed. Commands 8/11 and remaining controller are not yet connected; factory dispatch remains disabled. Hardware/actual full encounter scheduler acceptance pending.

## 2026-12-01: native projectile commands 8 and 11

Ported 0605E794/060604E0 using shared model projectile 06056308. Command 8 launches four kind-0 shots every seven updates; command 11 launches eight, or ten when actor variant +3BE is 4, kind-1 shots every four updates. Both use group-0 target-0 m10 as source and dragon m8C as target. Preserved actual actor-anchored cameras, pitch velocity cap, phase-2 target switch after old timer >=50, target-before-eye update order, actual completion counter gate and attack masks E/4. Command 8 resets phase timer on completion; command 11 retains it. Production-callback fixtures with controlled camera/factory services cover all counts/cadences/anchors/counters and timer differences (/W4 /WX). Actual Vita Release compile/link/SELF/VPK passed. Remaining attacks 1/4 and native encounter controller still block factory activation.

## 2026-12-01: native falling-object attack dependency

Ported 06057ED4 factory, 060580EC Update and 06058474 Draw: original 3x3 authored location offsets/RNG, slot-8 two-model rows AFE7C/AFE88, descending acceleration/scroll/angular motion, D000 impact boundary, native camera translation/rotation impulses and sound, once-only dragon sphere damage, impact animation before completion test, FAAB sink velocity and distance/signed lifetime retirement. Type-10 dust uses original B03D0 animated quad and 6666 + modulo-6666 scale; dust emission continues through the final retiring pass. Production-callback fixture checks original model/task tables and controlled physics/impact/one-hit/dust/retirement semantics (/W4 /WX); particle fixture and actual Vita Release compile/link/SELF/VPK passed. Command 4 is not wired yet, and encounter dispatch remains disabled.

## 2026-12-01: native falling-object command 4

Connected 0605DCD0 to original 06057ED4 task: signed 110 sound timer and five-update camera impulses run before mode gate; camera stays dragon-anchored; 12-update warmup followed by six 12-update spawns using B0918 indices 5 through 0. Preserved attack/safe/danger F/0/0 masks and 61-update recovery before camera restoration, then native command finish. Original-data production-callback fixture checks actual table order, cadence, pre-gate shake, masks and recovery (/W4 /WX); actual Vita Release compile/link/SELF/VPK passed. Command 1 and native controller integration remain before encounter activation.

## 2026-12-01: final targetable volley attack and command 1

Ported 0605701C monitor/factory, 0605731E targetable child factory, 06057618 Update, 06057E24 Draw and command 1 (0605CE64). Uses all twenty original AFD54/AFD7C mesh/pose rows, native target flags/radius, source-spread motion, player shoot-down, power-of-two retargeting, dragon guard/attachment damage, type-12 burst, four-shot completion, 180 predecrement launch wait and 32-update monitor recovery. Cleared child handles in Delete before host disposal; target retirement is idempotent. Preserved the native variable arithmetic-shift saturation for unsigned counts >=32 (including negative caller counts), rather than substituting left shifts. Command camera rotates YAW at +434/+440, uses actor variant +3BE, and preserves the original zero-offset default path in addition to variants 1/3; volley is spawned after 32 updates and camera restored/command finished after 62 more updates. Shared controller owner/FD fields are typed. Original PRG/RAHAB checks validate all twenty compatible hierarchies/poses; production projectile/monitor fixtures cover growth, launch, kill, attach, burst, shifts, counters and recovery; command fixture covers yaw/default variant/camera timing. MSVC /W4 /WX and actual Vita Release compile/link/SELF/VPK passed. Native large Update/Draw cutover and full controller remain before factory dispatch; no encounter or hardware acceptance claimed.

### 2026-12-01: current form versus morph destination correction

Original constructor 0605A978/0605A98E and runtime reads distinguish +3BE (current model form, initially 1) from +3BF (morph destination, initially 2). Commands 1, 5, 8/11 and the AF980 damage-animation row now read the current form. Earlier follow-ups describing these reads as the destination/variant are superseded. Fixtures deliberately keep the two values different. Command 1/5/8/11 and original-data damage fixtures pass; actual Release Vita compile/link/SELF/VPK passes. Controller and public factory remain incomplete/disabled; no hardware acceptance claimed.

### 2026-12-01: large actor live Update and all-form Draw

Connected 0605B0A2: frame counter and current-form/quadrant target weights; mode-1 authored command dispatch followed by ambient effects; common body/rotation, live damage, animation and morph tail in native order for all modes. Commands 0/9/10 and out-of-range commands preserve native no-op behavior; command 7 selects the controller's authored form transition. Removed initial-form-only Draw gate; conditional light lookup uses the current form row.

Hidden group models still traverse the hierarchy to update view-space hotpoints, without geometry submissions. Lagi handles the upstream unimplemented current-pose hidden draw branch alongside the existing hidden interpolated branch. Scaled current poses retain scale application; unscaled poses retain translation/ZYX only. No upstream edits. Controlled-service fixture checks hierarchy child/sibling order, hotpoint writes, hidden/no submissions, scale selection, interpolation and visible delegation. Original-data large Update fixture checks command dispatch, form/weight rows, common-tail order, frame wrap and failure containment. Both pass with MSVC /W4 /WX; actual Release Vita compile/link/VELF/SELF/VPK passes. Encounter controller is still incomplete and public dispatch remains disabled.

### 2026-12-01: controller command-completion and final signal gates

Ported 06055326 for all controller forms: command-in-progress waits; form-1 consumption-to-command-7 chaining; authored F5/FB..FF/F8 resets; current-form handoff from FA; turn intervals 135/60/57 with exact selective counter resets. Ported initial form 0605435C signal-7 command-13 ownership and 06054210 final wait, clearing turn counters and retiring only on F3=FF. These methods are prepared on the construction owner; public dispatch remains disabled until intro and active-form decisions are complete. Strict original-PRG-backed controlled-service fixture covers all forms/F5 branches, command waits, player-turn/intro gates and nonfinal versus final signals. Release Vita compile/link/SELF/VPK passes. No hardware acceptance.

### 2026-12-01: first-form controller and consumption selection

Ported 06054434 with native signal priority, intro/player-turn/ready gates, FB/FC/FD decisions, route-1 small actor request, command 1/2/3/4/5 scheduling, original engine mode 7 versus 9, and intervals 135/75. Signal 1 first returns altitude when FB=2/3, then schedules actual command 6 consumption and F5=3 before completion chains command 7; HP comes from COMMON 00201862 and FA=2. No artificial victory. Strict original-PRG-backed fixture exercises all tested FB/FC/FD combinations, gates, both signal paths, interval and selective turn resets. Release Vita compile/link/SELF/VPK passes. Public encounter dispatch remains disabled pending remaining controller forms and authored intro.

### 2026-12-01: second-form controller and authored movement table

Ported 0605470A with signal-2 transition/COMMON 00201872 HP, FE-owned return transition, FB 2/3 altitude/falling-object attacks, FF/FC and native turn-word gates, projectile command 8, dive command 3, and command-12 movement coordination. Uses existing battleEngine_initiateEnemyMoveDragon with original AEF34 direction sequence 4,1,1,3,5,2,2,3 and sentinel 6 restart; durations 45 for directions1/2 and 60 for3/4/5. No random replacement. Strict original-data controlled-service fixture checks every table index/sentinel, signal priority, current-form handoff without overwriting FA, exact counter resets and interval/quadrant/count branch combinations. Release Vita compile/link/SELF/VPK passes. Controller intro/forms3/4 remain; public factory disabled.

### 2026-12-01: third-form controller

Ported 06054A84 including side-animation command14 priority before the intro gate, signal3 final-form transition, authored FB/FC cycling and F8 dwell, FD-owned attack decisions, form2 return transition, and exact random threshold branches 1999/3333/4CCC/A666/B333. Forced moves reuse the native service with durations90/120; commands1/8/11/12 retain the original quadrant cases and selective ready-counter resets. Strict original-PRG-backed controlled-service fixture covers threshold endpoints, all quadrants, side-animation priority, dwell decisions, native RNG count and transition ownership. Release Vita compile/link/SELF/VPK passes. No public activation before final controller/intro completion.

### 2026-12-01: final-form controller attack and death selection

Ported 06054ED2: signal4 schedules authored command15 in engine mode2/controller mode5; it does not retire actors or claim victory. Early phase uses original AEF34 movement with 60/90 durations and FF cadence, then native command11/8 quadrant choice. Later FB-controlled phase retains signed F8 dwell, exact random threshold ranges, native forced-movement service and ready-counter writes. Strict original-PRG-backed fixture covers all movement-table entries/sentinel, cadence/quadrants, random boundary values, dwell escape and death-signal priority. Shared movement form2 regression passes after duration parameterization. Release Vita compile/link/SELF/VPK passes. All four active-form decision methods now exist; authored intro and scheduled controller integration/lifetime audit remain before public activation.

### 2026-12-02: authored intro checkpoint and current handoff

Ported controller intro06055774: original camera-task cancellation, engine mode2 readiness gates, target rotation, native formation dialogue at060AEFC8, entry-index handoff to the small actor, pitch/zoom progression, native restore and formation-name display. Camera references use engine-owned418/424 storage. Strict original-PRG-backed controlled-service fixture and actual Release Vita compile/link/VELF/SELF/VPK passed. This intro method is not yet called by the controller's scheduled Update; public factory stays disabled. Current handoff now replaces the obsolete starting snapshot and lists scheduling/lifetime audit, Lathum audit and boss results/progression as remaining. No hardware acceptance or completed2D claim.


## 2026-12-02 controller scheduling and lifetime follow-up

4a3c49c connects 06054122..0605426E before original debug tail: count increment at 06054138..3C, modes0/1/3/4/5, form branch 0605419C..DE, readiness predicate 06064A42 (TST #20 engine flags). Original factory 060540E4..EE writes engine quadrant to controller F7; now seed typed F7 too. Count is published before any host fault return or final retirement; unmatched native modes/forms remain no-op. See src/integration/lagi_gigralyph_controller_update.inc and tests/garil_gigralyph_controller_update_test.cpp.

1f17e50: parent-before-child scheduling in src/integration/lagi_task_vita.cpp means a naturally finished child is still linked for parent observation before second-pass disposal. Intro now checks actual linked child before reading entry index or finished bit, fails closed on a missing child instead of dereferencing an expired work area or skipping the intro. Registers concrete dialogue disposer. Engine-owned camera vectors remain unchanged.

04093f2: moved monitor 0605701C from controller child to actor sibling beneath NPC8 because host fault cleanup marks the resource subtree finished while leaving controller activity live. Old monitor could continue Update/Draw with actor and VDP1 data retired. Monitor child projectile ownership and factory RNG unchanged. Actual factory source split into lagi_gigralyph_volley_spawn.inc to permit focused fixture; existing full volley fixture stub updated. Prior actual Vita Release build applies to d48694e; these changes still require full build. Three isolated C++17 ASan/UBSan fixtures passed and exact source/test blobs verified. Still audit target registry/cursor/laser retirement, meter/reward and fault paths before activation; no full scheduler execution or hardware claims.


## 2026-12-02 target backing and retirement audit

Original 0606632C sets 40000 hex and requests sort only outside player turn (06064A20). At 06066C90..06066CEE the target overlay decrements enabled count at 06066CB6..BA and clears state/distance/target pointer at 06066CBC..C4, before the player-turn gating at 06066CF0..06066D38. This is not a reason to defer native registry retirement or force a mid-turn reorder; host cached target consumers must tolerate the cleared entry. All authored form1..4 rows in 060AFC54 preserve counts 1,6,6,6 and disabled bit1 only at group3 point0. Existing in-place flag replacement is appropriate for those tables.

bfe61e5/81c7049 allocate trivially destructible, aligned target records and position arrays on the battle overlay task heap, whose drain follows child disposal in lagi_task_vita.cpp. Cursor, laser and gun borrowers can observe the retired bit after actor/projectile deletion, without dangling position storage. Do not reuse retired records within the overlay. Costs: storage retained for each volley projectile until overlay teardown; full memory and scheduler validation outstanding.

b4f4703: global linked-task lookup (read-only traversal) for borrowed dragon meter handles and controller intro dialogue cancellation; no natural completion/reward bit changes. 9f6639e: native generated homingLaser.cpp root skips null/retired snapshot entries while retaining original timer/index and repeated slot0 behavior. Existing homing laser task itself tests 140001 hex (includes 40000). Keep gun selection and camera audit separate. Actual standalone C++17 sanitizer fixtures and exact CMake transformation passed, but no new full Vita build or actual scheduler run; updated full volley test not rerun. Factory disabled.


## 2026-12-02 source activation and current acceptance boundary

User reports successful Vita build following 94d73f9; no exact local HEAD/log supplied. Remote 7086f2c is artwork-only and preserved. 176109b: gun root checks active/live selected and adjacent slots; engine gun camera/selection and laser mark paths tolerate cleared slots without reorder or retarget. Last valid camera point retained after shot commit; before commit invalid selection cannot consume energy. ab2176f: fault containment restores boss camera only for active cinematic mode/intro phase, flag800 and engine418/424 pointer use, then cancels linked intro and NPC8 subtree once. This ownership check is a host failure-path heuristic, not original gameplay. No completion signal on fault.

077532d: original data at 060AEEC4 = 060AEDC8, row words {06054078,0,1}, next row factory0. Azel battleEngine_UpdateSub1 passes arg0 from row+4 and arg1=row index0, mask only gates invocation. Original factory saves R5/R6 at 06054082/84, stores +64/+18 at 060540AC/B4. Native wrapper records both, validates sole authored row, subbattle0 and engine turn task; invalid metadata holds activity via failed controller. CMake bridge connects 06054078 for native builds; 060629FC Create_BTL_A5_2_env is untouched. NPC slot8 owner Delete provides release rather than adding another decrement. Actual PRG SHA256 verified. New target snapshot, fault and factory tests passed C++17 ASan/UBSan; exact gun/engine and overlay dispatch transformations tested via cmake -P against supplied Azel; blob hashes checked. Full Vita compile and runtime execution of these latest commits not yet performed, and remaining Berserk snapshot consumer audit, actual scheduler cleanup, meter rewards and memory validation stay open. Source activation only. Next 2D.3 Lathum then 2D.4 result/return, no intermediate hardware test.

## 2026-12-03 — hardware correction 2D.2R: Metabolize -> form 2

Vita report: Gigra is consumed in Metabolize, large boss disappears, flight continues indefinitely without combat. Arena gradient also missing. Supplied log lagi(20261203-151628).log: frame12720 heartbeat117 tasks,138 submissions,223 material models, later frame12840 heartbeat62 tasks,103 submissions,78 material models; battle mode4 and RBG0 remain active. NativeResourceInventory generation8/models24 remains unchanged; these are material/task counts, not definitive proof of resource-subtree deletion. No [GarilGigralyph] line in capture. CMake shipping definition and upstream PDS_Logger.h establish PDS_Log no-op; absence is not evidence of no fault.

- Original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1d9114ef48578; COMMON.DAT SHA256 c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3. Original command6 publishes F3=5 at phase3 timer65; phase6 clears F1; controller mode3 sees zero command with F5=3, dispatches command7/F5=4. 0605454C/E seeds controller HP from COMMON00201862 (0), 0605F7DA and 0605F7EE call 0606B764 for entries25/26 and store handles+10/+4C0 directly, no old-handle-null requirement. COMMON00201864/6C both 2500. Gigra damage can independently publish signal1 without large actor meter retirement. The prior host guard (meter || auxiliaryMeter) was therefore a reachable incompatibility; actual Vita failing operation remains unknown. Do not infer it solely from the log.
- 86eb0e0 removes that guard in first form transition and safely retires superseded live meters before new factories write shared HP. Null is acceptable, unlinked/finished/deleting handle is dropped via linked-task lookup without accessing meter state; live borrower gets existing releaseFormMeter snapshot of HP in meter task heap, copied anchor, null actor position and bit8 (retire). Never synthesize bit1 reward, preserve pending authored bit1. Detach allocation failure remains fail-closed. This is host lifetime containment, not an extra original gameplay event. Existing damage/reward path and later form transitions otherwise unchanged.
- 223e71f makes [GarilGigralyph] controller handoff, large actor phase/signal/form transitions, consumption event and failure-stage diagnostics persistent in shipping builds (platform::logging::writef, no per-frame logging). First failure labels form2.grid/altitudes/transition-animation/motion/idle-animation/core-animation/hotpoints/old-meter/meter25/meter26, frame.command/ambient/pose/damage/animation/morph and draw errors. Retains original update order and fail-closed controller. Moved superseded-meter wrapper to separate include so existing damage fixture doesn't acquire scheduler dependencies. Updated standalone transition and large-update fixture seams.
- d098957 adds combined controlled host fixture invoking actual command6, controller form1/completion, form2 transition and linked-meter wrapper includes. Verified exact five included source blob hashes c8124e7421e30f9ab719710faa9a4bc1e422e9a4 / 66cb41fe749a9d1894c156e173062d85ff27bd7e / 5c9f400a48eb49450e9bf54c6113fce3f361a328 / 5a82419eacf5e93e3e8890bdcbdbff6ed1255459 / 198563a4634de2dffdd05aceb813b33d1d675d19. New fixture blob5563deb93ec19f8f6249cfa6229908c14a87b63c. C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie host run passed against actual PRG/COMMON, with controlled engine/meter/hotpoint/animation/camera services and minimal copies of unchanged arithmetic/type declarations. 350 command6 updates, one consumption signal, 126 command7 updates in successful cases; absent/live/pending-reward/unlinked old meter cases reach model/controller form2, HP2500, safe4/danger1, camera restore and engine attack-completion flag, turn60. Injected detach and hotpoint failures stop before factory allocation and completion. Separate original-opcode-backed meter test passes 256 flag values and null/stale/allocation-failure cases; exact two tested blobs verified. This is not full scheduler, real morph, live damage, particle factory, target registry, actual meter Update or GXM execution. Standalone updated transition/large update fixtures not rerun at this checkpoint, no VitaSDK full build or Vita acceptance. Do not mark actual symptom resolved.
- Next 2D.2R.3/4: arena gradient trace and implementation separately. Hardware register evidence CCCTL0152 SPCTL1423 BGON001A RPMD2 PRIR3 PRISA0405 PRISB0507 SFCCMD0008 CCRR0; RBG ratio priority-mask fallback reported during entry. Original environment functions around060622E4/06062678/060627B0/06062954/060629AE and coefficient color table060B0FF8. Trace LCTA/LNCLEN/KTCTL, VRAM/CRAM source and line color composition, including VDP1 sprites/environment meshes; current coefficient decoder loses bits24..30. Do not invent gradient/fog. Keep B.2B evolution framebuffer work deferred, production result dispatcher inactive, no intermediate hardware request until correction checkpoint ready.

## 2026-12-03 — 2D.2R.3/4A boss arena coefficient line color

Original-data trace of BTL_A5_2.PRG (SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578) and 1ST_READ.PRG (2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6). Pinned Azel gitlink 4cebb24b91ed1499b8754cf992c2fc90dbfb044d; exact BTL_A5_2_env.cpp blob 6617ef533ebc2cc7fc1bbf7674cd5e4b45e8e2a8 matched supplied source. This is coefficient-indexed line color, not opacity. The original function names in Azel use Alpha but must not be interpreted as alpha values.

- Overlay 060622E4 init: original RBG config at 060B1710 includes command 2B=1; MAIN06033C20 dispatches this at 06034094..B4, register E8 LNCLEN bit4 (RBG0 insertion). Upstream setupRGB0 lacks this case and calls it BKEN. Rotation A config060B176C and B060B1780 both contain 1C=1,1F=1. MAIN060342D0/06034432 command1C sets KTCTL bit4/12 (coefficient line color); command1F sets coefficient enable bit0/8. Upstream rotation setup lacks 1C. Authored bits combine to 1111 if other KTCTL bits zero. Overlay060623BE..D4 sets VRAM2A400 word0400 and LCTA word address15200; mode1 RGB555 CRAM source at 060B0DD8 -> byte0800, 0x200 bytes, selects CRAM color indices0400..047F. Original 06062504 command2C=1 at 060B17F4 enables sprite color calculation (CCCTL bit6), not sprite line-color insertion bit5. Do not infer sprite line insertion from CCCTL. Original first separate palette DMA at06062308 target25F00C00 versus upstream getVdp2Cram(000), a separate fidelity discrepancy not changed in this checkpoint.
- 06062954 scans 0x1A8 entries until first nonnegative, computes 0x143 minus remaining count, copies successive bytes from table060B0FF8+200 forward (06062990/92) into bits24..30 of all remaining words, preserving bit31 and low24 via mask80FFFFFF. If no nonnegative returns143 unchanged. 060629AE scans to first negative, copies from fixed table+200 backward (060629E0/E2) starting at first negative entry and moving backward to index1, never index0. If no negative/no data, no write. Upstream A path reads in reverse order; B indexes by j rather than fixed origin. Every reachable original source byte is <128. Origin index63, prior byte127; original palette at0800 has RGB555 values including index1 D79D, index63 8000, index65 EB5F, index127 8000. No invented gradient or palette.
- 44255d6: arena-specific generated CMake adapter native_garil_boss_line_color.cmake; restores both byte sequences and missing register bits, with exact-once source anchors, native build only. No extern/Azel edits or unrelated environment changes. Header fff6801e2b9ca7ba2b04ad78f21770ffd513658a; adapter 0d5852cc61cee65b2940f0afea0d81a6d88195d3; test e98d28086e3392c57a3c6ea4f2c49174601ebcf5. C++17 -Wall -Wextra -Werror ASan/UBSan host fixture passes both original PRGs, opcode and literal checks, all 425 possible scan boundaries with and without table (850 scenarios, two 512-entry arrays including untouched tail), 2048 palette-bank/index combinations. Actual adapter applied with cmake -P to exact pinned source; matching blobs verified. No Vita compile.
- 72cea97: Vdp2SpriteColorState captures LNCLEN/LCTA/CCRLB/RAMCTL in existing frame snapshot, event-only VDP2LineColor log records state transitions with KTCTL/RPMD. New vdp2_line_color.h CPU oracle decodes seven-bit index independently of invalid flag (32-bit only), selects palette address from LCTA table and resolves native RGB555 in CRAM modes0/1, normal noninterlaced y0..223; unsupported returns false. Header8e91f90a5f16aef82a19e0bc1583fcbc21dfc679 and testda11fc2345fc16ee56aa93a6759969e0b16b9bb8 exact tested blobs. Host sanitizer fixture passes all128 original arena palette words, 256 sign/index combinations with VRAM wrap, all64 insertion masks and all8 RPMD/parameter combinations, per-line table and mode0 mirror/rejection cases. No GXM surface or shader change yet; coefficient rows remain RG32F scale/invalid as before. Register capture only active consumer.
- Hardware rules (Sega VDP2 manual sections 6.4,7.1,11.3,12.1; https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p06_40.htm ; p07_10.htm ; p11_30.htm ; p12_10.htm): line-table address word supplies upper four bits of 11-bit CRAM index, coefficient supplies lower seven when enabled. Manual specifies RPMD2 line color from A even when B geometry selected; B's own scale and invalid bit remain separate. Implement according to manual unless Saturn reference contradicts; do not assume B geometry means B color. LNCLEN inserts as second image only where enabled layer wins priority; CCCTL controls actual calculation. Original arena runtime CCCTL0152 additive, not extended/destination alpha; sprite priority/mode and NBG1/3 must remain separate. Original RBG0-only insertion cannot justify unconditional tint of VDP1 meshes or post-composite HUD. Existing shader ignores selected B invalid bit (also ordinary mode invalid) and must be audited separately before changing accepted coverage; original B table authoring and RPMD2 A-source rule need live capture comparison.
- Next 2D.2R.4B: integrate metadata into both optimized row and raw/per-dot coefficient sampling with exact native addressing; keep invalid/scale independent. Resolve line-color using same published VRAM/CRAM, frame state, and exact screen coordinates; perform RGB555 add/ratio at top-image composition only, retain RAW RBG0 for sprites/NBG1 color calculations, no full-frame postprocess. Preserve existing GPU/CPU bandwidth and non-line-color paths. Assess NBG3 mask readiness and NBG1 per-dot additive ordering (late UI blend against already composed lower layers is not generally raw second source). Do not claim visual parity without reference capture and full Vita build. Pinned upstream source has other unrelated omissions; no extra palette/lighting changes here. 2D.4B.2B evolution remains deferred.

## 2026-12-03 — 2D.2R.4B/C: live Neptune RBG0 line-color route

- fecfb5a wires the actual production RBG ratio shader and GXM uniform/sampler bindings. Correction to 72cea97 CPU oracle: coefficient and LCTA table words are little-endian native work-area writes, but CRAM palette data is big-endian disc DMA (existing neptune_rbg_palette_lut.inc reads readVdp2Be16). The decoder and test now match that mixed representation. No palette modification.
- Decision: avoid altering the RG32F row texture, existing rotation shader variants, or resolved RBG0 alpha. Resolve the line-color index directly from the same published raw snapshot in the final RBG ratio shader. Reconstruct the *resolved native texel* centre (352x224), apply identical inverse X scale, coefficient accumulator, wrap, KTAOF and per-dot addressing rule as vdp2_rbg0_f.cg. For RPMD2 use A's line-color selector even on B geometry; A/B-only modes use selected parameter. Mask invalid bit independently. The shader reads three raw texels when RBG0 is top: coefficient word, LCTA word (constant or per-line), selected big-endian CRAM word. Both optimized row and general per-pixel projection paths remain unchanged; the same line-color source works with either. No extra render pass, GPU surface, upload, cache invalidation or sampler count. This does add eligible-pixel texture work in the final pass; no claim of unchanged FPS until hardware profiling.
- Eligibility: existing full-resolution native RBG ratio compositor, RBG0 enabled and raw snapshot ready, LNCLEN low6 exactly10, NBG0 absent (sampler3 reused), RGB555 RAMCTL modes0/1, RPMD0/1/2, relevant KTCTL low five bits exactly11 (enabled 32-bit scale coefficient plus line-color flag), finite coordinate uniforms. Other line-color configurations (including RPMD3, non-RGB555, sprite/NBG line insertion or 16-bit coefficients) not supported by this new route; they retain previous composition. Diagnostics retain original raw views. RBG0 only uses inserted line color as second image when it wins priority and is visible; higher-priority VDP1 uses raw RBG RGB when calculation selected; no unconditional mesh/UI tint. Current capture has VDP1 direct-color priority5 above RBG0 priority3, so the background correction does not establish the separate environment-mesh effect reported by user. NBG1/3 retain their existing late priority/matte path; general NBG1 raw-second source composition remains outside this scoped change.
- 8d876ae reuses one eligibility helper for shader binding and a narrowly gated battle cinematic-matte exception to the existing priority-mask sentinel rejection (Camp exception unchanged). Existing draw order: world resolve, NBG1, cinematic matte, NBG3. Added finite fallback log showing text validity, matte presence, mode and LNCLEN. Old hardware log had four mask fallback messages near entry then actual VDP1SurfacePriority samples, so the compositor was not permanently disabled. New exception is source-level, not hardware verified.
- 6dd6dc6 extends regression fixture. Actual shader text stripped only of Cg semantic annotations executed with host vector/texture shim and original BTL_A5_2.PRG (SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578), C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie. Passed 737280 mode2 line-color cases covering every 7-bit index and sign bit, selected X/Y positions, zero/nonzero DKAx, three inverse X scales, sprite priorities/ties, holes, add/ratio; 524288 non-line-color cases covering all three priorities/presence/ratios/op selections and independent top/second-source sort oracle. Updated CPU decoder fixture passed original palette, insertion masks, per-line and wrapping/mirroring and unsupported mode tests. Exact tested blobs: header56edf91819302149006c1e84669b1b6235d388cf, shaderb9e5e31e529c50d7f9dda204fdcf24df4d811797, fixtured93eb4d726d96b37523bd5cf0c1da19ef5f8ff32, decoder test406b7fce98fe4ccac88fa528a731f5b2e4d60f91. New PS1 host runner and updated existing shader reflection fixture (two float4 uniforms); PSP2CGC, full Vita compile and real GPU execution not available here. Existing separate ratio test was adjusted for signature, not independently rerun. Host tests do not establish exact GPU FP rounding, resource reflection, visual parity or performance.
- Next 2D.2R.5 hardware correction gate: build current branch using unchanged world_garil_profile; verify boss entry logs [VDP2LineColor] and [RBG0LineColor] active=1 (KTCTL A/B line enable, LNCLEN0010); compare floor and sky vs Saturn camera matched, check mesh lighting separately, matte/text/radar, normal combat/Metabolize form2 completion and subsequent targeting/attacks, log [GarilGigralyph] event-only handoff/fault labels, ScenePerf timings. Test prior field/Camp for unaffected composition. Do not require full boss victory/evolution yet: result dispatcher still inactive and six of ten growth services present. If color missing or mesh mismatch, trace live regs, original palette DMA destination discrepancy and native mesh lighting rather than post-tinting. Evolution 2D.4B.2B remains deferred until correction checkpoint accepted.

## 2026-12-03 — 2D.2R.6A: repeat damage after meter retirement

Hardware capture lagi(20261203-222021).log at f76fb91: lines5067..5128 command6 then7 complete; actor frame2639 modelForm2, HP2500, meters1/1; frame2640 command0. Line5249 actor frame3549 form/modelForm2 command0 signal2 HP2381 flags60800000 meters0/0 failure frame.damage; line5250 controller containment. Thus the earlier Metabolize meter replacement is hardware-confirmed, but the later encounter still fails. The log does not identify the precise earlier damage events or the exact sub-branch inside updateDamage. The repeat-hit scenario is a reproducible source defect consistent with the reported state, not yet a hardware-proven cause of the specific failure.

Trace against original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578, COMMON.DAT c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3. 0605CB30..3A OR2 into actor+10 meter byte31 on fresh hit; 0605CB3C..60 engine1000 and pending>0 gate; display then clear at CB64..72. Form2 0605CBEC..CC26 compares cumulative signed +EC to COMMON00201862 (zero), OR1 then8 into main meter and OR8 into auxiliary, writes signal2. Original does not clear the actor handles in this routine. Forms1/2/3 thresholds 0, form4 600; HP entries 1000/2500/2500/3500 remain authored, no synthetic threshold. Controller 06054734..5C checks signal2 ahead of normal turn-ready gate and schedules command7, destination4. 0605FE02/14 and 0606043E/50 allocate/store entry27 on variant4 only; form2/3 switches retain existing ownership. Original meter task consumes reward bit1 and clears it, bit8 drives shrink/retirement; native adapter must not re-award after ownership transfer or dereference an expired task.

d02ca49 makes retirement idempotent for each known slot/ownership epoch. An absent handle is accepted only after successful damage retirement of that slot. A fresh hit after retirement still runs native effects, accounting and display gate; repeat threshold signals remain intact, no reallocation/reward bit resurrection. Reset both ownership flags after factory25/26, reset main after factory27, retain flags on form2/3 switches without replacement. Genuinely missing meter and detach allocation errors still fail with specific damage.refresh-meter, damage.retire-main or damage.retire-aux labels. No renderer, camera, threshold, reward arithmetic, result or upstream source changes. Existing releaseFormMeter copies HP to meter-owned heap before dropping actor handle.

Original-disc-backed live damage fixture compiled with g++ C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie; passed original assertions plus repeat pending display (no duplicate reward after consumption), controlled two-hit 100+19 case giving observed HP2381 and signal2 with exactly one detached HP per meter, missing meter and allocation failure. 100+19 is a constructed test, not a reconstruction of exact hardware hits. Verified exact remote blob hashes: production 7a598458699e1d9fdf31239050cb99b6c6e16c9d, fixture 0fd513680070607255cc7ac63ef77cba7b3103c8; dependency headers 6f72fd12eec5cc26c46c0aa834e2e4bdd79e8038, 3484ba9c88c324c58a12d2a1ccc8592a602e8267, dcff77330f6b80e55c6c3a6cf72cf7fe0b23c771. Form-transition1/2/3 and combined Metabolize fixtures adjusted for new ownership fields/assertions; not rerun in this checkpoint. Full Vita build and scheduler/hardware acceptance pending.

Next 6B original position/rotation/altitude/camera handoff, 6C original meter/damage indicator projection, 6D actual live LNCLEN0012 (RBG0+NBG1) not prior exact0010 gate; line4698 active=0, lines4704..4714 matte fallback, preserve real bits and correct layer semantics; 6E ceiling light-beam texture/mesh submission trace using Saturn reference. Mesh coloration accepted by user; do not change lighting. 7 combined hardware gate; growth/result work stays deferred.

## 2026-12-03 — 2D.2R.6B: separate authored pitch from positional velocity

Hardware symptom at f76fb91: Mobile Form initially outside the view following command7, visible on quadrant change. The later damage fault is tracked separately (6A). Saturn comparison shows no corrective quadrant change is required at the first transformation. Fresh trace against mounted original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578 using archived SH2 disassembler. Actor+29C is NOT linear velocity. 06059DEC: actor+74 anchor, desired +D4/D8/DC, position +290/294/298 (literal pool 06059FC2..C6), linear velocity +8C/90/94 (anchor+18/1C/20), spring028F and damping3333. World center + local, then animated root +2A8/2AC/2B0 and Y bob +2C0. 06059FDC: engine center rotation +18/1C/20 plus actor+29C/2A0/2A4 (literals 0605A13E/140/142) -> desired angular values; current rotation +80/84/88 and angular velocity +B0/B4/B8, spring0CCC/damping3333. No change to authored angular/positional spring recurrence. Original 0605AFAE..C4 initialization writes +29C=0; existing default rotationOffset=0 matches.

Confirmed three incorrect writes in typed production callbacks:
- Command3 0605D850..54 (literal0605D8AA=029C) clears pitch offset. Old adapter cleared X velocity.
- Command5 0605E270..288/2AC..AE (literal0605E29E/388=029C; 0605E2A8=FE38E38F) sets pitch offset -0x1C71C71 for modelForm1, zero for modelForm2, otherwise unchanged. This is -40 degrees in native 28-bit angle representation, not a translation.
- Command7 F9=1, 0605F60C..676 (literals 0605F704=0368 weight, 0605F706=028F decrement, 0605F70E=029C output, 0605F718=FE38E38F and 0605F71C=06035644 signed multiply). Both positive and zero endpoints write weighted pitch offset, not velocity. Previous code injected ~-29 million raw units into the positional spring on early morph frames. 0605B0F2..FC calls position06059DEC then angular06059FDC immediately after command handler. This makes the observed large sideways displacement a credible direct consequence. Hardware confirmation still pending.
- Checked command12 06060C66..6A / literal06060D14=0088: writes actual current roll, correctly mapped in existing code; leave unchanged.
- Command7 camera center offsets/angle integration at 0605F386..426 and 0605F508..5C8, angle velocities, 0605CE38 bind, 06059AAC authored auto-scroll/dragon altitude/speed interpolation and 060621DA restoration retained. Original 060621DA calls 0608465C/060845FA then copies grid+134/140 to +E4/F0 and zeros +108..11C. Existing restoration path matches these operations at source level; no new forced camera target, teleport, arbitrary offset or visibility changes. Hardware camera/framing not proven by these checks. No mesh/light/renderer changes.

b769443 corrects these four assignments (two branches of command7 plus one command3 and two model cases command5), updates four fixtures. Actual production command7 include and expanded form_transition1 fixture compiled on host against original BTL_A5_2.PRG, exact original dependency headers; 101 morph updates assert independent fixed-point expected pitch, unchanged linear velocity, actual positional spring+angular callback with neutral position: X local/world/anchor/velocity remain zero. Existing 126-frame transition/timer/animation/meter/restore assertions passed. Negative control replacing only the two command7 field assignments with old motion.velocity[0] fails on first morph update (assert unchanged velocity). Commands3 and5 production include fixtures also pass with nonzero sentinel linear velocity and untouched Y/Z angular offsets, existing controlled-service checks retained. Host C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie, existing fixture misleading-indentation and unused-variable warnings suppressed as needed. Exact tested blob hashes verified (13 files) before lease update: command7 8429aae8e73933c4b1ec4ce9bc7626a3734960b8; fixture acb958602678702f04aacd6b5923eb1df530b6ad; command3 88ee02ee3dbf8609f4e124a98e2b558b7b6891e4; fixture 5ce3ae93805c240e2b4e5f6db7ae2577ee9c7189; command5 d2d26c9fd26da38db72142e6abe8a90e15d9175a; fixture 630bb33b3b57166474d4279891186ba183147fe6; pose_runtime 7497e72d0b9a7c7e9b8f09459f0bd84d9c965b52. Combined Metabolize fixture updated to use rotationOffset and assert zero endpoint, not rerun at this checkpoint. Full native Vita compile, real camera/projection and combat scheduler remain unverified.

Next 6C investigate initial life bars and damage numbers against original meter factory/draw and Saturn capture; 6D support actual LNCLEN0012 without dropping NBG1 semantics; 6E original light beams; 7 combined hardware acceptance. In 7 explicitly verify framing at form2 handoff without quadrant correction, damage continuation, command3/5 positioning, ordinary camera/quadrant movement. No hardware test requested until remaining corrections ready.

## 2026-12-03 — 2D.2R.6C: damage-number projection and meter audit

Reviewed actual Vita and Saturn video frames (Lagi capture 24..118s, finer 60..75s; Saturn capture 25..130s, finer 36..68s). Original Saturn hides initial Gigralyph form0 damage indicators (e.g. 42..58s); after the authored emergence (62..68s), red numbers and life bar appear at 72..80s. Later Mobile Form gauge visible at 122s. Vita Mobile Form gauge/digits visible at approximately 116s; earlier indicators do not reliably match reference. Do not force persistent gauges, bypass controller form gates or infer exact equal encounter ticks from differently paced recordings.

Fresh SH2 trace from original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578 and BTL_A3.PRG SHA256 8812fb0e3991c718f4025409f909ea0afd5b792d8caf40f9f6d3acb054031680. MAIN06030CF6 stores separate width/height projection words to R4/R5. A5_2 06065AAC..E4 and A3 0605BE14..4C pass stack word0 to X divider, word1 to Y divider, then apply authored clipping. Pinned Azel battleDamageDisplay.cpp (blob651685d9560e066646e4ca19f2a3c4386a5a7455) incorrectly copies both projection words but uses heightParam[0], which is width, for Y. c50d476 fixes only this source adaptation, reading projParam[1] for Y. Existing near/far and screen clamps, digit size, color, task timing and draw order unchanged. Not a camera correction or global projection change. Same original call sequence in A3 makes shared correction appropriate.

A5_2 06065704 and 0606576E factory paths (aggregate world anchor transformed by current matrix vs direct target position for individual hit), 06065BA0 format/mode (8x11 vs 8x16; mode1 grows from 0 height), 06065D76 draw, 06065974 packet emit checked. A5_2 mode1 table060BA524 120 bytes identical to A3 060B1F04; mode0 060BA59C 120 bytes identical to A3 060B1F7C; colors060BA614 32 bytes identical to A3 060B1FF4. Shared digit CTRL1001 PMOD048C, SRCA/COLR/size and GRA are already supported by existing emitter. Do not replace assets. Meter task descriptor060B3668 -> Update0606B878, Draw0606BAE4, Delete0606BD2E; factory0606B764 reads COMMON0020179C+8*index, width cap50, 30-tick refresh via bit2, bit1 reward and bit8 retirement. Original 060586E4..06058702 gates small factory on F9=1, 06058EAE recreates meter23 on lethal form0, 06058E6A..80 refresh only F9=1, 06058F08 calls aggregate digit display for later forms; current small actor preserves these rules. COMMON23 HP800,24 HP1000,25/26 HP2500,27 HP3500; no changes. Original gauge colors060B3692 (20 bytes) equal existing ten RGB555 entries. Border table060B36CC pointers identify left060B36A8 (SRCA0AF8), right060B36C0 (0B00), center060B36B4 (0AFC), COLR2ED8 SIZE0108 PMOD0088. Existing shared meter code uses those same values, draws current/background and three border packets. No proven meter-specific visibility root cause in current log; do not claim projection change alone resolves bars. Existing LNCLEN0012/matte fallback in 6D remains relevant hypothesis.

Host verification: generated actual pinned upstream projection callback through new cmake/LagiBattleDamageProjection.cmake and tests/battle_damage_projection_fixture.cmake; compile tests/battle_damage_projection_test.cpp g++ C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie. PASS 2250 independent-scale/clamp/depth/digit-height cases against independent oracle. Old X-scale-for-Y negative control aborts on assertion. Exact remote tested blobs module3d6205c98ba448452c82abb5d1232be7e3c1d8cc, fixture5fbd1d163776daddaed96045f49e6f8b04365baf, test65373f6d247bc303bd2ee951ca5dad01a5452fab. Pinned source blob independently matched supplied Azel archive and connector. Host fixture mocks projection service, not actual scheduler/SGX. Full Vita compile pending.

b2ad487 adds Garil-specific event trace via CMake adapter (source blob71e47d24c51e312e03b10ab7f0fe80816a13b0df), scoped to COMMON meter rows23..27: [GarilMeter] create/refresh/draw (first live draw at m30=0,m2A=29 after refresh; intentionally excludes mode1 held timers, which would log repeatedly). Records HP, flags, projected XY/Z and width; no per-frame logging and no change to meter logic or packet ordering. Pinned original battleEnemyLifeMeter.cpp blob3486ede0db288736e9cdf02bb5ad2eb95cbcf0b7 verified against archive; cmake -P adaptation and removal of three trace-only blocks plus include yields original statements exactly (passed). Vita compilation and actual trace output not tested.

6C source projection correction complete; life-bar visual acceptance remains open until 6D and hardware. Next 6D support real LNCLEN0012 (RBG0+NBG1), resolve original layer insertion and matte priority; 6E ceiling mesh light beams; 7 combined hardware including 6A/6B/6C and [GarilMeter] logs. Do not alter accepted mesh colors.

## 2026-12-03 — 2D.2R.6D: combined RBG0/NBG1 line-color insertion

Original hardware capture lagi(20261203-222021).log lines4690..4698: LNCLEN0012 LCTA00015200 KTCTL1111 RPMD2 RAMCTL13B4 CCCTL0152 CCRLB0000; BGON001A PRIR3 PRINA0600 PRINB0700 SPCTL1423 PRISA0405 PRISB0507 SFCCMD0008. RBG0LineColor active=0 rowDecode=1. Lines4704/4707/4710/4714 report RBG ratio fallback because matte=1 and native UI priority mask not ready. Previous exact LNCLEN0010 gate rejects actual state, including the previously implemented matte exception. Do not clear LNCLEN bit1 or change original producer.

Sega VDP2 manual sections6.4,7.1,12.1 (https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p06_40.htm, p07_10.htm, p12_10.htm) and Yabause/yabause master yabause/src/vidsoft.c Vdp2DrawLineColorScreen / Vdp2DrawNBG1 / Vdp2DrawRotationFP: ordinary NBG1 uses line screen1 from full 11-bit LCTA word; RBG0 uses coefficient-derived line screen and RPMD2 chooses parameter A line metadata for both geometries. Original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578 palette060B0DD8 entry0=83E0, entry1=D79D, entry63=8000, entry64=83E0, entry127=8000. Authored LCTA word0400 at VRAM2A400 selects CRAM0x800 (byte address), ordinary NBG1 base color83E0; RBG0 replaces low seven bits with coefficient selector. These are disc-derived values; actual hardware CRAM contents still require confirmation.

1fde227 extends existing RBG eligibility only to combined0012 with both RBG0/NBG1 enabled and single-color LCTA, normal RGB555 CRAM; keeps original no-NBG0 raw sampler, KTCTL and RPMD constraints. Existing rbgLayerCompositeSupported still gates priorities/CCCTL/special modes, and existing prepareSpriteUiPriority matte exception now recognizes captured state. RBG0 shader unchanged. NBG1 normal opaque dots unchanged; selected dots use ordinary line color as second image instead of blending into already-composited world. CPU reads one RGB555 word from published frame-matched VRAM/CRAM via readCombinedNbg1LineColor. Existing selected-dot shader receives negative blend-param x and integer RGB555 in yzw, emits saturated RGB555 sum and alpha1. Lazy additional GXM fragment program uses same binary with no framebuffer blend, preserves completed VDP1 priority mask and dot transparency/dither, releases with existing programs. Legacy additive/ratio paths and diagnostic RBG bypass unchanged. No new render pass, surface, raw upload or sampler; additional patched program and small constant work only. New [NBG1LineColor] transition log, existing [RBG0LineColor] log retained. NBG1-only LNCLEN0002 and combined per-line LCTA not generalized here. No changes to model lighting, palette producer, original flags, VDP1 mesh or actor code.

ca2bc6a adds combined_line_color_test.cpp and Windows runner. Actual production shader bodies compiled as host C++ with only semantics removed, mocked textures/priority values/discard, non-dither NBG1 variants. Original PRG palette and captured register shape; 36864 combined cases over all 128 coefficients, sign bits, three rows, priorities0..7, RBG holes and three NBG1 materials; 110592 unchanged selected-dot modes, 4096 low-six-bit LNCLEN/BGON gate cases. Independent RGB555 oracle; old selected-dot shader negative control aborts. Existing updated rbg_line_color_composite_test.cpp also passed 737280 line-color and 524288 inactive composition cases (ties, raw second source, NBG0, ratio, add, coefficient x/row cases). g++ C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie (unused parameter warning disabled for combined shader fixture). Verified exact remote blobs: header153e7ae787a69e8f4d05f0eebd5d2991fb559137, stochastic8d74676c6b62eb11b92eb56e6c73d598440c96f7, RBG shader b9e5e31e529c50d7f9dda204fdcf24df4d811797, combined fixture adf3aa2899079ceaca62b3f04a77d79dce6785fb, updated original fixture1669b648aa3b27e8aa9342c8fddfee337be0f824. CMake already tracks stochastic shader dependency for both NBG1 passes. No PSP2CGC compile, real GXM blend/priority/matte/dither or hardware validation. Pixel fixture does not test full runtime register publication or actual atlas generation.

6D source implemented; test7 requires active=1 LNCLEN0012 under matte and ordinary flight/battle, [NBG1LineColor] when selected dots exist, proper floor gradient/camera response, unchanged green mesh colors, correct meter visibility and no Camp/field/UI regression. 6C life-bar omission remains open (compositor fallback may contribute, not proven). Next 6E ceiling light-beam task/mesh descriptor trace from original, then combined test7.

## 2026-12-03 — 2D.2R.6E: restore original ceiling mesh sprites

The user noted that the missing ceiling beams might be sprites, not polygons. The original disc identifies the task and textured VDP1 command directly. BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578, MAIN 1ST_READ.PRG SHA256 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6, COMMON.DAT SHA256 c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3, SCRBTLA5.CGB SHA256 c829bc1a92145aff1d5ee4a66a456d618fbe033c972bda23716c16bad4e7f923. No original assets copied into repository. Pinned upstream BTL_A5_2_env.cpp blob6617ef533ebc2cc7fc1bbf7674cd5e4b45e8e2a8 matched provided Azel archive. Its debris draw 06062B00 only pushes/translates/rotates/pops then Unimplemented; its spawner indexes beyond the eight-row table and omits original pause state/initial anchor.

Original 060B1810 task descriptor: null Init, Update06062A98, Draw06062B00, null Delete. Factory06062A28 creates 0x54-byte copied task; position+8/+C/+10, angles +3C from RNG&3 (literal values 0071C71C,009F49F4,00CCCCCC,00FA4FA4); widths +44/+48=10000, factors +4C=3000, +50=A000. Update finishes only dragonZ < spriteZ-200000. Draw multiplies those width pairs, gets copied VDP1 allocation base, builds second endpoint (0,-1E000,0) through current matrix translated to sprite and rotated Z, then camera inverse matrix0604B088 and pop. Calls MAIN0602F3E4 with two world endpoints, widths3000/A000, source allocation+54, stack size0250/color2220/mode0100. MAIN0602F55C/5E base CTRL1002 PMOD0480 OR mode0100 => PMOD0580 mesh textured sprite. MAIN writes source and color as separate words, color2220 is absolute, not relocated. SCRBTLA5.CGB 1344 bytes; original asset slot6 has no MCB, slot7 supplies this CGB; bytes2A0..51F contain the 16x80 4bpp bank texture (640 bytes). Inspecting its index image shows the tapered/darker center/bright edge texture; original arena DMA of palette060B0FD8 to CRAM440 supplies color bank. This is strong source identification of the missing effect; rendered appearance still requires Vita verification.

MAIN0602F3E4..0602F608: transform both endpoints by current matrix; near clip0602EBF0 and far clip0602ECF6 mutate one outside endpoint using full signed multiply/divide06035686, both outside reject; boundaries inclusive. atan2 060358E4 uses clipped view XY difference (before projection), sin/cos table20216E80/20217E80. Endpoint offsets width*(sin-cos), width*(sin+cos), yielding four extended corners rather than ordinary tapered ray strip. Use separate X/Y integer scale words and fixed-point reciprocal (060356B6/56D6; multiply0603563C). Screen clamp0602EDF6 individually clamps corners beyond guard bounds, rejects when all four clamp; packet bucket is low32(second clipped Z * inverseFar)>>16. Output A/B at endpoint0, C/D at endpoint1; negate Y. Record renderer-only world depth for those corners without altering native sort bucket. No new renderer path, blend workaround or arbitrary quad sizes.

Spawner descriptor060B1880 Init06062BE0 Update06062D50 Delete06062E4E. Factory06062E54. Original allocateNPC(slot6); copy dragon origin into +8; 8 rows at060B1820..187F in descending order7,6,...,0 (first eight X/Z relative to initial dragon, Y absolute64000), ninth row7 with Z=dragonZ-280000. Cycle signed short+78=7, low byte+79 selects row; each new spawn when dragonZ < originZ-80000 updates origin, decrement/wrap7, uses table X and absolute Y, fixed forward Z. Prior adapter erroneously bases at060B1874 then indexes beyond end, uses high byte of host m38 and threshold100000. Grid+1C8 bit40 sets/clears pause bit2 on slot6 resource task and remembers flag in +74. Delete decrements slot6 reference. New typed spawner owns exactly one resource reference, copied beam tasks remain children of resource, uses native task pause calls, original RNG ordering. No changes to environment VDP2 producer, geometry lighting or upstream source.

11ce4c4 replaces only incomplete task family through strict CMake source adapter, adds source projection/lifecycle helper and native draw callbacks, bounded packet emission and three-event draw trace [GarilCeilingBeam], one initialization trace. a55d9f8 tests actual generated callback family (mock task/matrix/VDP1 services, real PRG/COMMON/CGB bytes; identity camera and controlled cardinal projection), exact descriptor constants, all four random angle literals, all nine authored positions, eight-row cycling, strict threshold equality, pause/unpause, copied allocation ownership, one release, retirement, exact projected command coordinates/bucket/world-depth metadata, near/far clip and guard rejection, packet limit. g++ C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie PASS. Negative control changing emitted PMOD to0480 without mesh bit fails exact packet assertion. Verified exact remote blobs before advancing branch: header3f6819d96076d297bd10a84e304c66803eddb675, callback998844aa855dd9fb147c8fc516b3178b6eb3a745, module86016d96d98a740cf0b90e65fff5905a06c99798, fixture12598fa19ad2a87459e9cef8641173d706e6d808, test7ad3b02776e3d8d71bde1bdd7af8251257cc8159, runnerdeb7cceb9a69f6c08d80247acc069613b0144c2f. Dependency native_formation_motion.h dcff77330f6b80e55c6c3a6cf72cf7fe0b23c771. Fixture is not SH2 emulation, uses controlled atan2/matrix/task services, not actual GXM. Full Vita build, mesh coverage, actual sprite texture/palette and depth ordering pending hardware.

## 2D.2R.7 — combined hardware gate

Source checkpoints 6A,6B,6D,6E implemented; 6C corrected damage projection, original life-bar omission still open. Stop here for hardware. Pull feature/field-geometry-cache; preserve existing cmake/world_garil_profile.cmake and build flags. Capture full encounter from pre-boss save with matching log/video; compare same battle phases rather than absolute elapsed times. Acceptance: early indicators intentionally hidden only in original phase; after emergence red meter and hit numbers appear correctly; Metabolize completes without boss leaving screen or needing quadrant movement; follow-up damage/laser/gun and controls remain functional, form progression continues; gradient responds to pitch and retains floor texture under matte (RBG0LineColor active=1 with LNCLEN0012; NBG1LineColor if selected dots), green mesh colors unchanged; ceiling sprites stippled and present from relevant camera angles (GarilCeilingBeam init and draw command0580), no beam overlap/depth artifacts or loss across normal movement; no Camp/field/UI regression. If battle finishes, record victory/next state but do not assume dragon growth dispatcher is active. Review [GarilMeter] create/refresh/draw, [GarilGigralyph] damage/failure, [RBG0LineColor], [NBG1LineColor], [GarilCeilingBeam]. Retain matching VELF for any crash. Do not resume growth work before reviewing hardware results.

## 2026-12-03 — 2D.2R.8A: corrected COMMON word-load displacement

Supersedes the incorrect zero/zero/zero/600 threshold interpretation in earlier trace entries, including 6A. New hardware log lagi(20261204-013215).log at 51254f3: ceiling mesh sprites visible and accepted; Metabolize and subsequent battle progress reach reward screen without the previous damage fault. Meter25 refreshed six times for 51 damage each, leaving HP2194; controller prematurely requests command7 to destination4. Meter27 later receives cumulative663 damage, still HP2837, yet battle reaches awards. Earlier meter24 has creation but no refresh trace. Gradient active LNCLEN0012 but color is too bright and GPU wait regresses severely. Global WEAK cursor issue still reported. Growth dispatcher intentionally not active. No new changes to renderer or cursor code in 8A.

Root cause verified directly from BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578 and COMMON.DAT SHA256 c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3. Archived PDS_Tool/sh2dasm.cpp line462 prints MOV.W @(disp,Rm),R0 (85md) using opcode&15, not (opcode&15)*2. MOV.W displacement is in words. Actual encoded opcodes 8532/8522 yield effective byte offset4. All threshold sites:
- 0605CB96 literal0605CBE8 base00201858 -> 0020185C=1000.
- 0605CBF4 literal0605CD44 base00201860 -> 00201864=2500.
- 0605CC32 literal0605CD48 base00201868 -> 0020186C=2500.
- 0605CC6C and 0605CCFC literal0605CD4C base00201870 -> 00201874=3500. SHAR at 0605CCFE -> final-form half threshold1750.
Previous +2 addresses select adjacent record words 0,0,0,600, not HP. Preserve signed cumulative comparison, pending-display gate, damage accounting, form signals, one-time reward and idempotent retirement. No synthesized difficulty scaling or HP clamping changes.

Audit same record loads for native HP seeds: 060540FC/literal0605418C and 060543BA/0605442C -> initial large HP1000; 0605454C/06054570 -> form2 HP2500; 06054754/06054828 and 06054B1C/06054B80 -> form4 HP3500; 06058EC4/06058EF0 -> small Gigra recreation HP800 at 00201854. Meter factories 23..27 already read correct HP field so masked earlier seed errors. Update all six production sites; controller explicit verified byte addresses and actor initial/recreation helper. Forms2/3 already share cumulative damage and HP across side-form switches; do not reset them. Debug-force damage path 0605C532/542/556/566 uses the same scaled word loads but remains intentionally excluded from native gameplay.

a49459a updates damage runtime address helper and production seed sites, updates live damage, threshold, controller and Metabolize fixtures. Original-disc-backed actual production damage include fixture passes six 51-point hits HP2194 with both live meters/no signal, form2/3 shared progression through HP1 then zero, one-time retirement/reward, subsequent hit without duplicate allocation, initial form1 nonlethal display and lethal threshold, final half/full thresholds1750/3500, missing meter and allocation failure. Runtime fixture directly decodes instruction nibble and literal pool for five threshold loads and six seed sites and checks 9508 cumulative boundary cases (zero through HP+1 inclusive, all forms), plus original hit-reaction and signed-word cases. Both compiled g++ C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie, passed against real original PRG and COMMON. Negative control using previous runtime header aborts on initial nonlethal hit (incorrect retirement). Exact tested blobs verified before branch update: header9b46ae4ddfaae762543c7ad5e66d9a8c360542fc, live fixture3e45babcda9658fe62cf839da34d22c1f49ed27f, runtime fixturea9210e96381f537660dc3287f09fc5f1a29173c9; unchanged actual damage include7a598458699e1d9fdf31239050cb99b6c6e16c9d, motion dependencies3484ba9c88c324c58a12d2a1ccc8592a602e8267 and dcff77330f6b80e55c6c3a6cf72cf7fe0b23c771. Adjusted controller and combined Metabolize fixtures not rerun in this checkpoint; full Vita build/hardware unverified. Do not claim early indicator presentation fixed by 8A alone. 

Next 8B investigate meter24 refresh and original per-frame damage UI lifetime/packet ordering; 8C global WEAK classification and current quadrant damage weights vs selectable mask; 8D verify CRAM palette, coefficient, raw RBG and native color calculation; 8E eliminate full-resolution dependent raw-memory gradient reads via row-invariant predecode and verify 30Hz target; 9 combined hardware test; 10 resume original growth cinematic/field return. Preserve accepted ceiling sprites and mesh lighting.

## 2026-12-03 — 2D.2R.8B: native sprite capacity and indicator visibility

User explicitly requested reuse of existing life-meter/damage-display systems, with visibility at authored events rather than new HUD logic. Rechecked pinned Azel battleEnemyLifeMeter.cpp and battleDamageDisplay.cpp against original A5_2. Meter update0606B94C..984 sets refresh bit2 -> timer30, clears bit2, computes 24-tick interpolation; 0606B9C0..DE decrements once and clears clip flags below1. Draw0606BAE4..FC requires timer>=0. Damage update06065CE8..06065D72 increments frame and marks finished when OLD frame exceeds lifetime; width/height growth and mode0 rising offset match current shared callback. Native damage digit emission06065974..06065A3A uses bucket0; meter border0606BD48.. and native gauge MAIN0602CAF4..CB5C use low32 product>>16 sort key, matching existing intent. Do not lengthen timers, force draw calls, duplicate meter tasks, bypass original form0 suppression or change packet ordering. 8A fixes premature large-meter retirement; meter24 still has no refresh in latest hardware log, so not every possible actor-side issue is established resolved.

Concrete presentation defect: neptune_renderer.cpp ensureVdp1UiBuffers allocated 128 four-vertex slices for each of texture, Gouraud and solid/line storage. drawPublishedVdp1Ui used same counter across Background, WorldEffects and Foreground in native scenes (also shared projected/overlay frontend counter). WorldEffects precedes Foreground. After 128 submitted primitives, all three primitive branches dropped further commands, with slotSkips previously incremented only for textured path. Latest log lagi(20261204-013215).log at51254f3: 22 sampled ScenePerf entries after boss meter creation have spriteSlotSkips>0. Line4003 spriteDraws128 spriteWorldTagged128 slotSkips37; line4018 draws128 world128 skips94; line4032 draws128 world128 skips105, among meter23 refresh/draw events; line4455 draws128 world128 cacheHits380 slotSkips252. Publish at line4030 uiCmds324. The exact identity of every dropped packet is not logged, but all 128 successful textured draws in these samples were world-tagged and the foreground pass cannot submit any more once the counter reaches capacity. This establishes native command loss and a credible direct cause of intermittent gauges/digits despite correct refresh/draw events. No evidence that changing lifetime itself would help.

Pinned Azel common.h s_vdp1Context has m24_vdp1Packets[1024]; PDS.cpp flushVdp1 combines both context counts. c8ebde3 introduces shared kNativeVdp1SpriteSlots=2*1024, matching the combined native packet capacity, and checked reserveNativeVdp1SpriteSlot. All three vertex-array allocations and all three solid/line, polyline and textured/Gouraud reservation sites use same bound. Count slotSkips for all branches when capacity is exceeded. Preserve immutable per-primitive slices, existing shared counters and pass/order/priority/texture behavior. No special-case HUD priority, no new pass or per-frame allocation, no original game data or task changes. This increases persistent vertex allocation and permits previously dropped native effects to render, so actual GPU workload can increase in heavy particle scenes. Include spriteSlotSkips and actual frame time in test9; gradient 8D/E remains separate acceptance blocker, do not regain FPS by dropping authored UI or effects.

Host regression tests/native_vdp1_sprite_slots_test.cpp uses actual production reservation helper, models three vertex arrays and shared counter, constructs 380-command stress case motivated by log (not a replay of exact command mix), checks all late foreground reservations and earlier slices, fills all2048 slots across primitive kinds, rejects overflow without advancing/writing, resets counter for new frame. C++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie PASS; negative control cap128 aborts at first exhausted reservation. Exact git blob hashes verified header1c82906c28f8f3adbe3942250ea911f346673eb6 and fixturea5a4ea4921cd23c75e40182b036991f7e02f6ee7. Renderer blob4a8fe0afce59c4155cf5ce0b85ba4312e5956754 checked all 3 allocations/reservations, header before namespace, no former slot128 guard. Host test does not execute actual renderer or Vita GXM. Full Vita build and hardware visibility duration pending. Keep 8B visual acceptance open; next 8C global WEAK marker classification (target eligibility is not vulnerability), 8D gradient color, 8E gradient performance, 9 combined hardware, 10 growth. Preserve ceiling beam and mesh coloration.
