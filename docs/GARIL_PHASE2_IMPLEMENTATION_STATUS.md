# Garil phase 2 — implementation checkpoint and remaining work

Updated 2026-12-04: user hardware acceptance of 2D.2R.9 at reported checkpoint `0e9dba8`.

For the current resumable Work checkpoint, implementation order, known limitations and build/test expectations, see [GARIL_PHASE2_WORK_HANDOFF.md](GARIL_PHASE2_WORK_HANDOFF.md). The handoff records current implementation boundaries, validation and exact resume/build instructions.

## Scope and acceptance

Azel decides, Lagi implements. Continue native gameplay integration using the original Disc 1 SH-2 code and upstream Azel, with typed host work areas, native resource ownership and existing battle services. Make atomic functional commits on this branch; do not stop for hardware tests at every commit. The next requested hardware-validation boundary is completion of 2D.4. The two 2E fixes are separately scoped and should follow that checkpoint. Do not activate incomplete encounters, fabricate attack behavior, bypass cinematics, or manually award story flags.

| Phase | State |
|---|---|
| 1A–D field geometry, ruin switches, tornado | Previously accepted on hardware |
| 2A–B Pludger variants 11–13 | Hardware accepted by user 2026-12-04 |
| 2C Hopper debris | Hardware accepted by user 2026-12-04 |
| 2D.1 Pgoraias | Native dispatch connected; actual Release Vita compile/link/package passed; hardware gameplay validation outstanding |
| 2D.2 Gigralyph/Gigra | 8A–C and ceiling effects accepted; 8D/E reopened for intermittent camera-dependent gradient and GPU fallback; victory/evolution transition remains 2D.4 scope |
| 2D.3 Lathum | Original death mode/target layout audited; meter lifetime correction and original-data death fixture passed; retain existing phase2 host activity guard pending hardware parity |
| 2D.4 Victory/progression | Original route, awards, growth timeline and camera tracks decoded/tested; native resource staging, body/shadow and pose/hotpoint adapters, temporary VDP1 and decoded bundle ownership plus reversible model binding implemented; native camera child and scheduled growth parent implemented; mandatory engine/palette/effect/replacement/followup/restore services and dispatcher/field return outstanding |
| 2E.1 Tornado cutscene BGM | Pending |
| 2E.2 Shared field debris gravity | Pending |
| 2F Full hardware validation | Pending; Gigralyph/Gigra correction gate 9 accepted; full progression and other open encounter parity remain |
| 3A Green Oasis visuals / 3B secondary tornado effects | Deferred |
| 4 GPU optimization | Deferred |

## Work integration checks — 2026-12-01

The actual Windows VitaSDK Release build exposed a missing `<optional>` include
in Neptune's geometry replay state; fixed in8503d97. No renderer behavior change.
The shared battle debris adapter now indexes typed host pose records in both
hierarchy traversals and uses task-owned heap storage for ordinary bone debris,
matching the original06065DF0/06065DFC allocation lifecycle. No extern/Azel edits.
The production generated traversal fixture passes with deliberately non-B4 host
pose records; matrix functions are mocked, so it is not a visual parity test.
Full native compile/link/SELF/VPK packaging passes with the current Work tree
and `cmake/world_garil_profile.cmake`. This does not complete the encounter.

## 2D.1 — Pgoraias current runtime

Subbattle 15 decimal (0F hex), BTL_A5.PRG dispatch 06058DF8 with argument 15. Controller factory 06080106, descriptor 060ADEFC; six actors, one group, NPC slot 24 decimal. See [data trace](GARIL_PGORAIAS_DATA_TRACE.md), [controller trace](GARIL_PGORAIAS_CONTROLLER_TRACE.md), [attack trace](GARIL_PGORAIAS_ATTACK_TRACE.md).

Existing helper commits: 5a05ab6 (formation data), ef49cc7 (quadrants and completion), a424a18 (attack rows). Original-data host fixture passes were reported at those checkpoints, not rerun for this status update.

Historical source inspection at f7daf4c (superseded by follow-ups):
- `src/integration/lagi_pgoraias_actor_task.inc`: typed scheduled actor, resource bundle/VDP1 allocation references, model initialization from descriptor +8, target registration, initial animation and RNG advance, life meter, battle-center-relative world position, animation stepping, target refresh, Draw and Delete callbacks. Actor task is created under the NPC resource task; link is formation-owned. Update publishes activity; Delete clears its link and retires targetables/meter. This is a partial lifecycle, not complete combat.
- `src/integration/lagi_pgoraias_formation.inc`: typed controller, six actor mailboxes, descriptor decoding, two attack rows, initial interval, NPC allocation, actor factory calls, formation name, running-count publication and quadrant-mask update with engine gating. Latest f7daf4c adds per-pass actor heartbeat publication and clearing. It still returns early on no activity, has no combat-mode dispatch or completion integration, and deliberately leaves encounter dispatch disabled. Failure handling is incomplete; a failed actor must not be mistaken for victory or leave the engine indefinitely blocked.

### Atomic implementation steps (source-level checkpoints)

- [x] **2D.1A — movement and damage:** trace 0607DC5A and its state/motion/damage callees. Implement actual actor local position, rotation, animation, target hit collection, HP and reaction processing, preserving fixed-point arithmetic and RNG order. Reuse native model and damage services only where the original behavior matches.
- [x] **2D.1B — death and lifetime:** trace authored death states and 0607E63C. Connect reward/life-meter defeat ownership, target retirement, final animation/effects, link liveness and task cleanup. Distinguish allocation failure, non-defeat teardown and defeat. Audit partial initialization cleanup and resource/formation mailbox lifetimes, including actor children under NPC owner.
- [x] **2D.1C — auxiliary task:** trace callback 06058B68, its model resource, animation, ownership and update/delete behavior; implement as native scheduled task.
- [x] **2D.1D — attacks:** trace descriptors 060ADE08, 060ADE34, 060ADE60 and 060ADE6C and their callbacks/effects. Implement authored timing, hotpoints, motion, damage, sounds and completion signals rather than generic attack timers.
- [x] **2D.1E — controller combat:** translate modes 0/1/2 (0608059C, 0607EDD8, 0607F0A4), integrate the existing selector into live turns, preserve selected old-row attack on row changes and 120/30 intervals, coordinate actor commands, camera and completion flags.
- [x] **2D.1F — completion:** integrate 0607EB50 liveness transition and 0607FC38 mode 3 completion (initial signed counter 60, subphase 10, engine gating); maintain running count until native completion, clear heartbeat in correct scheduler order, ensure safe cleanup and failure path.
- [x] **2D.1G — activation:** connect 06058DF8 argument 15 to native factory in generated A5 integration only after the above is complete. Check other A5 dispatch paths unchanged, run fixtures and available source/build checks.

### 2026-12-01 follow-up — 2D.1A/B source integration

- 2D.1A: d09ec72, e53755f implement idle-motion integration, hotpoint damage, impact response and quadrant-dependent target strength. Full runtime compilation and behavior remain unverified.
- 2D.1B: cfbf273 and e712711 integrate the Pgoraias-specific death type 3 and distinguish lethal defeat, normal teardown and failure. Disc 1 BTL_A5.PRG SHA256 matched 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186. The supplied Azel SH2 disassembler was compiled and used to inspect 0607DC5A, 0607D9B0, 0607E63C and 06062F14.
- Actor descriptor 060ADEC0: enemy record 21, NPC slot 24, death type +2C=3, hit sound +2D=65 hex, death sound +2E=66 hex.
- 0607E31E..0607E388: lethal hit publishes slot defeat bit 8 and transfers reward/detach ownership to the dragon-owned meter (bits 1/8), then selects mode 6/substate 0. The native meter adapter snapshots position and points HP at stable zero storage before releasing the actor's reference.
- Next actor update: 0607D9E6..0607DA46 retires hotpoints and plays the death sound. Substate 0 falls through to type 3 at 0607DB0C..0607DB94, clears attack ownership and invokes debris factory 06062F14. The resource slot is passed in R5 and becomes the debris task parent at 06062F30. Parameters: gravity -44, angular randomness 001FFFFF, scale 00010000, no impact descriptor/bounces/extra lifetime. Use existing createBoneDebrisExplosion under the resource owner, not the finishing actor. Final actor pass publishes activity before mode dispatch; its heartbeat survives Delete until consumed by the controller.
- The formation rejects a preoccupied slot 24 before incrementing its refcount, pending verification of resource sharing. Its own resource child is finished on failure; child Delete runs before resource release. Failure is not victory. A recoverable manager-level failure path and controller command/attack-ownership integration remain open in 2D.1E/F.
- The original-byte checks for descriptor, target retirement, reward handoff and debris parameters passed. Reviewed actual Azel meter, debris, and Lagi scheduler interfaces. No native runtime build, full host fixtures, or Vita test performed for this follow-up. Dispatch remains disabled.

### 2D.1C follow-up — per-actor auxiliary visual task

Implementation commit 4ce7834. The callback 06058B68 is **not** a single formation-wide task: 0607C4E2..0607C4FE calls the first attack-row callback with the actor in R4 after the life meter is allocated, and retains its returned task at actor +D8. Both rows select this same callback. On row change, 0607C5D8..0607C652 marks the previous child finished and invokes the new row callback, even for an unchanged EA. The typed replaceAuxiliary adapter implements this ownership; initial creation is wired now, live row-change invocation remains in 2D.1E.

- Original 84-hex-byte task descriptor 060ADD9C: null Init, Update 0605898C, Draw 06058AC8, Delete 060A3C88. Native task is a child of the actor, borrowing actor +8 world position and +5C model, with its own static model from NPC slot 24.
- Factory 06058B68..06058BE6 calls model initializer 0601FF14 with model slot 8, static pose slot 3C, no animation, color or hotpoint table, then calls 06021798 once. The actual Disc 1 PGORAIAS.MCB length is 7908 bytes; slot 8 points to hierarchy F1C (one bone), slot 3C points to pose 1090; actor hierarchy slot 4 has ten bones. No substitute geometry or texture is needed.
- Update 0605898C..06058A92 reads actor world and transforms actor model +44 hotpoint arrays for bones 3 and 5, point 0, through 06036038 using camera EA 0604B088 (cameraProperties2.m28[0]; cross-checked BTL_X0 06063566 against Azel's existing mapping). All three Y coordinates are zeroed. Body X/Z use independent RNG words masked 0333 hex then subtract 0199; the other two X anchors shift -1000/+1000 hex. Draw 06058AC8 draws the same model at those three anchors using column scales (4CCC,10000,9999) and (1999,1999,1999) for the two smaller copies.
- Particle gate uses the next RNG word & 2. When set, spawn at body position + Y 2000 hex with velocity X=(RNG&FF)-127, Y=0, Z=(RNG&FFF)-2047. Use original quad 060B056C, NPC slot 6, scale C000 hex and lifetime 16 through existing createParticleEffect. Its lifetime-driven initial animation advance consumes the additional RNG call. This is an effect child and creates no damage or encounter count. Resolve slot 6 at emission; missing resource suppresses that spawn rather than dereferencing a stale task pointer.
- Actor owns the child and its handle; on replacement old child Delete only clears its own generation. Typed scheduler disposes child before the actor model/world backing storage. Reject malformed/missing required model data during initialization; encounter failure must not award victory.
- Original BTL_A5.PRG SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186 rechecked. Compiled Azel PDS_Tool/sh2dasm.cpp to inspect the PRG and 1ST_READ.PRG helpers. Host fixture tests/garil_pgoraias_auxiliary_test.cpp passed against original PRG using C++17, -Wall -Wextra -Werror, ASan and UBSan (-no-pie). The isolated fixture used the existing fixed-point wrapping helper definitions. It validates descriptor and hotpoint addresses, constants, offset wrapping and both RNG branches. No full runtime compilation or Vita hardware run was performed. Dispatch stays disabled.

### 2D.1D follow-up — actor attack execution and shared ballistic service

Functional commit c8d608f. Reopened the actual Disc 1 and Azel archives; BTL_A5.PRG SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186 matches the original trace. Compiled the supplied Azel PDS_Tool/sh2dasm.cpp and traced the original BTL_A5 attack state, nested factories and projectile callbacks; checked 1ST_READ.PRG's 06035550 modulo helper and the matching Azel performModulo2 implementation.

| Attack descriptor | Type | Nested body | Factory | Source point in bone 0 | Shots |
|---|---|---|---|---|---|
| 060ADE08 | 3 | 060ADDF8 | 06058CF2 | 1 | 2 |
| 060ADE34 | 3 | 060ADE24 | 06058D36 | 3 | 1 |
| 060ADE60 | 3 | 060ADE50 | 06058DB4 | 2 | 1 |
| 060ADE6C | 0 | null | none | none | 0 |

- The type-3 nested bodies have zero optional animation word (+0E), callback delay (+6) and quadrant attack mask (+4). 0607C728 selects actor mode 2, whose 0607CB5A substate 0 waits for engine flag 2000. Substate 1 invokes the selected factory after the old zero delay, waits for the child to finish, then clears the slot attack-active bit; substate 2 returns to idle. Type 0 clears the active bit at 0607C700 and has no firing callback. The new typed actor mailbox carries Requested/Running/Complete/Failed and the selected descriptor EA. Controller command production, relative-quadrant/row updates, attack selection and camera/speech integration remain in 2D.1E. Dispatch remains disabled.
- Factory 06058CF2/06058D36/06058DB4 snapshots one point from the FIRST bone hotpoint array (offsets 0C,24,18 hex). These are point indices 1,3,2, not bone indices. Transform with the inverse camera at 0604B060+28, mapped to cameraProperties2.m28[0]. All three create an actor-owned 14-hex-byte emitter with Update 06058C24 and second callback 06058CD2.
- Each emitter update adds engine battle autoscroll to its captured world position. Signed OLD countdown initialized to 1, reset interval 1: emits on its third update, and the two-shot variant again on update six. 06058C82 plays sound 69 hex before RNG consumption; use performModulo2(3,randomNumber()) then table 060ADDDC (indices 0,4,5) for dragon hotpoint aim. Signed OLD lifetime initialized to 60, finishes on update 62. No substitute attack timer or homing behavior.
- All shots call original 060AB65C with descriptor 060ADDAC: slot 24, quad 060AD8B4, travel 36, lifetime 45, horizontal acceleration zero, vertical acceleration -176, damage word 17, modifier byte 20 hex, trail 060ADA74 (mask 1) and impact 060ADC34, both slot 24. Original 060AB52C computes ballistic acceleration and velocity with scroll; 060AB2CE integrates position then velocity, advances sprite, tests trail RNG, uses dragon collision radius 5000 hex and routes damage via 060642F8. This matches the existing A3 ballistic quad service, not the homing projectile. Reuse the existing descriptor reader, sprite initialization, motion, contact, damage and effect path. Keep projectile dragon-owned so it survives its emitter. New adapter only accepts same-slot sprite resources and guards resource ownership on update/draw if formation cleanup releases the slot. Existing callers retain prior behavior.
- Lethal defeat releases the actor's active attack acknowledgement; non-defeat teardown or emitter allocation failure must not report successful completion. Formation-level recovery and aggregate command/ack ordering still require 2D.1E/F. The auxiliary replacement adapter from 2D.1C also remains to be invoked by live row changes.
- Actual host verification: compiled tests/garil_pgoraias_attack_runtime_test.cpp against include/lagi/garil_pgoraias_attack_runtime.h using g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -Iinclude; executed successfully with original BTL_A5.PRG. All four nested descriptors, callback addresses, exact first/second shot updates, retirement update, projectile record, and hotpoint table were asserted. Git blob IDs ec72827f1254ee23ad372a3e5295cc4767d8207e and e07f398bbd31570387d805b5e19ff20cbfc12b4d match the locally compiled helper and fixture. No full runtime compilation, full regression suite or Vita hardware test was performed for this checkpoint. Source integration is not yet evidence of playable encounters.

### 2D.1E follow-up — formation turn controller

Functional commits fa5f797 and f6c4f05. Reused the supplied original BTL_A5.PRG (SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186) and Azel disassembler from 2D.1D. Traced 0607E930, 0608059C, 0607EDD8, 0607ECDA, 0607EEF4, 0607F0A4, 0607F3D4, 0607F76A, 0607C550 and 0607CB5A. Cross-checked native APIs in Azel battleIntro.cpp, battleEngine.cpp, battleEngineSub0.cpp, BTL_A3_UrchinFormation.cpp and BTL_A3_BaldorFormation.cpp.

- Mode 0: 0607E972 calls intro-kind helper 060623C4. Normal intro or kind 8 creates actors immediately. Other kinds start mode 0 and allocate resources on the first update, then signed countdown initialized to 90 and file-loader gate at 0604BAD8 before spawning actors. Current host loader is synchronous, but preserve the delay and gate. No group-liveness completion check before spawning.
- Mode 1: Pgoraias descriptor +2, +20, +24 do not enable special/beam-counterattack selection. 0607EDD8 checks engine turn task +8, blocks while engine flag 80 is set, and clears turn task +8/+0 when consuming a ready turn. Use existing engine m3CC timer, not a second controller timer. Initial encounter data at 060B1B94+15*16+2 is 120; authored attack rows set 120/30. Select the descriptor from the OLD row before updating counters and publishing any new row. Actor idle/freeze boundary 0607C550 applies actual changed row index, replacing the auxiliary child without restarting unchanged animation 40 hex. Group orientation is fixed at 2 for all four authored descriptors (no formation-position or rotation bits); do not invent a turn or position change.
- Type 0 descriptor 060ADE6C is not a no-op: byte +9=18 hex selects 0607F3D4 -> 060618F4 with direction 3, agility 3C. Call existing battleEngine_initiateEnemyMoveDragon(3,0x3c), no projectile actor commands. Other three descriptors type 3, flags zero, camera lists 060ADDDF = 4,5,0E; 060ADDE2 = 5,4,0E. Use one RNG word through performModulo2, then existing debug camera override (invalid index rejected). Call existing battleEngine_PlayAttackCamera; display names 1A/1B for ADE08/ADE34 via existing attack-name service, skip FF for ADE60.
- Mode 2: 0607F76A substate 1 waits engine flag 2000, queues eligible group members in index order up to authored body byte +2=8. All bodies specify spacing word +0=0 and concurrency byte +3=2. Substate 2 predecrements signed delay initialized to zero, dispatches queued members only while active count below two. Substate 3 waits all active acknowledgements. Substate 1E publishes engine flag 100 (attack animation finished); with zero flags it advances to 20, which returns to idle. The native engine owns cinematic camera release. Actor mode acknowledges the request in idle before entering 0607CB5A on the following pass; it waits engine-ready flag, invokes emitter on next pass, then acknowledges completion after child retirement. Lethal bit 8 excludes queued actors, but an already active actor keeps its slot through the lethal-hit frame until death mode clears active bit 10. Failed/retired actors are not successful completion.
- Host fixture tests/garil_pgoraias_turn_test.cpp compiled with g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -Iinclude and ran successfully on actual BTL_A5.PRG. Validates descriptor types/flags, camera bytes, intervals, concurrency, queued defeat, active slot refill, attack-release and failure cases. Git blobs d79094d7a23a136f194e8cbe51d23ea280c23e97 and 13afc6d9245441bd581bac18b4ee60d60969ecec match locally compiled helper and fixture. The active-death mailbox follow-up was source-reviewed, not a full runtime test.
- No full Vita compilation or hardware validation. Source adapter is not yet dispatched. Manager-level recoverable failure path, last-actor completion and resource release remain open. Dedicated slot 24 and debug override guards remain conservative host decisions until verified.

### 2D.1F follow-up — native formation completion

Functional commit 2017818. Rechecked the supplied Disc 1 BTL_A5.PRG (SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186) using the existing Azel SH-2 disassembler. Traced 0607EB50, 0607FC38, 0607FDB0..06080100, and freeze helper 06061B78. Cross-checked Azel battleEngine.cpp, battleManager.h, BTL_A3_UrchinFormation.cpp, kernel/graphicalObject.cpp and the current Lagi processTasks implementation.

- 0607EAB8 initializes signed word +14 to 60; descriptor 060ADEFC +1C is zero. On the first no-activity pass, 0607EB50 selects mode 3/subphase 0 and 0607FDB0 tail-dispatches completion without ordinary quadrant publication or attack processing. Subphase 0 selects 10 without decrementing. Subsequent passes release attack animation via flag 100 only when flag 80 is set and battle mode >6. Normal Pgoraias requires 61 predecrements, ending at -1. The formation remains counted on the final scheduled update; subsequent engine updates observe the retired formation through the existing count/result protocol. No direct reward, result screen or story-bit writes.
- Corrected an inverted branch in the older helper and trace: 0607FD56..0607FD7A loads manager word +4 and compares to 9, then engine byte +3B0 and compares to 4. BF at 0607FD6A goes to the decrement path. ONLY previous overlay 9 AND subbattle ID 4 clears the running count without decrementing. This matches Azel's Urchin formation completion implementation. Pgoraias overlay 1/subbattle 15 never selects this exception.
- Host guard requires all six mailboxes explicitly Defeated and no pending final heartbeat before entering mode 3. A paused or nonpublishing Ready actor is Waiting, not defeated; Empty, Failed, Retired or inconsistent Ready/null-task state is a fault. The final actor heartbeat is consumed once before completion. Pending lethal hits do not bypass the actor's death sequence.
- The NPC owner remains a scheduled formation child. Normal completion marks the parent finished, letting Lagi's scheduler process child Delete before owner cleanup; the NPC owner's Delete clears its allocator slot and refcount. On error, abortActors marks the dedicated resource child finished and the controller logs once, resets the engine turn timer, conditionally releases the attack-animation flag and keeps publishing the running count. This is a fail-closed host guard, not a recoverable manager-level abort: Azel battleEngine_checkBattleCompletion converts zero count into victory/transition when the dragon lives. No safe manager error-return route has been implemented. The guard can stall the encounter on an actual resource or runtime error. Keep dispatch disabled until 2D.1G checks; do not claim this guard is full recovery. Dedicated slot-24 ownership and cross-owner projectile resource lifetime still need integration audit.
- Actual host fixture compiled and passed: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -Iinclude tests/garil_pgoraias_controller_test.cpp -o pg_completion_test; ./pg_completion_test /path/to/BTL_A5.PRG. All 1024 quadrant/status combinations, original instruction words and descriptor callback, final heartbeat, waiting and failed actors, exact signed count and 204 overlay/subbattle/mode/freeze combinations asserted. Git blob IDs 4353ee3e5be4b295be96c90ac86d6e0d1c81b88b and 8c2c3d76fbd139af2ffb23f776d6db3715ff8b29 match tested completion helper and fixture. This verifies isolated logic, not the full runtime. No Vita build, full regression suite, or hardware validation at this checkpoint.

### 2D.1G follow-up — source activation

Commits 0585f61 and 276a0a1. Reviewed the targetable-capacity and resource ownership APIs in supplied upstream Azel. Preflight requires the VDP1 resource, native engine turn task, original model hierarchy (10 bones), pose and idle animation, six authored hotpoints per actor, and capacity for all 36 target registrations. The actor validates its hotpoint layout before registration. Added spawn/completion logging. The CMake-generated A5 dispatcher now routes only 06058DF8 argument 0F to the native Pgoraias factory, preserving other arguments and encounter paths.

Reopened original BTL_A5.PRG (SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186) and PGORAIAS.MCB (SHA256 60a745ce995850f7d62c7c85028becd53d5038af3ec6854aa144b971fbda9a85). Ran the added Python asset check against those actual files and tested the exact CMake dispatch transformation against supplied Azel BTL_A5_data.cpp. No full runtime compile or hardware test; existing C++ fixtures were not all rerun. Manager-level recoverable abort is still outstanding; actual resource/runtime failure can hold the encounter instead of falsely awarding victory. Activation is not behavioral acceptance.

Next implementation checkpoint: **2D.2**, Gigralyph/Gigra.

## 2D.2 — Gigralyph / Gigra

See [boss trace](GARIL_GIGRALYPH_GIGRA_TRACE.md), commit d0e6147. BTL_A5_2.PRG, overlay 11 hex. Arena/intro loading previously observed, but factory 06054078 was identified as unimplemented. Both actors are created by the same controller (update 06054122), NPC slot 8. Factories 060584BC and 0605A948. The first HP transition publishes F3=7; controller sets F1=13 decimal and enters its scripted mode. Trace the actual consumers before implementing Gigra consuming Gigralyph. Preserve on-screen names, authored form transitions, original camera/animation sequence, HP/target/reward ownership and single encounter count. Final F3=FF is cinematic-gated, not immediate HP defeat.

- [ ] Shared controller and resource allocation (construction-only scheduled task tree implemented; active controller modes remain outstanding).
- [ ] Gigralyph model, combat, targeting, animation and damage.
- [ ] Gigra actor, authored forms and combat callbacks.
- [ ] Original consumption cinematic and ownership handoff.
- [ ] Final death, completion and native factory activation.
- [ ] Available host/build validation.

### 2D.2A follow-up — initial model and resource mapping

Commits c58ca27 and 0ae38f3. Reopened the original BTL_A5_2.PRG (SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578) and RAHAB.MCB (SHA256 57215fbff63f891ebaa8929c412c9ae7e40c694e83f1236be1cc804be4aff2fd) and traced both actor factories with Azel's SH-2 disassembler. The initial resource/model construction services use native NPC 8, the original 32-byte palette upload at CRAM 240 hex, and six real model hierarchies. The larger actor has a core and four independently positioned model groups (19 authored hotpoints across its groups); the smaller actor has four. The model helpers use native init3DModelRawData and per-model hotpoint caches. See the updated boss trace for exact addresses and table mapping. They do not register custom boss targets, schedule an actor, grant rewards, or activate encounter dispatch.

The isolated initial-rig fixture compiled with C++17, ASan/UBSan, and ran against the real PRG and MCB. The two committed fixture/helper blobs match the local tested versions. The isolated model adapter passed C++20 syntax-only compilation using the supplied Azel headers with a minimal host prelude. This is not a full runtime build or link; the Vita toolchain is unavailable here. Continue with controller/actor task ownership, custom target arrays and hit values, exact HP/animation/reaction/attack behavior, F1=13 consumption handshake and F3=FF death gate. Do not enable 06054078 yet.

### 2D.2A/B construction follow-up — scheduled ownership and initial targets

Commits 903577e, c0ac4de and 7f95d06. Reused the supplied BTL_A5_2.PRG, COMMON.DAT and RAHAB.MCB, with SHA256 matching the earlier archive trace (COMMON SHA256 c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3). Traced 0605AEA4..0605AF68, 060585EC..0605866C, 06059D60, 06059DEC, 06058B1E, 060620B8 and original factory ordering. Native construction creates two typed actors beneath the dedicated NPC resource child; shared controller state remains alive until both are deleted. The 23 target records preserve original flags/radii and entity IDs; 19 large hit values consume exactly one RNG word each via native performModulo2. One target begins disabled and consumes a registry slot but not the active target count. Native target registry insertion is checked, with explicit capacity preflight and once-only retirement of registered records on partial failure.

Initial construction now steps the four large group models then the core, registers their targets, performs the original F9=0 spring/anchor initialization, applies the per-quadrant movement-speed table, creates meter entry 24 with controller-owned HP, then publishes danger/altitude data before constructing the small actor. Small initial HP is 600, world position is battle center plus Y 17000 hex, rotation Y 08000000 hex. Form zero does not create its meter. The original COMMON words confirm controller seed at 0020185A=0, large meter HP entry 24=1000, small meter HP entry 23=800 when created. See updated boss trace for details.

Actual checks: C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie fixtures garil_gigralyph_initial_targets_test.cpp and garil_gigralyph_initial_motion_test.cpp compiled and passed against actual Disc 1 inputs. Isolated model/task adapters passed C++20 syntax-only compilation against supplied Azel headers with the prior minimal host prelude and disposer declaration. Committed fixture/helper/task blobs matched tested local blobs before branch updates. No full runtime compilation or Vita execution. The internal construction seam is not called by any encounter dispatch; actor Update/Draw remain null and the controller only publishes running count/contains initialization failure. Do not interpret this as a playable boss or completed 2D.2A/B. Complete the actor motion/rendering, target/damage and controller state callbacks next, including the actual F1/F3/F9 command consumers; then original consumption/form/death sequence. Target storage sizes are for the initial rig, not a guarantee for subsequent forms. Audit target retirement and meter handoff before enabling dispatch.

### 2D.2B/C follow-up — initial body/shadow rendering and small-actor damage

Commits 7685ecd, aa850b1 and cd25ff8. Original BTL_A5_2.PRG and RAHAB.MCB were reopened and checked against the recorded hashes. Connected the internal initial-form Draw callbacks, native matrix stack and static shadow rendering, with target positions refreshed after the body draw. Added common fixed-point body/rotation helpers and mesh-frame increment; they are not yet called from actor Update. Corrected the form stride for 060B0854 target weights from 4 to 16 bytes (the all-ten initial row had concealed the mistake). The core model supplies pose translation, not a fifth drawn body group.

Small-actor signed damage and pending-damage gates are isolated in a tested helper, not yet connected to the live task. Form-zero lethal damage must publish F3=7, reset HP from COMMON 00201852, create the meter and play 6D; nonzero form lethal damage displays the pending hit sum, publishes F3=1 and sets flags 80000000 and meter bits 1|8. Neither path is generic task retirement or victory. Still trace and connect the native hit burst/effect factories, impact impulse, meter ownership and callbacks in exact order. Next connect small waypoint interpolation (060591EA/060592AE/060594EA), its particle paths and damage adapter, then larger mode-one command/damage and controller handshake. Preserve remaining form-specific model/target storage and retirement constraints. Both actor Update callbacks remain null; no actual boss dispatch is enabled.

The C++17 pose, corrected initial-target and signed-damage fixtures passed with ASan/UBSan on original Disc 1 data. The pose test checks arithmetic and table keys (injected sine, not trig parity or all forty mesh hierarchies). Isolated C++20 syntax-only check against supplied Azel headers passed for the task Draw adapters. Exact local source blobs were checked before branch updates. No full Vita compilation or gameplay test. Do not request hardware testing at this checkpoint.

### 2D.2C follow-up — small actor movement, particles and damage integration

Commits 79095e9 and 1a3326d. Rechecked actual BTL_A5_2.PRG (SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578) and 1ST_READ.PRG (SHA256 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6), with the existing Azel disassembler. Implemented original 060591EA/060592AE/060594EA movement and 0606C612/0606C65A interpolation, including separate +140/+141 state bytes, 150/30 durations, form-zero scaling and original route flag F2. Connected 0605921A ambient and command-2 emission, 06059888 30-particle hit bursts, and the 06055F18 types 6..8 factory using native sprite draw and a typed sibling task. 1ST_READ 060310B0 walks the sibling list (+E8), unlike 060312EE child list (+EC); particles must survive small actor retirement under the shared slot-8 owner. Preserve per-particle RNG interleaving, gravity -44 and old signed lifetime check.

Small actor 06058718 Update now calls waypoint/effects, common body/rotation tail, native damage routine and mesh-frame tick; signal 5 creates the final bursts then mode 5 retires on the following pass. It publishes smallRetired; future controller code must not dereference its raw small pointer after retirement. Connected per-hit 0607B7DC generic slot-0 effect (overlay 11 hex selects index 4), hit display, signed HP/pending accounting, sound 6F, form-zero F3=7 meter creation/sound 6D, and later F3=1 meter reward/detachment. Native battle engine still owns rewards and result progression. No direct victory or story-bit writes.

Validation: recompiled and ran all seven locally available Gigralyph/Gigra C++17 fixtures (initial rig, targets, motion, pose, damage, waypoints and particles) using -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie against actual PRG/COMMON/MCB inputs as applicable. All passed. Isolated C++20 syntax-only compilation of the task translation against supplied Azel headers and minimal host prelude passed. Verified newly committed helper/test/task blobs, including task 1377fcf0adf3d8c5b1f77fe37f1b75cb0b6e381d. These are host fixtures and a syntax check, not a full runtime build or scheduler execution.

Remaining limits: 06035686 performs (0x222222 * 0x1000) / signed impact component; zero-divisor saturation follows existing Azel FP_Div policy, signed quotient overflow saturation is a conservative host decision not yet confirmed against Saturn divider hardware. Debug/manual movement branch not ported. Other 06055F18 particle types are not implemented by this small-actor adapter. Full target and meter ownership during scripted form changes and task retirement remain to be audited. Large actor Update and actual controller modes still missing; factory 06054078 deliberately not enabled. Next trace large mode-one callback 06061EF4, 0605A2E0 damage/reaction, then command consumers and controller F1/F3/F9 handshake. No intermediate hardware test.

### 2D.2B/D follow-up — large actor ambient effects, damage core and command 13

Commits fcaa65b, e83fb05 and a657e09. Corrected the earlier interpretation of 0605A2E0: it is the ambient particle routine, while 0605C4E4 owns damage/reaction and a debug input path. Large actor 0605B0A2 calls quadrant-weight update, command dispatcher 06061EF4 and ambient 0605A2E0 in mode 1; common tail includes 06059DEC, 06059FDC, 0605C4E4, 0605C0B6 and 0605B7A8. Do not connect an Update that silently skips command or morph callbacks.

The existing slot-8 sibling particle service now supports original types 1, 11 and 13, including their scale/lifetime RNG and distinct animation retirement. Types 6/7/8 retain gravity -44 (type 8 assignment is in a branch delay slot). Added large actor ambient adapter with original ground and airborne sampling and command-13 suppression of normal ground pass. The large actor damage core separately preserves signed pending, cumulative and remaining HP words; reads form thresholds from the current COMMON data; exposes decisions for F3=1..4, meter handoff, form-4 death preparation and FB=7. Actual hit callbacks, special model hit-effect 0606558E, form-specific animation/reaction and meter ownership are not yet connected to this core.

Command lookup now resolves all 16 original slots including form-sensitive command 7. Command 13 is 06061064 (command 12 is 06060978). Implemented its timed state helper with explicit camera/sound/midpoint/ground hooks; tested gate, signed predecrements, fixed-point displacement and offset progression, camera reset request and command clear. Hooks remain to be bound to actual native callbacks and the shared displacement; not a playable cinematic.

Validation: three new C++17 host fixtures compiled with -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie and passed against actual Disc 1 BTL_A5_2.PRG, and COMMON.DAT for damage. Exact tested new/modified helper and fixture blobs match the committed blobs. These were isolated logic tests using reduced equivalent wrapping-arithmetic/vector dependency headers, not complete checkout compilation, full regression rerun or native task execution. No Vita build or hardware validation. Large Update remains null, dispatch disabled. Next implement special model hit effect and live per-hit callback ordering, integrate form-specific animations and meter transitions, bind command 13 hooks and controller mode handshake, then other commands. Keep actual victory separate from threshold signals.

## 2D.3 — Lathum

See [boss victory audit](GARIL_BOSS_VICTORY_AUDIT.md), commit 3000822. Existing generated BTL_A5_3 integration includes rig, emergence, targeting/damage, reactions, turns, projectiles, three attacks and death. Do not replace functioning code. Compare original BTL_A5_3.PRG against current update/death paths, particularly activity count during death model phase 2, the 240-update camera sequence, 15-update body hide, target retirement and reward ownership. Fix demonstrated discrepancies only, then validate.

## 2D.4 — boss victory and story progression

Trace BTL_A3.PRG 06061318 and boss-specific result callees, corresponding Azel battleResultScreen_updateSub17(), BattleEnd and FLD_A5.PRG return scripts. Overlay 11 hex/subbattle zero routes to a missing boss-specific result task; existing reward/rating/growth/dismissal implementation does not fill that gap. Existing BattleEnd bookkeeping (byte 12 masks 40/80 for overlay 11/12 hex) must stay on the original exit path. Implement the result task, preserve XP/items/dragon progression ownership, verify correct story and field/world-map return, and avoid writing guessed completion bits.

## After 2D

2E.1: missing BGM during tornado activation cutscene. Trace FLD_A5 original cue, sound/sequence loading and command routing; restore through existing native audio/event services.

2E.2: destructible field fragments lack visible gravity (tunnel entrances, rocks, markers). Trace shared fieldDebrisScatter callbacks, launch velocity, vertical acceleration, tumble, collision/bounce and lifetime. Correct shared behavior where supported by evidence, not per-object offsets.

Defer Green Oasis visuals, secondary tornado particles and GPU optimization until the encounter/progression work is accepted.

## Sources and validation

Original archives in user's Library: PDS_Disc_1_contents.zip and Azel-master.zip. Use BTL_A5.PRG, BTL_A5_2.PRG, BTL_A5_3.PRG, BTL_A3.PRG, FLD_A5.PRG (base 06054000), 1ST_READ.PRG (base 06006000), COMMON.DAT (base 00200000), big-endian. See [phase 2 trace](GARIL_PHASE2_ENCOUNTER_TRACE.md) for recorded hashes. Azel PDS_Tool/sh2dasm.cpp is the previously used disassembly reference. Archive bytes were not re-opened for this documentation-only checkpoint.

Run existing tests/garil_pgoraias_*_test.cpp against actual BTL_A5.PRG using host compiler and sanitizers, and the tests/garil_multi suite for regression coverage. Check runtime translation against actual Azel headers where possible. Distinguish fixture tests from full runtime compilation and Vita hardware testing. No new build or hardware test was performed for this commit.

User builds on Windows with VitaSDK, PSP2CGC, CMake/Ninja, Release target Lagi.vpk-vpk. Preserve the established native feature flags and existing renderer behavior. User will pull/build/test once 2D.4 is integrated. Do not request hardware testing at this partial checkpoint.

The 2D acceptance gate requires live Pgoraias combat and completion, Gigralyph/Gigra full scripted encounter and death, audited Lathum, original boss result/story routing, atomic commits and all available host checks. Neither a trace nor a helper alone satisfies that gate.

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

### Work follow-up — native large-form animation tail (2026-12-01)

- Ported `0605C0B6`, its group-table selector `0605C076`, completion guard
  `06062096`, and ordered stepping `060620B8` into the large actor.
- Preserved morph-bit suppression, form-2 hit hold/reset, form-3 side reaction
  holds and the core/rear-only state, and form-4 death animation selection.
  Group animation keys come from the original `AF9E4` pointer table; no
  synthetic animation or generic form loop is selected.
- Original-data production-callback fixture passes with MSVC C++17 `/W4 /WX`.
  Full Vita Release compile, link, SELF and VPK packaging pass using
  `cmake/world_garil_profile.cmake` in `build/phase2d-20261201`.
- Re-ran all 20 existing Gigra/Gigralyph/Pgoraias host fixtures: all pass.
  Five baseline fixtures require `/W4` without `/WX` for existing signedness
  or conversion warnings. No sanitizer or hardware acceptance is claimed.
- Large actor Update and encounter factory remain disabled until remaining
  commands, form construction/morphing and controller integration are ready.

### Work follow-up — original two-source hierarchy morph (2026-12-01)

- Added owned adaptation of MAIN `0601507A/06014FF4/060135C8/06013638/0601503C`.
  It blends radius and typed vertex/normal/color streams with native signed
  short weights and one accumulated long shift; polygon attributes stay native.
- Large actor `0605B7A8` now resolves original form/variant hierarchy and pose
  tables, retains destination row 0, leaves root pose untouched, and blends
  authored group translations. Full topology is checked before mutation.
  Cached immutable renderer snapshots retire before native model writes.
- Preserved the callback's no-morph tail: model flag bit 1, form-2 sound timer,
  and morph-request clearing. Debug keyboard morph adjustments are omitted.
- RAHAB original-data fixture validates all 64 group/form/variant combinations,
  both exact endpoints, intermediate blending, retirement count and alias/
  topology rejection. MSVC `/W4 /WX` passes. Integrated Vita Release compile,
  link and SELF/VPK packaging pass. This does not establish live form changes:
  command setup, hotpoint changes, meters and controller remain outstanding.

### Work follow-up — command 14 and native interpolated drawing (2026-12-01)

- Ported `06060CA6` side-group command 14, preserving both/one/no held-side
  branches, authored animation offsets, group-0 targeting lock, engine sort
  request, battle-intro gate and mode7, and nine-update return transition.
  This callback is not the smaller actor's consumption sequence.
- MAIN `06021E04` uses `setupModelAnimation`, not the other native
  `initAnimation` variant. The adapter retains that root-animation distinction.
  Existing native interpolation allocation/stepping/visible draw are reused.
- Filled the required `06021C24 -> 060219F8` hidden interpolated draw branch:
  transform/hotpoint traversal continues without submitting a hidden model.
  Upstream's corresponding helper asserts; upstream files remain untouched.
- Production callback fixtures verify command ordering, held-side paths,
  target flags, transition duration and hidden hierarchy stack/point behavior.
  MSVC `/W4 /WX` passes; full Vita compile/link/SELF/VPK passes.
- Remaining commands and controller are not yet enabled; no encounter or
  2D.4 completion is claimed by this checkpoint.

### Work follow-up — command 2 native scale pulses (2026-12-01)

- Ported `0605D220` using authored scale endpoints `AFBBC/AFBD4/AFBEC`,
  the native quarter-turn sine phase and shared signed tween counters.
  Preserved three complete rise/recovery cycles, the extra endpoint passes,
  post-increment loop limit, attack text6 and native battle-center camera.
- Production-callback fixture checks original scale tables, 120 sine samples,
  camera arguments, all phase boundaries and untouched group3 scale. Its sine
  seam validates phase inputs and blend arithmetic, not native table values.
  MSVC `/W4 /WX` and integrated Vita compile/link/SELF/VPK pass.
- Factory dispatch remains disabled; remaining callbacks/controller still
  require implementation before an integrated encounter can run.

### Work follow-up — command 3 native altitude dive (2026-12-01)

- Ported `0605D7AA` with existing `vec2FPInterpolator_Init/Step`, native camera
  projection/preset/reset and original 30-length vector interpolation record.
  Initial velocity reset is native +29C (X), not current Y.
- Preserved quadrant-relative eye rotation, text13, sound68, safety/danger
  masks, and OLD enemy altitude copied to all quadrant altitude entries before
  publishing the interpolator endpoint to live enemy Y.
- Ground emission consumes one target-selection RNG per group, including the
  finishing pass and groups above ground. It retains X/Z exactly: the ambient
  ground helper's extra jitter is not appropriate for this callback.
- Production callback fixture passes `/W4 /WX`, with a controlled interpolator
  completion seam to test ordering (not a claim of device timing parity).
  Integrated Vita compile/link and SELF/VPK packaging pass. Factory stays off.

### Work follow-up — authored consumption command 6 (2026-12-01)

- Ported normal `0605EC1C`: three 86-update phases, authored AFEB8 animation
  stages, center-anchored rotating camera, route2 handoff, frame65 signal5,
  sound73/text14 and original bounded camera-rotation impulse, then 90-update
  hold and command completion. Debug-key skip is not part of the shipping path.
- Signal5 lets the existing small actor retire itself; no small-task pointer
  is dereferenced after retirement. Command6 retains engine-owned camera
  pointers for the controller's subsequent handoff rather than inserting an
  invented camera restore or early victory.
- Production-callback original-table fixture verifies every phase boundary,
  all nine animation keys, 349 group/173 core animation steps, three midpoint
  RNG calls, impulse clamp, 350 camera updates and final ownership retention.
  MSVC `/W4 /WX` passes. Integrated Vita compile/link/SELF/VPK pass.
- Still not encounter-ready: remaining attacks, actual form setup/targets,
  controller and result/story tasks remain; public factory remains disabled.

### Work follow-up — all-form target and motion ownership (2026-12-01)

- Traced `06059CA8`: form changes replace hotpoint table pointers and rewrite
  target flags in place. Audited all 16 group/form tables: counts stay 1/6/6/6
  and bone/point order stays compatible. Stable six-entry buffers are sufficient
  for these exact authored forms; targets are neither deleted nor re-registered.
- Added transactional owned hotpoint replacements. Existing target addresses,
  world-position buffers, randomized hit values and target radii survive. New
  bundle storage remains actor-owned and cannot move with a model vector.
- Ported `06059A1A/06059AAC`: native form altitude rows, auto-scroll Z,
  dragon-position Y and four quadrant speeds use endpoint-minus-weight*delta
  rounding. Form data remains original overlay data; no story state is changed.
- Restored native constructor morphWeight=10000 (`0605A994/0605A996`) and
  corrected initial `060620B8` stepping order to groups3,2,1,0 then core.
- Original-data production-helper fixture passes MSVC `/W4 /WX`: every form's
  target table, retained addresses/radii/hit values, failed replacement rollback,
  all form/variant/quadrant combinations at three blend weights. Integrated
  Vita compile/link/SELF/VPK passes. Form command/controller integration remains.

### Work follow-up — first authored form transition (2026-12-01)

- Ported command7/F9=1 `0605F370` through completion: source morph request,
  rotating center camera, old-counter >10 startup/settle boundaries, original
  transition/default animation tables, 28F weight decrement, scroll backup,
  velocity and native battle-motion refresh, target-table replacement, live
  form switch and dragon-owned meter entries25/26 with the same controller HP.
- Preserved the native settle-stage double advancement (`06062140` followed
  by `060620B8`), safety/danger masks and camera restore. No threshold-based
  victory or controller-form shortcut was introduced.
- Production callback fixture passes `/W4 /WX` against original tables,
  covering 101 morph decrements, delayed animation reset, both 12-pass gates,
  meter ordering and phase completion. Real geometry/target adapters are
  separately fixture-tested; the callback test uses isolated service seams.
  Integrated Vita compile/link/SELF/VPK pass. Other form transitions and
  encounter/controller/result integration remain outstanding.

### Work follow-up — second authored form transition (2026-12-01)

- Ported `0605F888` (command7/F9=2), both variant3 and variant4 branches:
  engine2000 start gate, original animation/core sets and text4/5, native camera,
  101 weight decrements, one-time default-animation reset, scroll backup and
  motion publication, 12-pass settle, hotpoint flags and form commit.
- Preserved an important distinction: variant4 creates meter27 and safeE/
  danger1; variant3 creates no meter here and sets safe4/danger0. The remaining
  form/controller callbacks must establish any later live-meter handoff before
  factory activation; this checkpoint does not invent one.
- Unlike the first transition, this settle phase does not run62140: only the
  authored620B8 once per pass. Source fixture covers both branches and passes
  MSVC `/W4 /WX`; integrated Vita compile/link/SELF/VPK pass.

### Work follow-up — third authored form transition (2026-12-01)

- Added `0605FEA4` (command7/F9=3) through the traced shared later-form state
  machine. Its authored branch differences are explicit: variant4 AF950/
  AFE58/text5; reversion AF930/AFE50/text3; reversion default coreAFE38; both
  completed branches use danger1. Native timing, camera and flag/meter order
  remain shared only where original instructions match.
- Original-table production callback fixture covers both form3->2 and
  form3->4, exact animation/core choices, 101 decrements, 12-pass settle,
  meter27 only on final form, and correct quadrant masks. `/W4 /WX` passes;
  integrated Vita compile/link/SELF/VPK pass.
- Dispatch remains off. Complete controller and intermediate meter ownership
  are still required before the currently isolated form adapters are live.

### Work follow-up — native quadrant-change roll, command12 (2026-12-01)

- Ported `06060978`: live engine movement duration and direction, original
  quadrant-dependent roll codes, full/half-duration sine phases, opposite
  second-half signs, zero-roll direction3 and engine400000 completion gate.
  Integer division retains the extra endpoint update; no time-based smoothing.
- Fixture checks all 60 form2..4/quadrant/direction branches using the production
  callback, native constants and deterministic sine seam, plus zero-duration
  failure. `/W4 /WX` and integrated Vita compile/link/SELF/VPK pass.
- Remaining combat projectiles, controller/dispatch and result callbacks still
  prevent encounter activation. No hardware acceptance is claimed.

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


### 2026-12-02: scheduled controller and first lifetime corrections

Source commits 4a3c49c, 1f17e50, 04093f2. Verified the original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578. Controller 06054122 now publishes one formation count before dispatch, calls existing intro/mode1 form0..4/mode3/mode5 callbacks, and mode4 waits for engine flag20 clear (06064A42). Native F7 initial quadrant seeded alongside the mirror. Failure retains activity rather than falsely completing battle. Original debug tail omitted, unmatched mode/form no-op preserved. Public factory remains disabled.

Vita task scheduler calls parent Update before children and uses two-pass deletion. Intro now locates its borrowed dialogue task in the live child list before dereferencing; missing/unlinked dialogue fails closed, and exact typed work area is registered for disposal. Volley monitor previously lived under controller while its actor/VRAM borrowers lived under NPC8; on resource-only fault cleanup the monitor could remain scheduled after resource deletion. Moved monitor to actor sibling under NPC8 (native projectile children stay under monitor; emitted sibling effects stay under resource). Existing allocation failure and RNG order retained.

Validation: actual newly added controller dispatcher fixture (all 65,536 mode/form combinations and PRG branch/literal checks), updated intro fixture (original PRG and controlled service/child list stubs, including deliberately expired work area), and new volley owner factory fixture (controlled allocation success, failure, partial child failure) compiled with C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie and passed. Verified exact tested helper/fixture Git blobs before advancing. Existing broad volley fixture updated for new sibling factory but not rerun. No new full Vita compile/link/package here; prior Release result applies to d48694e, not these commits. No actual scheduler/encounter execution or hardware acceptance.

Remaining before dispatch: audit target registry and cursor/laser borrowers through actor/volley two-pass teardown, target flag transitions, meter pointers/rewards, camera/dialogue cancellation on faults, resource cleanup and child ordering. Ensure failure containment cannot leave other borrowers live. Then public 06054078 factory bridge, full build/regressions, 2D.3 Lathum and 2D.4 result/return integration. No intermediate user hardware test.


### 2026-12-02: target backing and cross-task teardown

Source commits bfe61e5, 81c7049, b4f4703, 9f6639e. Rechecked original BTL_A5_2.PRG SHA256 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578. Original 0606632C sets target bit40000, requests sort only outside player turn; 06066C90..06066CEE removes retired registry entries (decrements count only if bit1 clear, sets state -1 and pointer null) BEFORE the player-turn sort gate at 06066CF0..06066D38. Do not change this original registry/selection timing to conceal host pointer bugs. Directly decoded all four hotpoint flag table rows: group counts remain 1,6,6,6 and the same group3 point0 has disabled bit1 in every form; no target count change or re-registration needed for this authored form swap.

Host ownership: native cursors, gun shots and homing lasers retain target/position addresses outside the actor tree, potentially beyond the two-pass task deletion window. Retain large/small group records and positions and individual volley target/position records in the overlay task heap, not actor-owned object storage. The Vita scheduler drains that heap after child Delete/disposal; allocation helper explicitly aligns storage, value-initializes and requires trivially destructible record types. No model or texture retention, new target RNG, target reuse or changed native delete flags. Retained records consume memory until overlay teardown (five six-record blocks for initial actors, one block per registered volley projectile); measure peak memory in long encounters and verify actual heap drain. Native target m0 remains a non-owning actor identity, not permission to dereference it after retirement.

Dragon-owned meter cancellation now locates the still-linked task without dereferencing the borrowed work area; actor Delete clears handle and marks linked meter finished without new reward bits. Fault cleanup also cancels the controller-owned intro dialogue, which was outside the NPC8 subtree. No change to normal reward/meter fade paths. Native laser root now checks cleared/null/retired selected slots via a narrowly scoped generated-source bridge for native builds; repeated-target mode still uses slot zero. No target count/order change or retargeting. This guards laser launch across native encounters, not just Gigralyph.

Validation: actual three standalone C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie tests native_battle_target_storage_test, native_linked_task_lookup_test and native_target_snapshot_test passed; exact helper and fixture blobs match. Tested exact cmake/native_laser_target_snapshot.cmake with cmake -P against supplied Azel battle/homingLaser.cpp, inspected diff (only root lookup changes plus include). These are controlled host fixtures, not real scheduler execution or full Vita compilation. The existing volley fixture was updated for pointer-backed records but not rerun. Previous full Vita build was d48694e. No hardware test.

Remaining: audit gun camera and selection reads on null/retired cached entries (do not reorder selected indices or silently retarget), actual actor/volley/overlay teardown ordering and retained-record heap usage, cancellation/restore of engine-owned camera on fault, form meter rewards and live scheduler execution. Verify exact dependency APIs and full build/regressions, then activate 06054078 while preserving 060629FC. Public dispatch still disabled; 2D.3 Lathum and 2D.4 result/progression remain. Failure still holds formation activity instead of false victory; recoverable manager-level return is not implemented.


### 2026-12-02: user build confirmation, gun/camera guards and source activation

User reports successful work-computer Vita build after pulling the 94d73f9 checkpoint; exact local build log/HEAD not supplied. Remote subsequently verified 7086f2c, an artwork-only commit (bg0.png, startup.png, template.xml), preserved in all new commits. The build report covers the earlier controller and target-lifetime changes, not the subsequent functional changes below.

176109b guards native gun root selected slots and Tri-Burst adjacent indices, gun selection and camera reads, and engine laser selection markers against null/retired entries, retaining original positive registry-state check for gun creation. Missing selection before commit cannot start the energy-consuming phase; after commitment retain the last valid camera point and original timing, no compaction or replacement target. Exact CMake transformation tested on supplied Azel gunShotRootTask.cpp and battleEngine.cpp using cmake -P. Updated native_target_snapshot_test passed C++17 -Wall -Wextra -Werror ASan/UBSan.

ab2176f contains controller failure once: logs, restores an active boss cinematic camera using existing native camera default/preset/reference functions, then cancels linked intro and NPC8 tasks. Camera guard checks cinematic controller mode/intro phase, engine flag800 and engine418/424 pointer identity; this is a conservative host failure-path ownership heuristic, not a new authored sequence. No attack-complete flag, result or count reduction. Focused native_gigralyph_fault_cleanup_test passed ASan/UBSan (384 mode/phase/flag combinations, repeated cleanup). Native allocator Delete resets slot ownership when NPC8 subtree is retired; no duplicate decrement of NPC8. Recoverable manager-level abort remains outstanding.

077532d connects original 06054078 to the native scheduled Gigralyph/Gigra formation via generated BTL_A5_2_data.cpp only in LAGI_BATTLE_NATIVE_BUILD. Original 060AEEC4 points to formation row 060AEDC8: factory06054078, argument0, mask1, next factory pointer0. Azel battleEngine_UpdateSub1 passes the long argument and row index (0), not the mask. Original factory stores R5 at controller+64 (060540AC), low R6 at+18 (060540B4); host stores both and checks the sole authored row, subbattle0, live turn task and overlay data before initialization. Invalid metadata/arguments enter existing fail-closed scheduled controller rather than produce victory. Factory allocation failure logs and is not a validated recoverable path. Arena dispatch060629FC remains unchanged. PRG SHA256 verified; garil_gigralyph_factory_test passed ASan/UBSan against actual BTL_A5_2.PRG including corrupt row rejection; exact CMake transformation tested with cmake -P on supplied Azel BTL_A5_2_data.cpp and inspected. All new fixture/helper/script blob hashes verified. No full compile/link/package, actual scheduler encounter run or complete regression rerun for these three commits.

Activation is a source milestone, not 2D.2 gameplay acceptance. Before the final 2D.4 hardware gate, run full native build and all available regression fixtures (including revised volley fixture), verify actual scheduler/overlay heap cleanup, peak retained target memory, meter reward behavior, and remaining cached-target consumers during Berserks (notably direct snapshot accesses in berserk_laserStorm.cpp and berserk_berserkerRage.cpp, separate audit). No assertion that those unreviewed paths are safe; no hardware test requested here. Next primary implementation: 2D.3 Lathum original death/formation activity audit, then 2D.4 boss results and story return. Keep activation and source fixes distinct from actual hardware parity.


### 2026-12-02: Lathum death audit and first boss-result checkpoint

09e88a3: native death routine06055A4C and update06055EF8 traced against original BTL_A5_3.PRG. Normal death gates/timers retained (240 signed counter expires after241 decrements; camera restore and engine100, then15 hide). All 13 damageable group targets retired; core11 hotpoints disabled. Host phase2 activity-until-hide guard differs from original phase2 no-count behavior; intentionally retained pending real scheduler/engine and hardware acceptance. Detached dragon-owned defeated meter safely, preserving reward bits9; missing/finished meter fails closed with running activity. Actual production death callback fixture passed ASan/UBSan with original PRG and controlled services. Other init/camera/dialogue/ring and teardown checks remain.

0323f8d: original BTL_A3 06061318 selects five exact growth encounters including Gigralyph11/0, not Lathum12/0 or Pgoraias1/15. Special branch stages next level capped7 and unlocks original item table060A96CC; helper and original-data fixture passed, but live result task still missing. Ordinary return remains unchanged. See GARIL_BOSS_VICTORY_AUDIT.md latest follow-up for exact callbacks and next implementation order. Next primary work2D.4 native 06060D7C growth task, then dispatcher and actual field/story return. No new full Vita build or hardware execution; no intermediate hardware test requested.


### 2026-12-02: original growth timeline and camera resources

404bf73 implements original 06060D7C timeline in a hook-based helper: phase0/1/2 resource gates, phase3 shared counter and eleven subphases, pulses at3/46/91/136, 40/80-update morph weights, growth effect at180, replacement and commit gated separately, followup340, camera restore346, phase4 old counter>90 exit (92 passes). Late host load that misses exact followup fails closed; no live task hooks yet. 49886ff decodes actual MDLCHG.MCB key4, 349 authored eye/target/roll samples with signed scaling and bounds checks. Both tested exact blobs passed C++17 ASan/UBSan using original PRG/MCB. See GARIL_BOSS_VICTORY_AUDIT.md latest section for 1ST_READ temporary resource allocation, readiness latch, morph and commit trace. Next connect typed temporary model/pose/texture ownership and native camera/visual/stat hooks; original result dispatcher remains unchanged. No full Vita build or hardware test.

### 2026-12-02: staged resources, native mesh and pose operations

18d0aba stages all current/optional transition/next base files independently with original source/replacement readiness latches and bounded native mounted-disc adapter. 320b02e connects typed body/shadow two-source mesh operations to existing model cache retirement, including original asymmetric vertex capacity and preserving destination indices. c5b6b64 captures live pose translations and private hotpoint snapshots, blends only nonroot translation and hotpoint coordinates with original single-accumulator arithmetic. Three new original-data C++17 sanitizer fixtures passed; exact tested helper/test blobs and native inc blobs verified. Actual native adapters included in battle-model TU but not compiled by fixtures or called by a scheduled growth task. Need temporary decoded bundle/VRAM ownership, palette/texture and active model rebind, actual camera/effect/replacement/level hooks and result/field return. See latest GARIL_BOSS_VICTORY_AUDIT.md. No new full build or hardware test.

### 2026-12-02: temporary texture lease and reversible growth model binding

3a614b1 corrects original palette length to 32 bytes per entry (eight longwords), stages live palette bytes in the original 0x4000 temporary VDP1 allocation with capacity/split-node checks and native texture invalidation. 7978e1e owns private raw/decoded body/shadow/pose caches, prepares geometry and pose plans, copies live canonical shape, binds temporary draw bundle/private hotpoints without changing canonical animation lookup, and unbinds/retires private meshes before releasing textures. Two new standalone ASan/UBSan fixtures passed; exact tested helper and test blobs verified. Native incs are included in the battle-model TU but not full-built or invoked in the live growth task. Next scheduled owner, actual MDLCHG camera, animation/palette/visual/followup, replacement/level commit and normal return. Keep actual allocator and model borrower lifetime audit open, including full compile/regression and no-transition levels. No hardware test requested.


### 2026-12-03: native growth camera child

b6f8a36 composes all349 original camera samples with live dragon anchor, grid offsets and auto-scroll using original callback0605F046; actual PRG/MCB standalone ASan/UBSan test passed and exact new helper/fixture blobs verified. 4b07bc1 adds typed scheduled camera child and engine-mailbox start/stop, original preset1 and interpolation/reset order. Native adapter source included but not full-built or called by the parent; no actual camera run. Parent growth task and model ownership binding, effect/palette, replacement, result and field return remain open. See latest GARIL_BOSS_VICTORY_AUDIT.md.

### 2026-12-03: scheduled growth parent and fail-closed timeline hooks

0d11027 prevents same-tick continuation after failed void timeline hooks; original-data timeline regression and 14-case fault fixture passed. cb5f3f6 connects native staged resources, lazy frame3 model context, camera child ownership and ordinary BattleEnd sibling handoff to a typed parent. Factory requires complete remaining service table, rejects duplicate activation and is scoped to Gigralyph and levels0..4. Result task may retire independently. Controlled parent fixture passed ASan/UBSan with actual MDLCHG bytes and native-service doubles, including 346+92 update timing and delayed fault cleanup. Exact tested new files verified. No live service table or dispatcher activation, no new awards, no full Vita build or actual scheduler run. Next implement real engine/palette/effect/replacement/followup/restore hooks and verify actual field return; see latest GARIL_BOSS_VICTORY_AUDIT.md.

### 2026-12-03: 2D.4B native engine and pulse integration

36836f9 binds previous camera retirement, original heading/position recalculation, frame346 default camera/reference and FOV restoration, scoped fault cleanup using existing Azel services. 3cccc8f binds original dragon status bit8000 producer and repairs existing native channel3 consumer: return timing10/20 and authored effect/base direction; other status channels unchanged. Original-data engine/pulse fixtures and extracted patched upstream draw fixture passed C++17 ASan/UBSan; exact tested blobs verified. Native adapters remain uncalled by production result dispatch and full Vita compilation outstanding. Five of ten parent callback slots now have implementations; refresh byte meaning, flag40 animation branch, actual effect child, clear/change flag lifecycle, replacement and overlay11 followup remain open. Earlier description of0604BCA9 as palette refresh is provisional. See latest GARIL_BOSS_VICTORY_AUDIT.md. No hardware test requested.

### 2026-12-03: 2D.4B.1 animation integration / 2D.4B.2 frame-control trace

ede4260 restores the authored dragon animation flag40 consumer in generated native battleDragon.cpp. Wait for end of current animation, start animation2/interpolation0 and always advance again (including on start); original 0609F47A advances once itself. Adds linked-dragon bit40 clear service at replacement readiness; original result-route producer remains inactive pending dispatcher. Original-data animation fixture, controlled native clear service fixture and exact new CMake fragment checks passed; no full Vita build. Six of ten mandatory callbacks implemented, production service table incomplete.

0604BCA9 identity now confirmed: graphics state+5 (Azel graphicEngineStatus.m5_isTildeDown), one-presentation VDP1 erase/background-polygon skip request, NOT palette refresh. MAIN06030BF4/06030B38 consume graphics+4 OR +5; +4 has distinct swap suppression. New original-data frame-control fixture passed against both actual PRGs. Neptune currently clears the direct final target or single sprite layer, no equivalent native consumption. Keep callback unset until correct VDP1 history/erase behavior is implemented and scoped to native presentation; do not substitute texture invalidation or a flag-only no-op. See latest GARIL_BOSS_VICTORY_AUDIT.md. Next B.2 renderer service, B.3/B.4 visual tasks, then replacement/progression, dispatcher and regression. No intermediate hardware test.

### 2026-12-03: 2D.4B.2A frame-control policy and two-bank ownership

42e4023 adds native_vdp1_frame_control.h and original-data fixture, separating the exact +4/+5 erase/skip/swap gates from conservative per-bank history transactions. The actual compiled ASan/UBSan test passed all 65,536 flag combinations and scene/gap/failure/duplicate/reset cases against supplied 1ST_READ.PRG; exact tested Git blobs verified. Helper not instantiated by production renderer yet. No new native build/hardware test. Renderer audit confirms current single sprite layer is always cleared and compositor eligibility is limited; direct target contains VDP2 and cannot be retained. Mode3 alone cannot distinguish battle from field. Next B.2B actual isolated GXM surfaces, physical erase/draw-bank ordering, accepted publication and reset path, then bind growth request only with a real consumer. See latest audit. Six of ten callbacks remain implemented; no live dispatcher or new awards.

### 2026-12-03: Hardware correction 2D.2R.1–2C source checkpoint

User reports Gigralyph disappears after Metabolize and battle never resumes, plus missing arena gradient. Hardware log task/material drops are consistent with retirement but do not prove fault; inventory generation unchanged. Original code replaces meter handles without old-null restriction; Gigra signal1 can arrive independently of large meter retirement. 86eb0e0 retires superseded borrower safely before entries25/26 are created, no synthetic reward; 223e71f restores event-only persistent diagnostic lines and precise transition failure stages (PDS_Log previously no-op); d098957 adds actual-command/controller/wrapper combined fixture with controlled engine services, original PRG/COMMON. Host sanitizer tests passed (350/126 updates, four successful ownership cases and two failure cases; separate 256 flag values). No full native compile, scheduler, real morph or hardware validation. Existing standalone updated fixtures not rerun. Actual failure is not confirmed. See GARIL_GIGRALYPH_GIGRA_TRACE.md. Next 2D.2R.3/4 authored arena line-color trace and implementation, then hardware correction validation. Growth B.2B remains deferred; six of ten growth callbacks unchanged.

### 2026-12-03: 2D.2R.3 trace complete, 2D.2R.4A producer/decoder implemented

44255d6 restores original BTL_A5_2 coefficient index copy order and missing RBG0 LNCLEN/KTCTL line-color enable bits via native generated source adapter. Actual original PRGs verified and 850 horizon/table scenarios plus 2048 bank/index cases passed sanitizer fixture. CMake adapter matched pinned Azel blob. 72cea97 captures line-color register state and adds tested RGB555 CPU palette oracle; 128 authored palette entries, sign/selector, wrap, mask, RPMD and mode tests pass. Neither commit draws gradient yet. Manual RPMD2 color source A even for B geometry; only RBG0 line insertion explicitly enabled, sprite CC != line insertion. Next 2D.2R.4B actual optimized/raw coefficient metadata transport and top/second-image compositor, NBG1/3 priority/fallback audit and real Vita validation. Preserve Metabolize correction and deferred growth work; see detailed trace.

### 2026-12-03 — 2D.2R.4B/C production source checkpoint

fecfb5a: actual RBG ratio shader line-color insertion; both row and per-dot projection routes read shared published coefficient/CRAM directly at native resolved texel. Correct mixed-endian CPU decoder. No extra render pass/texture allocation; 3 raw reads per eligible RBG top pixel. 8d876ae: gated battle matte exception, improved fallback diagnostic. 6dd6dc6: combined actual-shader host test passes 737280 original-palette cases and 524288 unchanged composition cases with ASan/UBSan; corrected decoder test passes. Tested blob hashes verified; PSP2CGC/native Vita build, GPU pixels and timing not verified. Scope is RBG0-only line insertion, not universal mesh/HUD tint. 2D.2R.5 hardware validation now due; validate Metabolize and arena together, do not assume actual bug resolved or attempt incomplete victory path. See GARIL_GIGRALYPH_GIGRA_TRACE.md for details.

### 2026-12-03 — 2D.2R.6A damage correction

Hardware confirms Metabolize reaches form2 HP2500; later frame3549 signal2 HP2381 both meter handles null and frame.damage failure. d02ca49 fixes repeat damage after intentional meter retirement while preserving original thresholds, signals and one-time rewards. Original-disc-backed production include fixture passed ASan/UBSan (repeat display, constructed two-hit HP2381, missing-meter/heap failure, prior cases); exact blobs verified. Transition fixture seams updated but not rerun. Specific original hardware failure sub-branch still not proven; full Vita compile and hardware validation pending. Next 6B positioning/camera, 6C indicators, 6D LNCLEN0012 combined insertion, 6E light beams, then 7 hardware.

### 2026-12-03 — 2D.2R.6B pitch/position correction

b769443 corrects native +29C field mapping in commands3/5/7: relative pitch offset, not X linear velocity. Verified from original 06059DEC vs 06059FDC, command literals and call order. Existing camera restore, altitude, speed, geometry and visibility preserved. Original-PRG-backed command7 actual production fixture passes all 101 morph position checks and 126-frame transition with ASan/UBSan; negative control old assignment fails on first update. Commands3/5 controlled fixtures pass. Exact tested blob hashes verified. Combined Metabolize fixture adjusted but not rerun. No native Vita build or hardware visual acceptance. Next 6C meters/damage indicators, 6D LNCLEN0012, 6E ceiling beams, 7 combined hardware.

### 2026-12-03 — 2D.2R.6C projection and indicator audit

c50d476 corrects original independent vertical scale in shared damage-display adapter. A5_2 and A3 native code both use second projection output for Y. All 2250 generated-callback host cases passed ASan/UBSan; old assignment fails negative control; exact blobs verified. Original meter colors, border textures, damage digit tables, form0 concealment and 30-tick refresh match source. b2ad487 adds scoped create/refresh/first-live-draw events; CMake generated source trace-only comparison passed. Full Vita compile pending. Earlier life-bar omission not yet explained conclusively; no forced visibility or asset changes. 6C projection correction implemented, visual acceptance open. Next 6D LNCLEN0012 combined layer/matte, then 6E beams, 7 hardware.

### 2026-12-03 — 2D.2R.6D combined line-color correction

1fde227 supports observed LNCLEN0012 without clearing NBG1 insertion. RBG0 keeps existing coefficient lookup, NBG1 selected dots use full LCTA word and saturated additive replacement instead of blending into composite world. Existing matte exception now eligible, priorities and opaque dots retained. Lazy no-blend program only, no extra framebuffer/pass/sampler. ca2bc6a exact production-shader host tests passed 36864 combined,110592 legacy selected-dot,4096 gate cases, negative control old shader fails. Existing fixture 737280 line-color+524288 inactive cases passed ASan/UBSan; exact blobs verified. PSP2CGC/GXM and hardware remain pending. Restricted to observed combined single-color state; NBG1-only/per-line combined not generalized. 6C bars remain unverified. Next 6E beams then test7.

### 2026-12-03 — 2D.2R.6E ceiling sprite restoration

11ce4c4 restores the actual VDP1 mesh distorted sprite draw from BTL_A5_2 06062B00 / MAIN0602F3E4: SCRBTLA5.CGB slot6, source+54, size0250 (16x80), CTRL1002 PMOD0580 COLR2220. Correct eight-row table order, ninth forward sprite, absolute Y64000, signed row cycle, threshold80000, resource pause and retirement. a55d9f8 original-disc-backed generated-callback host test passes ASan/UBSan (descriptors, actual command coordinates, task cycle/ownership, depth/screen clip, limit), mesh-off negative control fails. No new GPU pass/asset. Full Vita build and visual parity unverified. 6E implemented; next 7 combined hardware gate. 6C life-bar issue remains partial. Pause growth work until results reviewed.

### 2026-12-03 — 2D.2R.8A corrected thresholds and HP seeds

a49459a corrects SH2 MOV.W 85md scaled displacement (disassembler prints nibble, actual +4). Original four large thresholds1000/2500/2500/3500, final half1750, six HP seed/recreation sites verified directly. Previous zero/zero/zero/600 interpretation superseded. Actual production damage fixture and opcode-derived runtime fixture passed ASan/UBSan, 9508 threshold cases, six-hit HP2194/no signal, shared form2/3 HP, one-time reward/retirement, negative old-address control fails. Controller and combined Metabolize fixture expectations updated but not rerun. Vita compile/hardware pending. 6E ceiling beams accepted on hardware; 6A combat lockup not reproduced; remaining 8B HUD lifetime, 8C global quadrant WEAK, 8D gradient color, 8E GPU regression, 9 combined acceptance, 10 growth dispatcher.

### 2026-12-03 — 2D.2R.8B native sprite capacity correction

c8ebde3 fixes renderer starvation: latest hardware log has 22 samples with spriteSlotSkips>0, worst draws128 worldTagged128 skips252. Shared128-slot pool exhausted before foreground. Resize three vertex arrays to native combined 2x1024 packet slots, unify checked reservations, count all primitive overflow, preserve draw ordering and authored meter/digit timers. Host 380-command/2048-slot regression passes ASan/UBSan; old cap negative fails; exact tested blobs and all 3 renderer sites checked. No actual GXM/Vita build. Additional persistent storage and formerly dropped world effects may increase GPU cost; address gradient performance in8E, not by dropping UI. 8B source correction implemented, actual life-bar/digit presentation and meter24 refresh remain hardware acceptance items. Next8C universal WEAK,8D color,8E optimization,9 test,10 growth.


### 2026-12-04 — hardware acceptance update

User explicitly confirms phases 2A, 2B and 2C on Vita. Mark these accepted; do not reopen absent a new regression. This acceptance does not extend to Pgoraias (2D.1), Gigralyph/Gigra correction 8A/8B, Lathum parity or victory/growth. Resume 2D.2R.8C shared quadrant-sensitive WEAK presentation, followed by 8D line-color accuracy, 8E GPU optimization and combined hardware gate 9. Preserve existing target selection, damage, meter timing and ceiling mesh effects. No new build/test run in this documentation checkpoint.


### 2026-12-04 — 2D.2R.8C shared WEAK indicator correction

ced1db3 restores ordinary cursor update gates traced at BTL_A3 06068D3C/06068E44..76 and BTL_A5_2 060729D4/06072ADC..0E. Check allowed modes/input, engine flags bit8000, prelock byte+3A4, unsigned target damage weight+60 >10. The supplied pinned Azel battleTargetable.cpp blob b65be593 omitted the latter three gates and did not always clear stale DrawMethod. Preserve normal reticle bit20000/selected subtask1, existing quadrant/index/retired gates and registration/damage. Urchin already updates relative-quadrant weight per frame. ef38189 extracts the actual generated CMake update/draw guard with cmake -P and runs original PRG instruction/literal checks and 32768 combinations plus normal reticle, stale weight/disabled/index/retirement. ASan/UBSan PASS; exact tested fixture blob29ba9bfb1838fc5588c9a17442b237d8b7c38270 and adapter block matched. Full Vita build and all-encounter visual acceptance remain open.

### 2026-12-04 — 2D.2R.8D original arena palette correction

04b4b45 restores first palette DMA destination from erroneous CRAM byte000 to C00. Original BTL_A5_2 06062308..10 loads destination literal06062424=25F00C00, source06062428=060B09D8, size0200. Supplied SCRBTLA5.PNB two 2048-byte pages: all1024 A patterns select 256-color bank6, all1024 B patterns bank5. Neptune RBG palette decoding uses those bank bits. Original other DMA A00/800/440 unchanged. Host checked original opcodes, literal and all2048 bank selectors; actual adapter applied with cmake -P to exact supplied pinned env blob6617ef533ebc2cc7fc1bbf7674cd5e4b45e8e2a8; verified module blob8f454594a2a309cdeba8aa20af34087c9bcd06db. No fabricated color adjustment. VDP2 manual6.4/11.3 confirms RPMD2 A line metadata for both geometries and LNCL second-source insertion; retain authored additive CCCTL0152. This resolves a definite base palette mismatch, not proof of final gradient color parity. If horizon remains bright, use real register/CRAM/coefficient capture versus Saturn; do not arbitrarily reduce brightness.

### 2026-12-04 — 2D.2R.8E scanline line-color optimization

f7b64cd + 37d1ae2 add frame-matched 224-line RGB555 predecode into 256x1 ABGR8888 (1024 bytes payload); reject DKAx!=0, unsupported state, FP32 rounding boundary ambiguity, invalid source. Uses same KTAOF wrap, signed coefficient selector, LCTA and mixed endian CRAM as raw route. Exact host helper fixture passes 64512 authored palette row cases and all65536 RGB555 words. 5244d3e adds mode2 in existing compositor shader; 4bdd1d7 binds frame-matched row texture in sampler3, point filtered, allocated lazily with same mapped memory ownership as coefficient rows. Reuse existing full-resolution pass; no added render target/pass/sampler. Previous frame retired by existing final sceGxmFinish and producer slot protocol. Mode1 general raw route retained for per-dot/unsupported/allocation failure; mode0 unchanged. Log [RBG0LineColor] now includes lineRows=1 for optimized route. 757de4e + b1754a9 store actual production shader fixture: 96768 parity cases, line-color reads3->1 on RBG top; no line read for higher-priority sprite or hole. C++17 ASan/UBSan PASS, exact tested helper63957e928b650b53404da833014c08588f795fc6, shader6c7a535e976e27b5cc63bc7443cf61b114e0fc64, CPU fixturef1d410bbe9e0efae1adf10c9773b440d00d065e3, shader fixture8cb7b97630e492eafdb44dbb9ebf2f7c9ecc8d95 verified. GXM glue source reviewed only; full Vita compile, PSP2CGC branch behavior, actual performance and colors not verified. If compiler flattens dynamic texture branch, consider a statically specialized line-row fragment program based on hardware evidence, not a change to authored colors.

### Next: 2D.2R.9 combined hardware gate

8A/8B/8C/8D/8E source checkpoints ready for integrated Windows VitaSDK build with unchanged world_garil_profile. Hardware acceptance: complete boss phases with original HP thresholds and normal controls, meter/digits visible after Gigra emergence until authored retirement, no excessive spriteSlotSkips; verify WEAK in valid quadrants and normal selection/anti cursors in Valley and Garil, compare boss floor/sky gradient, preserve mesh beams/colors/matte/UI, [RBG0LineColor] active=1 lineRows=1 on row-constant state, compare ScenePerf/GpuPassTiming vs prior ~9ms baseline/~40ms regression. 30Hz is goal, not claimed. Battle award screen may still stop because 2D.4 dispatcher intentionally inactive; record progression and do not bypass. 2A/B/C explicitly hardware accepted, 2D.1 and 2D.3 pending full parity. Resume growth only after reviewing combined results.


### 2026-12-04 — 2D.2R.9 hardware acceptance

User submitted PASS for all eight checklist items after the 8A–8E implementation checkpoint: correct boss form damage requirements; correct health bar and damage number persistence; quadrant/vulnerability-dependent WEAK indicators; normal targeting reticles; correct arena horizon gradient; ceiling beams and mesh transparency; framerate improved toward 30 FPS; no new visual or gameplay regressions. Close this correction gate on user-reported Vita results and preserve the accepted implementations. No matching new log/video or measured frame-time figures were included in this submission; exact GPU timing, lineRows=1 telemetry, sustained 30 FPS and broader all-encounter coverage are not independently established. This is not acceptance of 2D.1/2D.3 or completion of 2D.4/2F. Resume 2D.4B.2B native VDP1 history/erase consumer at source checkpoint 42e4023 (policy helper already implemented), then B.3/B.4 effects and particle integration, B.5 lifecycle, C replacement/stat commit, D followup, E dispatcher/field return and F regression. Keep growth dispatch inactive until required services are real and complete. No new source changes or builds in this acceptance-only commit.


### 2026-12-04 — 2D.2R.8F.1 reopened gradient and performance gate

User clarified that camera rotations/cinematics intermittently restore the bright gradient and lower FPS; two Pludger encounters independently confirm quadrant-based WEAK visibility. Final boss defeat reaches success screen but does not dispatch the still-inactive 2D.4 growth path. Preserve 8A–C and ceiling mesh acceptance. Source log lagi(20261204-193414).log has 233 RBG0LineColor transitions: initial optimized + 116 fallback/recovery pairs; all report LNCLEN=0012 KTCTL=1111 RPMD=2 active=1. Both rowDecode and lineRows switch together. RBG0CoefficientRows earlier reports reason=1 (data eligibility, not allocation), but its 24-event budget is exhausted before the boss; no per-frame A/B coefficient values are recorded. Cannot infer the exact rejection per boss frame from this log. The archived Azel producer BTL_A5_2_env.cpp:17–50 calls writeRotationParams(-rotZ), :113–126 repeats for both planes. BTL_A3_map6.cpp:785–815 derives m54 from camera roll and focal length, m58=cosRoll, m5C=MTH_Mul(sinRoll,focalLength) in normal scroll mode. Genuine nonzero horizontal increments are therefore an authored possibility, not grounds to force DKAx=0. Archived renderer_vdp2.cpp:941–1006 truncates the low six bits of KAst/dKAst/dKAx; :1091–1142 extracts unsigned accumulator >>16, adds KTAOF only for scanline-constant lookup and uses per-dot increment otherwise. Current Lagi bridge converts unsigned KAst to one float, drops integer precision before the row builder sees it, and both builders reject nonzero DKAx or FP32 index ambiguity. Both causes need explicit accounting; raw-path visual mismatch still requires a real GPU comparison. Plan: shared integer address oracle, exact snapshot transport, bounded fast lookup for genuine per-dot coefficients, preserve unsupported raw fallback, exercise signed/unsigned wrap, rotation and both planes. Do not alter palette/gradient brightness or skip victory. Resume 2D.4 after 8F regression, not a premature dispatcher activation.


### 2026-12-04 — 2D.2R.8F.2–8F.4 exact coefficient paths integrated

Source checkpoint 3391f7d (additional full-raster regression fixture at 240f55b). Exact unsigned 32-bit Saturn coefficient words now travel with both published A/B frame snapshots; the row decoder and line-color builder share masked integer addressing, 16-bit coefficient-index wrap and VRAM wrap. Camera roll is preserved. When horizontal increment is nonzero, bounded affine spans provide exact relative origins and up to 1024 reachable coefficient entries. The existing 4 KiB coefficient rows remain the scanline path; a 32 KiB RG32F atlas handles supported mixed A/B per-dot states. A 16 KiB line-color atlas resolves supported single-LCTA-word per-dot states using the same address math and authored RGB555 palette. No new render pass, palette adjustment or forced DKAx=0. Unsupported spans, varying LCTA, allocation or program failures retain raw fallback; real GPU raw-path brightness disparity remains unverified. Monitor RBG0CoefficientLookup path=0 rows, 1 rejected rows, 2 compact, 3 unsupported span, 4 allocation failure, and RBG0LineColor lineRows=1 / lineLookup=1. Raw fallback is not removed.

Host C++17 ASan/UBSan regression results from the tested source blobs: 974144 integer address cases; 25213440 projected span cases; 13447168 mixed A/B lookup cases; 6702080 prepared coefficient shader samples; 6809600 original Disc 1 palette lookup cases; 345600 production line-color shader evaluations; 96768 existing row/raw compositor regression evaluations. Shader tests execute extracted production source with host sampling mocks, not PSP2CGC or SGX. Relevant commits 1991aad, d0ddf4e, 386f77c, a6759a4, 8b1268b, 182c4ed, 882024a, bdf46df, bc6613f, 06f36d6, 52cb0bb, 0f22ff7, 02ffc2a, de3e838, f470e7c, 3391f7d. Reconciled overlapping line-color definitions at 0f22ff7; verified the corrected header and live integration blobs. Additional service-transition fixture and expanded raster fixture committed; do not equate their presence with a completed native build. Full Windows VitaSDK/PSP2CGC build, GXM runtime allocation and timing, unsupported raw-path parity and hardware gate remain open. Preserve 8A–C/ceiling acceptance.

Next planned source work: 2D.4B.2B actual isolated VDP1 color/coverage history banks and erase/store/swap consumer, from 42e4023; then B.3/B.4 effects/particles, B.5 lifecycle, C replacement/stat commit, D followup, E real victory dispatcher/field return, F integrated regression. No growth service changed or dispatcher activated in 8F. No separate new hardware test requested; combine gradient/roll regression and victory progression at the planned integrated gate unless an earlier build/hardware dependency blocks further safe work.


### 2026-12-04 — 2D.4B.2B source checkpoint

Scoped morph frame retention request/receipt and GPU history replay consumer implemented through afb3c5c, host regression passed (201 authored requests in parent timeline; explicit failure containment). Source-level seven of ten mandatory original service groups implemented. Live victory dispatch is still intentionally inactive; remaining B.3/B.4 effect and particle, B.5 lifecycle, C permanent replacement, D special followup, E dispatcher and F regression. Actual Vita compile, SGX replay/metadata/latency and 8F rolled-camera gradient/performance hardware validation pending. No acceptance claim for the current hardware build.


### 2026-12-04 — 2D.4B.3/B.4 source/host checkpoint

Growth effect and particle tasks implemented in production battle-model source through 78c51f8; full original effect arithmetic, line lifetime/projection and controlled native-adapter fixtures passed ASan/UBSan. Eight of ten mandatory service groups now implemented. See victory audit 183047e and current handoff for exact source/fixture hashes and remaining lifecycle checks. No full Vita compile, actual scheduler or SGX validation; live dispatcher remains intentionally inactive. Next B.5 lifecycle, C replacement/stat commit, D followup, E dispatcher/return, F integrated regression. 8F hardware validation remains pending; no intermediate test requested.


### 2026-12-04 — B.5 lifecycle / C stat foundation

Authored completion receipt and actual scheduler-body host regression, capacity counters and original replacement stats transaction integrated at source/host checkpoint 2a5d133. B.5 scoped lifecycle verified with mocks; C model/VRAM commit remains outstanding. Stats helper not bound; eight of ten mandatory services remain. Parent regression updated but not rerun, actual native compile/SGX/hardware and raw reset behavior unverified. See latest victory audit and handoff. Next C replacement preflight/commit, D followup, E dispatcher, F integrated regression; no intermediate hardware request.


### 2026-12-05 — C replacement asset preflight and private staging

Source 9574785: original DRAGON1..5 MCB/CGB factory input preflight, wired into native staging; scoped exact texture write/rollback and private decoded-bundle ownership helpers. Four host fixtures passed ASan/UBSan, including actual supplied Azel decoder-body extraction. 65 corrupted input cases, 25 texture-pair cases, 15 decoder prepare/retire cycles. Texture and bundle helpers not yet bound to live commit; permanent canonical ownership and factory/publication still pending. Eight of ten mandatory services remain; victory dispatcher intentionally inactive. No new full native compile or hardware acceptance. See latest victory audit/handoff.


### 2026-12-05 — C canonical owner / checked candidate factory

Source 57526ee: opt-in ownership tracks all native lazy bundle cache entries; generated cache hook host regression 256 cycles. Checked unpublished dragon candidate factory and concrete disposer, original Disc1 five-model fixture with ten injected post-attach failures passed ASan/UBSan. Existing ordinary canonical loader still unregistered; published owner lifetime, global swap and transaction binding remain pending. Eight of ten services; dispatcher inactive. Actual native build/hardware not performed. Next C live ownership/commit, D/E/F; 8F remains pending. See latest audit/handoff.


### 2026-12-05 — C permanent replacement source binding

Source ad849cb: native canonical ownership for ordinary base levels0..5, menu borrower pin and identity guard, checked replacement service bound with exact texture/rollback and native stats/refill. Host combined adapter fixture PASS five sequential transitions, ten injected factory failures and precommit guards under strict sanitizers. Nine of ten mandatory service groups implemented; D authored followup, E dispatcher/return, F regression pending. Actual native compile, original model init integration, ordinary loader/menu behavior, sound-bank service and hardware unverified. See latest victory audit/handoff; no dispatcher activation or hardware request.


### 2026-12-05 — D authored followup

Source b7e3991: original frame340 VDP2 follow-up decoded and bound, two host sanitizer fixtures passed (13 ordered operations, 216 exact tile writes using actual supplied Azel font/icon bodies). Parent admission and postcommit identity checks added; expanded parent fixture not rerun. Ten of ten mandatory service groups now source-implemented, no live dispatcher activation. E result route06061318 and field return, F regression and native/hardware gate remain. See latest victory audit/handoff.


### 2026-12-05 — D regression closure

f2c2920: original parent fixture and expanded thirteen-scenario regression PASS under strict ASan/UBSan; frame340 followup, frame346 restore, exact 92-tick phase4 exit, fault containment. Both original-data and extracted native VDP2 followup fixtures rerun PASS. D source/host complete; 10/10 source services; dispatcher inactive. Resume E, then F and integrated hardware gate.


### 2026-12-05 — E dispatcher source activation / field continuity

Source 5248bf8: Gigralyph remapped11/sub0 success dismissal now calls assembled native evolution services, original award counts and flag; ordinary battle route unchanged, rejected handoff retains result. Authored frame340 clear fixed. Permanent dragon CGB saved-return provenance repaired. Four scoped host suites rerun PASS (dispatcher, parent, followup, five CGB transitions); updated receipt integration fixtures still pending. E battle-side source complete, actual scripted field entry/return owner unresolved (Garil COMMON encounter tables contain no subbattle11); trace this before declaring E closed. F full native build and integrated regression, 8F hardware gate pending. No hardware request.


### 2026-12-05 — E corrected continuation owner

a9767ce: actual hardware entry was status56->0B, direct story battle. MAIN0B exit authored bit58 and status0C, COMMON setup16 resolves TWN_E021.PRG (not a random-encounter return). Scoped native exit case and lifecycle/receipt guard queue0C once, explicitly hold pending because E021 native town absent. Original data and generated native gate fixtures PASS strict sanitizers, 960 decision combinations, repeat-update safety; prior parent/dispatcher/followup/return-span reruns pass. E021 native cinematic integration and updated combined receipt fixtures remain; F and hardware pending. See latest victory audit/handoff.


## 2026-12-05 — E.3 E021 initial implementation

c1de045 original E021 setup/EPK/script preflight, 296 reachable instructions (135 native calls, 84 frame waits, 20 unique targets). 9e96979 original RBG0 setup descriptors and nine of fifteen overlay-local script callback bindings, including actual masked fade adapter. Three host fixtures compiled/reran PASS with strict ASan/UBSan on supplied original PRG/EPK (17 scene mutations plus truncated PRG, 12 background mutations, 46 fade sites/84 channel requests/65536 priority pairs). Exact blobs verified. See [E021 trace](GARIL_E021_TRACE.md) for entry/cleanup addresses, resources, full callback inventory, RBG0 settings and next order. Remaining six overlay-local callbacks (camera/light/fades and descriptor model children), resident sound command, complete grid/EPK ownership, typed background Draw and town loader/teardown. No new production TU entry, pending0C gate remains. E022 and F pending; prior expanded replacement/graphics receipt fixtures still outstanding. No Vita compile or hardware request.


## 2026-12-05 — E.3E background and lighting adapter checkpoint

5f1d08d dual perspective rotation passes, 9ba23b0 resource-staged VDP2 initializer and local B plane-size/sprite-CCEN corrections, d2b0f04 native horizon packet adapter, f112aa4 directional light and static camera fade bindings. All seven E021 original-data host suites rerun PASS under strict ASan/UBSan; 802 simulated frame contexts, six rejected init preflights, 8144 mock packet writes, four camera call sites and 65536 priority pairs. See GARIL_E021_TRACE.md for exact addresses, hashes and native vs mock scope. 12/15 local targets have source bindings; actual typed background task and camera owner integration next, then three child factories, audio/EPK and town entry. No production TU/entry yet, pending status0C gate unchanged. No Vita build/hardware test; expanded replacement/graphics receipt fixtures still outstanding.


## 2026-12-05 — E.3E scheduled services / E.3F partial

d0e3b82 adds native-build E021 TU and typed scheduled background/camera factories (uncalled pending entry); actual Azel header syntax check passes using stripped host prelude, controlled owner fixture PASS 200 draws and lifecycle/fault cases. 42f6dc9 recovers 0605796E as actual palette sequence task under townVar0, five descriptors/75 frames, 80 clock scenarios PASS; original Draw-only vs host Update ordering remains to verify. 21124e2 recovers 208 timed effect rows and cursor, 201+7 original child dispatch groups, 32 clock/cancellation/rejection scenarios PASS; no live binder until both effect child factories implemented. 13/15 local script targets source-bound; resident4/5. All ten local E021 host suites rerun strict ASan/UBSan PASS, exact new blobs verified. Next E.3F implement060582B2 and060583FA typed child models, then060581DC scheduled dispatcher, and four streamed-model morph descriptors06059258. See GARIL_E021_TRACE.md for detailed original addresses. Audio/EPK, actual E021 entry/teardown, E022 and integrated regression remain. No full native build or hardware request, status0C gate retained; expanded replacement/graphics receipt tests still outstanding.


## 2026-12-05 — E.3F timed effects source integration

ed5cf7e original sprite frame/timing/clip validation, fe08564 slot2 resource-owned native scaled sprite factory, 13c5b11 one-bone animated model effect factory, 9ad53e0 timed effect dispatcher source binding. 201 sprite events / 7 model events, all 208 descriptors admitted, 3216 sprite and112 model clock scenarios, 1040 dispatcher receipts in five patterns and fault/lifecycle guards PASS strict ASan/UBSan. Isolated actual Azel header syntax check of new adapters PASS (stripped host prelude, not native build/link); actual child rendering/animation not tested. Source bindings14/15, final callback06059258 streamed-model morph four descriptors next. Need durable scene fault handling and palette Draw phase verification before entry; EPK/audio, town lifecycle, E022/F/8F remain. Only new three suites rerun this turn, old suite and expanded replacement/graphics receipt tests outstanding. E021 entry guard unchanged, no hardware request. See GARIL_E021_TRACE.md for addresses, data and exact hashes.


## 2026-12-05 — E.3F final streamed morph source binding

709ada4 exact original four morph descriptors and checked 32-bone/358-vertex/260-quad geometry and pose blend; 555e1e2 typed EPK actor receipts and draw claims; 6995049 E021-only packet split correction (16-byte header excluded); dfba82c native private morph child and final callback06059258; 0f52a5f original actor lifetime and generated packet regression. Source coverage15/15 overlay callbacks. Four new suites and preceding three reruns strict ASan/UBSan PASS; 36 original-data blend cases, four controlled task lifetimes/128 private meshes,17 EPK resource extents. Actual Azel header isolated syntax check PASS, not full native build or live execution. Incoming stream actor owns authored next mesh; actual deletion precedes nominal blend endpoint, do not force final tick. Last descriptor no timed blend. See GARIL_E021_TRACE.md for original addresses, exact hashes, lifecycle and limitations. E.3G resident audio0602C2BE and EPK command/clock/readiness validation next; E.3H allocator (unpaired slot4), scene entry and assembled callbacks/cleanup/fault containment, palette Draw phase and real retirement ordering pending. Previous expanded replacement/graphics receipt tests outstanding; earlier E021 suites not all rerun. No full Vita compile/link/hardware or E021 entry activation. Pending status0C guard intact; E022/F/8F remain.


## 2026-12-05 — E.3G partial audio/EPK checkpoint

7e1fece original bounded E021 EPK preflight:3714 packets/23679 nested commands,17 models,247 PCM packets/690074 samples,13 subtitles,6898 command frames vs6900 header. fdbb5e5 resident0602C2BE(2) source binding to worker single event and eight raw05 slot7..0 zero-volume ramp commands. 7e6237e E021-only bounded subtitle copy (3 actual unterminated records) and command-frontier clock guard; retain final2 source-frame gap at EOF. Three new strict host suites and six preceding effect/morph suites rerun PASS9/9, both generated transforms checked with extracted timer replacement, not full native build. All20 unique script targets have source mappings (15 local +5 resident), not actual assembled scene. Remaining E.3G startup sequence0A and sound100 readiness child0602C128 (trace documented), opcode2 font payload offset/endianness/ownership, actual PCM/ring-wrap/closure integration and scene fault receipt. E.3H town allocator/grid/entry/cleanup, E022, F/8F and previous replacement/graphics fixture outstanding. No live E021 entry or hardware request. See GARIL_E021_TRACE.md for exact hashes and limitations.


## 2026-12-06 — E.3G startup and font source checkpoint

f79bc5e native scene-owned startup audio readiness task and worker stop/load sequence0A + one-shot sound100; 5f64f4c original opcode2 packet+16 font payload, BE conversion, native list/close ownership, shared admission decoder; 527e45d startup task lifecycle and original PCM production-queue fixture. Five focused strict ASan/UBSan suites rerun PASS:81 bank selections,100 waiting/retry scenarios, actual task owner/rejection/retirement,1024 font ring positions/2048 frees,247 PCM packets/690074 samples each contiguous+wrapped and 44.1kHz, full3714 packet preflight. Exact blobs checked; actual worker execution, full native build, font rendering, scene-level cancellation/fault receipt and closure remain unverified. E.3H now assemble actual E021 grid/allocators (slot4 unpaired), entry/Delete, script bindings, preflight and failure/teardown ownership, palette Draw ordering; E.3I integrated regression. Status0C entry guard unchanged; E022/F/8F and earlier replacement/graphics tests outstanding. No hardware request.


## 2026-12-06 — E.3H admission and script assembly checkpoint

49b645f original five-entry DRAM manifest and one-cell grid preflight (19 placements,6 meshes,116 vertices,88 quads); b9d49ac assembled script binder with kernel precedence checks for all20 targets/135 calls; bc2cf38 mounted-disc admission using full EPK validator and64KiB read-ahead (90 underlying file reads vs7429 logical, all90 injected read failures close handle); b199c1b restore original palette Draw-only phase. Four new focused original-data fixtures built/reran strict ASan/UBSan PASS, exact tested blobs verified. Confirmed original final entry call allocateNPC(parent,4) after camera; unpaired DRAGONM1.MCB owner is town child; slot2 remains script initNPC-owned. Next typed native E021 loader/entry/Delete, main-logic camera collision bounds06062DB4/06062DC0 (shared initializer currently uses Ruins), fault/normal completion receipt, teardown/audio generation, then integrated regression. Admission and binder APIs not called by loader yet; contract map fixtures controlled, no full Vita build/actual execution; pending0C gate unchanged, E022/F/8F and previous expanded tests outstanding. See GARIL_E021_TRACE.md.


## 2026-12-06 — E.3H concrete overlay preparation

Resume verified59d3048 (four preceding commits and recorded host results). 6d1762a local main logic collision bounds from original E021 PRG06062DB4/DC0; actual generated-source test PASS original E021 and five unchanged path cases. 907222b concrete prepared sTownOverlay with validated PRG snapshot and one stable native setup cache, no scene publication; controlled fixture PASS100 reuse cases and admission/read/binding/active-owner/change rejection. Both new targeted host tests actually executed strict ASan/UBSan in resume container, exact hashes verified; preceding tests not rerun, modified optional admission output not integrated-tested with actual loader. Next actual owner-scoped entry, scene failure and completion receipt (cleanup writes state5/final frame even on abort), audio generation/ack, ordered teardown, then enable dispatcher/guard after regression. See GARIL_E021_TRACE.md. No native build or hardware request; E022/F/8F and earlier expanded replacement/graphics receipt fixtures remain.

 
## 2026-12-06 — E.3H scene receipt contract checkpoint

2cf596c: add main-task-thread E021SceneReceipt and immutable-by-convention owner/generation token contract (not yet bound to native entry). Begin rejects null/overlap, attach requires a unique live stream identity, naturalEnd requires exact admitted E021 bytes5850808/frontier6898/clock6900 at the verified natural terminal callsite BEFORE any stop/cleanup counter mutation. Early close cancels, incomplete terminal evidence fails, explicit scene faults and cancellation block acceptance; matching stream close and authored termination acceptance are separate, once-only transitions. Stale generations cannot mutate a reused owner address; retirement requires released stream and terminal outcome. Acceptance is a script completion receipt only, NOT authorization to advance module status before ordered cleanup and audio acknowledgement.

Focused host fixture compiled and actually ran with g++ -std=c++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie -Iinclude tests/e021_scene_receipt_test.cpp; ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 exit0. 100 complete reusable generations, stale owner/generation, wrong stream, duplicate calls, three incomplete terminal counters, early close followed by fabricated final values, absent stream, cancellation, late failure before acceptance and skipped script termination. Exact locally tested and committed blobs: header4d1ec03a97b84a4166b03df6fb3866734944921d, fixture07f5c816c7a6e6b8b639bd1e9976791caf5b6f29.

Next: trace actual native/generated townCutscene natural terminal path and confirm counter observation order (do not infer success from state5 or post-stop counters). Bind token at actual scene entry and stream creation; connect natural completion, error exits and pre-stop close hooks, authored terminateTown guard, child factory faults and scene cancellation. Audit actual scheduler and ordered teardown, worker generation/ack, then actual entry and integrated regression. The isolated contract test does not verify actual stream callbacks, audio worker or full native integration. Prior suites not rerun; no full Vita build, no activation of status0C, no hardware request. E022/F/8F and expanded replacement/graphics receipt fixtures remain.

## 2026-12-06 — E.3H generated native playback and termination hooks

Resumed verified a2f6018. Inspected actual supplied Azel-master/AzelLib/town/townCutscene.cpp and townScript.cpp and existing native CMake replacements. executeCutsceneCommands observes m88!=0 and metadata totalFrames<=m84 before stop; m28 counts bytes consumed (including header), m24 is read position. stopPCMStreaming writes terminal frame/state and closes transport, and updateStreamingFileRead calls the same stop on two I/O errors. Native PCM invalid-format branch also stops, whereas normal backpressure returns retry. Shared townIsCutsceneDone treats missing/failed/skip as terminal, and resident terminateTown immediately marks townDebugTask2 finished and closes all files. The resident map has precedence, so changing only overlay-local bindings cannot protect termination.

baa9e63 adds E021NativePlayback adapter and guarded generated-source transforms for native-build townCutscene/townScript. Explicit begin/retire remain for future scene owner; createEPKPlayer only attaches when E021 owns an entering receipt and successful native stream state2, rejects duplicate creation and failed initialization. Natural endpoint reports state4, file size5850808, total6900, consumed5850808, frontier6898, frame6900 before stop. Pre-stop invalidates stream binding before legacy counter writes. Two read failures, native PCM permanent validation/format errors, nonzero default-model command return, negative parser state and skip observed at Draw are connected; ordinary frame waits and PCM busy retries are not faults. Pointer-only stream notifications are synchronous main-task-thread calls to the currently bound stream identity with its captured entry token, not worker callbacks. Other scene children must retain explicit generation tokens. E021 resident terminateTown records once-only acceptance, returns -1 without receipt, and deliberately does NOT mark owner finished or close files; the future entry owner must consume the receipt and order actual teardown. Non-E021 paths preserve shared behavior. No dispatcher/status0C activation.

Local C++17 strict -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie, ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1: e021_native_playback_test PASS (100 complete generations, mismatched streams, stale tokens, six invalid terminal fields, duplicate request, failed attach, error/skip/early stop, late failure). e021_playback_transform_test.py PASS: applied new transforms via CMake -P to actual supplied upstream town sources with the existing native PCM replacement statement (locally extracted equivalent excerpt, not the entire CMake pipeline). Executed extracted real createEPKPlayer, terminateTown, natural terminal branch and pre-stop hook with controlled native types and simulated legacy stop counter writes; verified ordinary Ruins behavior unchanged, unowned entry rejected, normal once-only acceptance, no premature closeAllOpenFiles, early stop and incomplete EOF rejected, failed stream rejected. Actual town.h confirms townDebugTask2 and gCurrentTownOverlay types. Verified four exact tested remote blobs: header cae7a6026a524e59415fd339aec70f2b2420e611, test81db69ed6f11158aa83a7409ee9eaa353849d958, transform c1353af892fd8913fbc012b9d2527d72d5336f76, runner34b9ae4e41610c249e54884f9493e50e63eb7462; inspected committed CMake diff (11 added lines only). Full native generated pipeline/compile/link and actual stream playback not verified.

Next E.3H: worker generation/ack, explicitly trace failure paths that return no error (actor initializer/publication, task allocations, child factory faults), startup failure cleanup including null/unparsed metadata, script cancellation and final resource owners. Bind begin and retire to actual town entry/Delete, consume accepted script receipt only after safe resource/audio retirement and scheduler checks; never infer module success from accepted alone. Shared townIsCutsceneDone behavior remains for other consumers, not used as completion evidence. No full prior suite rerun, no live activation or hardware request. E.3I, E022/F/8F and expanded replacement/graphics receipt fixtures remain.

## 2026-12-06 — E.3H scene audio generation and worker acknowledgement

Resume verified50be529. Native audio audit: AudioEvent FIFO is single producer/consumer; producer previously treated enqueue of sound100 as finish, findSound(100) was logical routing publication, not 68K mailbox completion. Actual service_driver_commands reads timing byte0x4E0, returns while bit7 set, advances loading and emits up to8 commands then sets bit7. advance_loading_state case8 publishes ready sequence after reconciliation. Existing StreamedPCM copies ring payload to its own buffer; begin(0) requests consumer generation reset; service() observes it even when output ring full; active() is consumer-only. Preserve authored sequence selection0A, sound100(bank1,volume127), exit raw05 slots7..0(duration2); no new forced sequence stop or fade.

2ee9a44: E021AudioFence packs generation and phase in one 32-bit atomic (max generation0FFFFFFF, no wrap/reuse), acquire/release plus CAS. Generation is from the native scene receipt, not overlay address. Only one in-flight E021 event per generation. Queue-full start/ramp/retire rolls back the unaccepted event; prepare queue rejection records failure, not a successful ack. New generation cannot begin until old Retired. 035542a: native AudioEvent adds generation and E021Retire; actual process_audio_events delegates E021 events to typed worker adapter, ordinary cases unchanged. Stale events rejected before bank or command mutation. Worker-only pending ack serviced after actual driver and PCM service; requires loader finished, command/pending sound queues empty, 68K timing bit7 clear; prepare/start/ramp also require ready sequence0A and startup sound route still active. Startup task retains scene token, waits through accepted enqueue until Started, reports allocation/admission/worker failure to scene receipt and cancels on owner loss. Exit script passes current owner generation and latches admission failure. Retirement is FIFO fence after PCM closure and producer retirement, waits PCM inactive as observed by worker. This acknowledges driver command consumption and PCM reset, not audible output/fade completion, hardware sound timing, or ownership of all ordinary untagged events. No global audio stack or renderer changes.

Owner integration contract: begin scene receipt before startup factory; retain token until all child producers have retired. After successful script acceptance and actual PCM closure, require Ramped then request lagiQueueE021RetireAudio(generation,true), retry only rejected enqueue, wait Retired; if audio Failed or cancellation, latch unsuccessful outcome separately before requesting false-retirement from stable Ready/Started/Ramped/Failed. Pending Preparing/Starting/Ramping must settle before requesting retirement, and no new E021 generation until Retired. If no generation was ever admitted (Idle), distinguish initial admission failure from normal completion; never authorize progression. Worker unavailable/pending without drain must not synthesize a retirement receipt. A late audio failure can happen after script acceptance: owner must explicitly gate status0D on audio success in addition to script acceptance. Ordinary untagged sound producers must be stopped before requesting fence. Audit startup cleanup/null metadata and actual scheduler before releasing allocator borrowers; do not close global files in shared terminateTown. Need decide bounded fault handling for worker loss or persistent mailbox/backpressure before live activation.

Five host suites actually compiled and ran strict C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie (fence -pthread), ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1, exit0. e021_audio_fence_test:100 sequential generations, three failing stages,32 drain flag combinations,1000 concurrent generations/4000 state acks (atomic publication exercise, not actual event ring). e021_audio_worker_test compiles exact worker and producer inc against controlled loader/queue/mailbox/PCM: queue admission vs execution, stale events, loader readiness and mailbox busy, exactly eight authored ramp commands, PCM active blocks retirement, duplicate start, missing route, queue-full and unavailable worker. e021_startup_task_test executes exact task with controlled scheduler, waits100+100 updates,10 rejected starts then one accepted, only retires on ack, allocation/prepare/worker faults and owner loss. e021_audio_startup_test and e021_audio_exit_test rerun actual supplied TWN_E021.PRG and 1ST_READ.PRG; unchanged authored bank selection/command arguments, updated phase and owner guards. Source/fixture blobs exact locally tested: fence b53f5a06a4928dd3cfcfdba30f03946097dfd344, fence test2e0b9411e493fb2a249724791f3ede585512fc80; native audio header32019fabe1b150aa66a4b977b163ff5a9888b42c, startup helper193c8ab6689a174fb08d76cd48f47cc5ac84ff0b, playback header9dad3866df310302f453c51cec59f1008ab71326, worker b32b2d9aeb0278dfe1d5e6dc1014d574bf302840, producer5119e04797475d77f2d5f72c3279f61753f2fc94, startup task c32d0bd7bb31800ec4d5e19a79b9f211bb0a7b39, script0659df5774c88bd86bbf94a89f0aa2bf57d071c3, worker test d93e0c7847527989dcbaabbbaa46db7555b3ee51, task test d5f0ae6d06528e02d0c671568b401c7509774fdc, startup test acfda7ce615863e8de53e43f5e55844c1f9b3fec, exit test29cb371c658a064891b8d07bb9e8e753b8de70b0. Inspected native audio TU committed diff0b1faaf847fe8b7fd6afbdc0ea0bb551860a8774; full Vita TU/configure/build/link and real worker timing not tested, no ThreadSanitizer, prior full suites not rerun. No original game data committed.

Next E.3H actual entry/allocation and scene-wide child failure paths, including actor init/publication errors not returned by parser, startup null/unparsed stream metadata, authored entry order and slot4, stable overlay/setup, then ordered teardown with explicit audio/PCM retirement fence. Keep status0C dispatcher gate closed until integrated regression. E.3I, E022/F/8F and earlier expanded replacement/graphics receipts remain. No hardware request.

## 2026-12-06 — E.3H staged native town entry

Resume verified5924638. Re-inspected supplied Azel town/e006/twn_e006.cpp, town.cpp, townScript.cpp, townMainLogic.cpp, kernel/graphicalObject.cpp, kernel/vdp1Allocator.cpp and mainMenuDebugTasks.cpp. Existing startScriptTask publishes currentResTask synchronously; sScriptTask::Init resets collision/camera state but does not allocate slot2. Shared main logic Init publishes twnMainLogicTask. initDramAllocator consumes a null-terminated asset-name list synchronously, clears global DRAM file table, installs allocator and populates file sizes/zero refcounts; slot4 allocateNPC uses no adjacent CGB. Original E021 PRG literal and instruction assertions reconfirm clip0800/400000, DRAM B0000 and five-entry table0605E55C, VDP1 address25C18800/63800, setup0605E7BC, script06054174, projection01C71C71, and final slot4 call argument at060540C2. Earlier original entry and Delete traces remain authoritative.

eda5ec8: native E021TownEntry and unpublished lagiAssembleE021TownEntry adapter in existing native E021 TU. Requires live current town parent, idle receipt, no live prior script/main/camera task and successful prepared mounted overlay. Begins owner generation before publication/audio request. Calls existing native services in 11-stage authored order: audio, clip, DRAM, VDP1, register, script, background, main logic, projection, camera, slot4. Records attempted before invoking each service and completed only after postcondition; snapshots previous overlay/allocator roots, captures new roots and task identities for future cleanup. Verifies exact native DRAM manifest after init and before slot4, actual linked task identities, slot4 refcount1 and non-null model bundle/raw buffer without VDP1 allocation. Slot2 not preallocated; remains authored initNPC-owned. Failure latches scene receipt and stops further stages, leaving attempted state and owner for future teardown. Duplicate/rejected entry cannot replace active generation. This is not a live dispatcher; no caller, owner update or Delete installed yet. Do not use entry standalone until teardown is implemented. Legacy task/allocator functions may assert or dereference allocation failure before returning; stage postconditions are not proof of safe OOM recovery. Failed background creation may leave a linked finished child despite null returned, so owner must enumerate all children before freeing allocator roots. Entry preconditions alone are not proof of earlier scene retirement (finished linked tasks must be unlinked before dispatch).

Host test e021_entry_test.cpp compiled and actually executed C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie, ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 exit0, using supplied TWN_E021.PRG. Executes exact new entry adapter with controlled native services and actual original-data literal checks: complete11-stage ordering, eight injected failures (audio, DRAM table mismatch after root installation, VDP1 root not installed, script, background, main logic, camera, slot4 null model after refcount publication), stage masks, failure latch, no premature slot2 allocation, foreign owner/admission/duplicate rejection. Fixture manually resets controlled state between scenarios; does NOT exercise native scheduler/allocator cleanup. Reran with full actual grid header hash6a7dfd5750947b243f884d8a3ca9d406586e9564 and previous playback/receipt headers9dad3866df310302f453c51cec59f1008ab71326/4d1ec03a97b84a4166b03df6fb3866734944921d. Exact new tested/committed blobs header2ca1956de14fbe2304e99c44a0dfdcd7a090e447, adapter374521e86dee56d99316b6d57720898d3b4e88df, fixtureea71d3c21111dfe8713e0c68d060d49787975748. Additional isolated C++20 syntax check of exact entry adapter against supplied actual Azel headers (stripped PDS host prelude, declarations for E021 service functions) passed with no diagnostics; not full native TU, configure/build/link. TU include addition blob75fb44a68f8274ff7103167cb08b2556917b43a6. No original game data committed. Prior full suite not rerun.

Next E.3H: scene-wide child failure/stream null-metadata hardening and owner Update/Delete, audit native generated scheduler child-before-parent unlink/disposal and owner-global clearing. Preserve entry attempted state for partial initialization, stop scene producers and close PCM/stream safely before audio retirement, require Retired with successful ramp acknowledgement for normal progression, distinguish unsuccessful cancellation/fault from success and do not fabricate ack for worker loss. Restore allocator roots only if owned and after all borrowers retire; audit actual freeRamResources/vdp1FreeLastAllocation and global DRAM table lifetime, slot2/4, font and actors2/3/14, projection and module manager. Address persistent worker wait/fault policy before activation. Then dispatcher/pending0C and integrated E.3I regression; E022/F/8F and expanded replacement/graphics receipts remain. No Vita hardware request.

## 2026-12-06 — E.3H ordered teardown services and stream ownership

Resumed from verified34033a5. Audited actual src/integration/lagi_task_vita.cpp processTasks: finished task toggles DELETING, marks descendants finished and recursively processes them before its Delete; child Delete is not proof of unlink, and actual heap/disposer/unlink occurs on the next pass. Paused unfinished direct child skips its whole subtree; finished paused child still enters deletion. E021 teardown therefore must be pumped by a still-live owner before marking that owner finished, not from its Delete callback. Actual upstream npcFileDeleter::Delete cleans the bundle and VDP1 allocation then zeroes matching DRAM table refcount and owner; actual freeRamResources pops root and existing native CMake adapter lagiPopDramFileTable(prev) restores previous table. VDP1 pop restores previous root; parent heap owns allocator roots until final unlink. Existing module manager case0 observes finished overlay and can then advance status, so do NOT mark failed/blocked E021 owner finished or clear module reference as if successful. Actual upstream closeAllOpenFiles is empty; E021 explicit mounted handle closure is required.

f50fcd4: E021Teardown staged sequence: close stream, stop children, wait for actual unlink, audio retirement, allocator/resources, retire scene receipt. Candidate success requires accepted script, assembled entry and admitted audio; successful retirement requires Ramped and a requested/acknowledged Retired; pending phases/queue-full wait; worker loss latches unsuccessful outcome and blocks release without ack. No generation admitted is distinct partial failure. Late faults cannot become normal progression. The actual native close service pauses direct children before closing, preventing further script/producer execution between close and marking children finished.

cfe08cd: actual primary E021 stop adaptation with exact current scene owner and task-subtree membership; no unparsed m194 dereference or fabricated final frame, no foreign actor retirement, type1 actor owners marked only via linked subtree lookup; invalidate entity entries, close PCM lane, clear subtitle, track exactly installed font node and borrowed payload and release once (foreign/superseded font blocks quiescence, latches scene fault before beforeStop), close and null mounted handle, cancel pending read, set terminal state. E021 script delete marks task finished after explicit stream stop instead of manually invoking Delete and then invoking scheduler Delete again. Draw and remaining half-position guard failed/closed/missing streams. Export lagiQuiesceE021Cutscene for owner update; no attached receipt or retained font may remain. Generic native GFS_Close also fixed to match the previously installed LagiGfsHandle open wrapper: close_file(native file) and delete wrapper, NOT fclose(reinterpret_cast<FILE*>(wrapper)); applies to all native town builds. Existing ordinary stream stop semantics otherwise retained. This does not prove all failure paths in parser/model initialization or full generated pipeline.

2f0ef67: unpublished lagiServiceE021TownTeardown native adapter. Requires current owner/token; waits for accepted/failed/cancelled receipt or explicit abort. Pause direct children before stream quiescence; mark all direct children finished only after closure; wait actual empty subtask list (not finished flags). Require audio ack using existing generation API. Before popping either allocator root check exact current and next root identity, no remaining linked script/main/camera/grid task, no gCutsceneTask, all DRAM file refs and owners cleared. Pop owned DRAM then VDP1, reset projection, clear scene-local NPC/grid/task borrowed references, restore prior overlay, retire receipt. Does not mark parent finished or clear module manager; eventual owner Update/Delete must consume Succeeded separately from Failed/Blocked. Parent-owned heap remains for native scheduler final unlink. If retained font cannot be safely removed or worker permanently unavailable, blocks fail-closed rather than free borrowed resources or synthesize success. No new timeout, retry budget or reset policy yet.

Four targeted host suites actually compiled and executed strict C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 exit0: e021_teardown_test (100 complete lifecycles, staged waits, queue rejection, partial no-audio, late failure, foreign/unsolicited retirement, worker loss); e021_stream_close_test (failed Init without metadata/handle, early closure preserves frame, same handle once, owned vs foreign actor, exact font release and superseded font fault/recovery, foreign stream refusal); e021_stream_close_transform_test.py applied actual upstream townCutscene source with selected native GFS/PCM replacement excerpts, font and playback transforms via CMake -P, asserted hook placement and compiled/executed generated mounted GFS open/close functions with controlled disc service (100 handle lifecycles plus missing/null); e021_native_teardown_test executes exact adapter with controlled native task/allocator/audio state, paused children,100 waits while links remain, queue-full, foreign roots, outstanding slot4 refcount, successful owned-root restore, partial entry no prior-root pop, late worker loss, parent kept live. Two isolated C++20 syntax checks of exact stream-close and native teardown adapters against supplied Azel headers with stripped host prelude and SoLoud declarations passed. These are controlled fixtures, not execution of actual scheduler, SCSP worker, allocator implementations or full native TU/link. Exact local/remote new blobs: teardown header33d73702388d317b33e849a49d8d2e252814aa0a test f29d5ae4e97c74f05a09c7bc50631d89e90f57ea; stream API dbda93eea173cea8e663af309d70996f4df61c58 adapter b3a6bcc1a96c994aad2cdb5007bddb6a86e2de25 transform bf0eb433e437d3cbc00faeaa4fdd36c8b284d4e2 fixture15ec5e2602b04426abba2c109b2e6ca67770e9fa transform fixture f4a8266d8d881de263c9329b64ed9710d6e463bb playback header1d36fc236fffacbe4fc17ae226fbbf09348b6100; native exit header5c7e56d4c2298deccb6e9c07c58366ed35d8111e adapter ce5ff1cd2fb3962ad1092cf0bd1a54e11dc9b6e5 fixture a0c1587cc9a1b3af0f1ea67c9a74a25e6c13da89. No prior full suite rerun; no full Vita build/hardware request.

Next E.3H finish owner/fault integration: install actual town parent Update/Delete (hold module manager while Pending/Blocked/Failed, only clear/finish on authorized Succeeded, explicit safe error/reset policy); audit real scheduler execution and concrete task disposal, remaining actor init/publication and timed effect/morph/palette factory errors which do not propagate to scene receipt, metadata parse failure and allocator failure before legacy return; verify font mismatch/worker persistent fault recovery policy. Integrate full owner lifecycle without dispatching until regression passes. Then dispatcher and pending0C gate; E.3I full native configure/build/link and integrated regressions, E022/F/8F and expanded replacement/graphics receipt fixtures remain. E021 live dispatch/status0C unchanged.

## 2026-12-06 — E.3H native owner lifecycle and child fault propagation

Resumed verified370927e. Actual supplied Azel loadTownSub creates townDebugTask2Function via createSubTaskFromFunction, loadTownPrg calls overlay start, returns townDebugTask2; manager assigns m8 after overlay call returns. moduleManager_Draw case0 can mark m8 finished when nextGameStatus is pending, or advance when m8 null/finished. Existing townOverlayDelete clears manager pointer on Delete, before scheduler unlink. Actual Lagi processTasks invokes manager Draw before child Update; first finished pass runs Delete, second finished pass unlinks, drains native heap if enabled, then invokes registered concrete disposer. A guard must precede generic exit fade/forced finish and hold across BOTH passes.

f8999b5 adds unpublished lagiStartE021TownOwner callback, verifies exact current parent type by identity and direct linked child of live gModuleManager, installs native m_UpdateMethod/m_DeleteMethod and concrete disposer before assembly, retains E021TownEntry and E021TownExit. Partial admission retains parent; rejects duplicate/foreign entry. Update services ordered teardown while parent alive; any unexpected pending external status, mismatched manager or worker failure latches abort. Blocked teardown retries without freeing borrowers; failed/cancelled result holds owner and logs reset required, no invented game status or success. Only Succeeded with actual empty child list, idle receipt, same manager/owner and no abort authorizes markFinished. Delete clears manager m8 and townDebugTask2 only for authorized success. Registered disposer verifies actual unlink, then releases guard. Unexpected owner disposal clears dangling borrowed pointers but retains sticky manager hold independent of m8 (does not prove safe resource teardown under forced ancestor shutdown). A request appearing during final unlink also holds progression. CMake native moduleManager_Draw guard inserted before existing generic exit fade and switch; both trim/non-trim native-build branches. No dispatcher points to this callback yet, no pending0C guard changes. Persistent failure currently fail-closed; no in-game reset/recovery implementation.

5adcff5 adds captured child generation fault latch to E021NativePlayback. A stale/foreign token cannot report; accepted script receipt remains immutable but childFault persists until owner retirement and owner Update explicitly aborts on it. Expected child loss after natural completion is not failure. 967df8a wraps six validated local script callbacks (camera light, fade in/out, palette, timed effects, morph) to latch negative returns even when authored script ignores them; guard is applied only to validated E021 overlay map, no resident precedence change. Palette/timed/sprite/model/morph adapters retain captured token, report clock/dispatch errors, null allocation returns where service returns, and report unexpected owner loss for palette/timed/sprite/model only while entering/playing. Morph replacement is authored behavior; do not label normal actor replacement a fault. Timed scheduler reports incomplete row count at done; actual original PRG final six rows remainingHalf869/867/866/865/864/863, terminator zero. All 208 dispatches should have occurred well before natural EOF. These five changed task adapters were source-reviewed but their original dedicated fixture suites were not rerun in this session.

2545003: original E021.EPK actual 5850808 bytes header 0000001801100000562200000000003c00001af400000e82 (24 bytes, mono16, 22050 Hz,60 Hz,6900 frames,3714 packets). Guard native state2 before in-place endian conversion: wait until at least24 bytes read, validate exact original header, buffer capacity/file size/metadata identity, latch parser failure and set negative state instead of falling through to unparsed metadata. Playback-start rejects missing/invalid owned stream, and opened GFS handle now closes on failed initStreamingHandle. Applied exact new transform to previous session's generated_close.cpp (selected earlier transforms, not full pipeline). This does not yet guard all model allocation/initialization failures or actor receipt publication.

Actually executed four targeted host regression suites strict C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie, ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1, all exit0: tests/e021_owner_test.py compiles actual owner adapter with controlled native types/services and exact processTasks function body copied from fetched source (runner extracts the actual body when run in repository; native heap cleanup macro disabled in fixture), seven scenarios including success across both passes,100-frame wait, blocked retry, pre-admission reject, partial failure, external status, audio failure, unexpected disposal, late request during unlink; e021_child_fault_test 100 generations across script fault, unexpected child loss, stale token and late post-acceptance fault, owner test rerun after latch integration; e021_fault_bindings_test compiles exact guard-install adapter with typed controlled maps, all six callbacks and unchanged unrelated binding; e021_stream_header_test used actual extracted Disc1 E021.EPK, 24 incomplete reads and24 mutated bytes plus null/capacity/file length checks. Isolated C++20 syntax check actual owner adapter against supplied Azel headers with stripped host prelude passed; CMake -P guard applied to actual upstream moduleManager.cpp and inspected first guard placement. Full native build, full generated pipeline, actual scheduler heap cleanup and complete child adapters not validated. Local/remote verified hashes owner API7339c80377a1504f5274a2a08de3235b8251f2e0, owner adapter22b70e720b030a9c2ff7af4d62f93b0ba24e09ec then c47feed1a6f49ddceda46fe5ec48066e38025e48, module transformb2ff47d0c050c1048ed4fca7fa89b145c4c0e2d2, owner fixturec9875fd29559a612d4f975d27a7390d98624dd36 runner5258d0127d4e20c2a017a7b177d2f36aded9c494, playback73ad661b0ccba4d27be19a6791997535a2dfeeb4, child fault header339e02d2b0b9ac72e7d078aa1cda6420cfb9ce97/testcd06b475b4e4df2189653a9146c76c88a2edc649, bindings adapter167d806d613f23cbf966ce30468e08d38c863086/testf99922a73e37547942ab5badd895093277ccd841, stream header d9a6ae8526d31fe8a76b849757903c85c4091611/transform76340dc463e37d490d2e78e3d1af287d2fd53edf/test802243671825704e6253ecd79b54ef4c0853932f. No original game assets committed.

Next before E.3H activation: propagate actual cutsceneCommandDefault init/publication failures (current void publication can silently reject; actual original EPK 17 model commands, four required morph entity0/1 receipts offsets2BC/2323BC/3557D8/4182F8 with MCB15964 and CGB13440/13472; other entity IDs not subject to morph receipt; guard raw bundle/texture and hierarchy/pose before deref, avoid duplicate actor deletion), audit current native allocator OOM path (legacy new/malloc may fail before check), run existing actor, morph, timed effect, palette, background and playback regressions after edits. Check actual state2/stream teardown combined generated pipeline and owner against real allocator/scheduler/PCM services, fault recovery policy and pause handling before enabling dispatcher. Need ensure ordinary loadTownSub caller returns held owner on admission failure, avoid status0C bypass; original module exit0C requests0D only after owner successful unlink. E.3H remains9/11 completed with teardown integration in progress; E.3I full Vita configure/build/link and integrated regression, E022/F/8F and expanded graphics/replacement receipts remain. No hardware request.

## 2026-12-06 — E.3H streamed actor admission and regression checkpoint

Resumed verified02267ad. Re-inspected supplied Azel townCutscene.cpp, task.h, kernel/fileBundle.cpp, kernel/vdp1Allocator.cpp, mainMenuDebugTasks.cpp and existing native generated actor transforms. The original default command allocated and published an entity before verifying the DRAM/VDP1 allocations, hierarchy, pose and init3DModelRawData result. The previously added morph publication was void and silently rejected invalid receipts. Actual allocator's first-fit split dereferences m4_nextNode without checking for exhaustion. Generic native generated cleanup already frees s_fileBundle raw buffer, deletes wrapper and nulls both allocation fields; do not repeat the release outside scheduler Delete. Shared task allocation uses malloc/memset before caller can check a null result; this checkpoint does not solve all legacy OOM paths or cached decoded model lifetime.

a520db0 adds E021ActorPacket exact admitted packet shape checks (17 packets, entity0/1 four morph source packets, all original hierarchy key4; entity1 admits both13440 and13472 texture lengths). Reject malformed extents, unsupported entity, occupied entity slot, missing/finished/foreign currentResTask subtree, invalid stream ownership or unavailable VDP1 first-fit/split node before creating task. New late CMake transform after native playback/close/header preserves non-E021 shared construction, but for E021 initializes owned bundle/allocation pointers, registers concrete actor disposer, checks DRAM allocation and nothrow wrapper creation, checks VDP1 return, revalidates resident copied model using existing e021EpkModel before unchecked native hierarchy/pose decoding, checks hierarchy/pose and init/draw result, only then publishes native entity. Morph entities0/1 require successful bool lagiPublishE021StreamActor; if publication rejected, clear entity and mark child finished. Other original entity IDs do not require morph receipts. Default command error now latches stream failure and negative parser state, not repeated attempts at a permanently rejected packet. No changes to authored timing or packet order; no game assets committed. Non-E021 legacy behavior remains except the now-unnecessary morph publication no-op is omitted.

Actually compiled and ran three targeted host suites strict C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie, ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1, all exit0: e021_actor_admission_test against original 5850808-byte E021.EPK, all17 model packets/four morph packets,85 rejected packet mutations, bounded VDP1 first-fit checks incl exact-fit without spare, no split node, exhausted/invalid/cyclic free list; e021_stream_actor_test updated to assert publication result and retain prior foreign/stale/replacement claim checks; e021_actor_factory_test.py applies actual previous actor and new admission transforms via CMake -P to supplied upstream source with selected generic relocation and parser fault replacements, compiles exact generated factory function against controlled native types and services. All17 original packet headers/payloads, four required publications,17 duplicate-entity rejections, nine injected failures (task return, DRAM, VDP1, resident model validation, hierarchy, pose, model init, missing draw function, publication), finished/foreign resource and exhausted free-list rejection. Factory fixture uses controlled contiguous packet copy, model validation, allocator and manual retirement; does NOT execute actual native model decoder, ring wrapping, scheduler Delete, VDP1 allocator or full generated TU. Additional CMake -P applied actual preceding actor transform and new late transform to previous selected generated_header.cpp; isolated C++20 syntax-only check exact generated actor class/factory against actual supplied Azel headers with stripped host prelude and service declarations passed.

Also freshly recompiled and ran 14 available prior focused host suites with latest playback header and strict ASan/UBSan flags (all printed PASS): e021_child_fault_test, e021_fault_bindings_test, e021_stream_header_test, e021_owner_test (seven scenarios), e021_entry_test, e021_teardown_test, e021_native_teardown_test, e021_stream_close_test, e021_audio_fence_test, e021_audio_worker_test, e021_startup_task_test, e021_audio_startup_test, e021_audio_exit_test, e021_native_playback_test. Original-data inputs E021.EPK/TWN_E021.PRG/1ST_READ.PRG. These were retained local fixtures from prior checkpoints, not a complete fresh repository build; dedicated palette/morph/timed effect/background/sprite/model task regressions were not rerun in this session. Exact new local/remote verified blobs: admission c8333167f6d8b52c1da2db9cd26475f95cc2d3ae, transform00e53f42d2d2c4f748bf52b75f05cd62919622e7, admission test e9b96103257123ad6e440cf9f7c9fb351e183cfd, factory runner8bf4efc28f23badeae47607983adb762fe80f764, factory fixture9f28cf62a49bf91229e1ea905072a3c51a76cef5, stream actor header0261fafc5c6857a4cd2dee80c388786260ef92e5, receipt adapter ef3e5c39298912c8c7997f40f71ae9c3ce3e4181, receipt fixture6971a2eb8f06ed4840f6dcbdac33eb262da8840a. CMake pipeline integration blob31049d18a1f98af656eff031cbbf8fde25d5d933, full configure not run.

Next: rerun dedicated effect/morph/palette/background and actual combined generated pipeline, review scene-wide remaining child/fault and pause paths, audit actual decoded model cache and native task allocation failure contracts (not all legacy OOM safe). Verify full native configure/build/link with Vita SDK and integration of scheduler/allocator/PCM before activating dispatcher; maintain fail-closed recovery policy until explicit reset handling is safe. E.3H9/11 with ordered teardown/fault containment closeout in progress; no status0C guard release, no hardware request yet. E.3I/E022/F/8F and expanded graphics/replacement receipts remain.

## 2026-12-06 — E.3H ordered teardown/fault containment source closeout

Resume verified8ce3ead. Audited actual supplied Azel fileBundle.cpp/h, graphicalObject.cpp, town.cpp, townScript.cpp, townCutscene.cpp, task.h, native scheduler, native loadFile and render retirement. fileBundle caches contain raw model/pose/animation/hierarchy pointers without owning deletion; existing canonical dragon cache-miss adapter can record these before first decode. Native EPK actors use dramAllocate malloc-backed bytes, while native NPC loadFile uses new u8[]; never free them with interchangeable deallocators. Original E021 script at06054174 opcode7 invokes resident initNPC0600CCB4 with argument0 (verified original PRG at06054178). One setup uses slot2 and owns CGB51616; slot4 is separate model only. Shared runScript executes multiple opcodes in one Update; a negative or latched child fault is not inherently an interpreter yield. Global pauseEngine[0] suppresses Update but not Draw in actual processTasks; an owner fault while paused needs a cleanup-only pump.

0a197d8 adds borrowFresh to existing CanonicalDragonBundle without ownership of external wrapper/raw bytes. E021 native decoded-cache registry tracks borrowed actor bundles and adopts fresh NPC loader bundles only for linked scene-owned subtrees, before cache misses. Existing canonical fileBundle hooks record decoder objects; retire_native_model before deleting meshes preserves renderer snapshot contract. Actor Delete retires decoded caches before existing raw/VRAM release; NPC cleanup retires adopted new[] payload and wrapper instead of legacy dramFree. Native teardown refuses allocator-root pop while any E021 decoded bundle is registered, in addition to child unlink, audio retirement and allocator/refcount checks. Non-E021 registry behavior unchanged.

c2d3a69 adds stream-retirement-ready guard (no retained font and no attached receipt) used in both native Draw terminal paths and authored townDeleteCutscene. Font mismatch latches generation fault even if script already accepted; stream remains linked while closure retries rather than freeing the borrower with an outstanding font. Null/unlinked/foreign stream queries no longer dereference missing stream; attached receipt loss reports failure. Guard failed ring-buffer allocation before open; register E021 primary stream concrete disposer. Native owner Draw pumps only pending teardown or fault/abort/worker loss while globally paused, never advances normal paused playback or fabricates an acknowledgement.

269a877 adds same-frame runScript loop yield at the next authored cursor when E021 receipt idle/accepted/failed/cancelled or child fault latched; failed terminateTown acceptance latches fault rather than leave unfulfilled completion pending. NPC scene resource factory checks VDP1 first-fit/split capacity before allocation, reports unavailable allocation and failed CGB read, registers concrete scene-owned npcFileDeleter disposer. E021 initNPC validates original one-setup/slot2 data and linked loaded model/texture resource, correct minimum texture extent and no latched fault before shared grid initialization. Non-E021 callback/interpreter flow retained.

Actually executed seven focused closeout suites strict C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie, ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 exit0; all rerun after final changes. e021_borrowed_cache_test 256 paired owner cycles and duplicate registration/reset; e021_bundle_cache_test.py actual generated upstream fileBundle.cpp with existing native canonical hooks and controlled decoder/renderer objects, 256 paired actor/NPC lifecycles,2560 mesh retirements, mixed malloc/new[] ownership, wrong-kind rejection; e021_native_teardown_test exact adapter with retained cache blocking both allocator pops; e021_owner_test.py actual processTasks body excerpt with controlled native objects/services, nine scenarios incl ordinary pause stays paused/no updates, external transition and child fault while paused; e021_stream_close_test exact native adapter retained font retry; e021_retirement_guard_test.py exact generated Draw/query/delete callbacks with controlled stream service; e021_script_containment_test.py extracted real generated loop guard/terminateTown/initNPC, simulated two-opcode script stops after first fault, rejected early termination, normal acceptance yield, bad setup/missing slot2/undersized texture reject, valid grid and ordinary town behavior. Existing canonical_dragon_bundle_test.cpp (hashfa0e9037184274825c3cc96b3de2f77696e831c7, actual unchanged fixture/type header/cache transform) rerun via equivalent local generated fileBundle runner,256 cycles PASS. Actual new CMake transforms applied against supplied Azel source and prior selected generated actor pipeline. Isolated C++20 syntax checks of generated NPC cache/fault TU and updated owner against supplied headers/stripped host prelude with bgfx/renderer declarations passed; not full build. Original-data confirmation initNPC argument0. Exact local/remote new source/test hashes checked for each implementation commit; no game data committed.

Status: ordered teardown and fault containment implementation checkpoint closed at source/targeted-host-regression level, E.3H source checkpoints10/11; dispatcher remains gated. This is not integrated runtime acceptance: full combined generated source configure, Vita SDK compile/link (arm-vita-eabi-g++ not installed in this host), actual native scheduler heap and real worker/renderer integration still unverified. Dedicated effect/morph/palette/background suites modified in earlier checkpoints have NOT been rerun in this session; include them in the activation acceptance gate. Legacy upstream task new/malloc/memset and decoder allocations can still fail before returning, no claim of universal OOM recovery. Persistent worker/font/foreign-root fault holds progression fail-closed with reset required, no in-game recovery policy invented. Forced ancestor shutdown is not covered by successful E021 retirement. Next: activation closeout run remaining component suites, validate combined generated pipeline and full Vita build; wire E021 dispatcher with held-owner admission and status0C release only once integration passes; E.3I integrated regression and hardware validation, then E022/F/8F and expanded graphics/replacement receipts. No Vita hardware request yet.
