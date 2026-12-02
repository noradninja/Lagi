# Garil Lathum and boss victory audit (2D.3–2D.4)

## Source identities

Disc 1 COMMON.DAT, base 00200000, table 002005DC with 14-hex-byte entries:
- 01: BTL_A5.PRG (18 subbattles).
- 11 hex: BTL_A5_2.PRG (one subbattle).
- 12 hex: BTL_A5_3.PRG (one subbattle).

Azel battleManager.cpp remapBattleOverlayId maps overlay 1/subbattle 11 hex to 11 hex/subbattle zero; overlay 1/subbattle 10 hex to 12 hex/subbattle zero. These are distinct from Pgoraias subbattle 0F.

## Lathum source audit

At d0e6147, native-build CMake already replaces the BTL_A5_3_data.cpp placeholder Init, Update, Draw, storage and factory. It includes typed rig, draw, damage, emergence, reaction, turn, projectile, ring, three attacks, death and update services. No evidence from the current hardware checkpoint warrants replacing these implementations.

The existing update publishes formation activity for model phases 0/1, and phase 2 emits dying ambient particles. It selects death mode 11 through lagiUpdateLathumDeath. The latter starts the meter death flags, retires group targetables, waits for engine intro/attack readiness, sets a 240-update counter, restores camera, signals attack animation finished, and eventually hides the body after its 15-update counter. Verify that the engine does not enter results prematurely during these phases; do not change this order based solely on a missing Gigra actor. Full original-callback and hardware verification remains open.

## Separate boss-result progression gap

Azel battleEngine.cpp battleEngine_checkBattleCompletion owns the formation-running count and result-screen/formation-transition selection. The original battle-specific actors must keep publishing activity through any handoff or death cinematic; they must not directly write victory bits as a shortcut.

Azel battleResultScreen.cpp battleResultScreen_updateSub17 explicitly branches for overlay 11/subbattle zero (along with several other boss encounters) to an Unimplemented boss-victory progression task. The native CMake patch implements reward, rating, growth, berserk, result display, dismissal and fade behavior, but does not replace this boss-victory branch. Therefore Gigra's death alone is not sufficient to restore post-battle story progression. Trace the original BTL_A3 generic result routine at 06061318 and its boss-specific callees before implementing that branch.

Azel battleEnd.cpp FUN_BTL_A3__0605fc74 applies existing victory bookkeeping, including byte 12 mask 40 for overlay 11/subbattle zero and byte 12 mask 80 for overlay 12/subbattle zero. BattleEnd_delete invokes it after normal end handling unless engine flag 10000 is set. Those are bookkeeping boundaries, not evidence of the complete story event. Do not set either at encounter initialization or when Gigralyph reaches its first transition.

Remaining 2D.4 work: implement the native boss result task, verify reward and dragon-level ownership, trace the original manager/field return and cinematic flags in the PRGs, then exercise the full sequence on hardware. Do not write a guessed progression bit or bypass the result task.

This is a source audit, not full runtime parity or a hardware acceptance claim. No Lathum runtime changes were made.


## 2026-12-02 — 2D.3 Lathum death audit and 2D.4 initial result trace

Source commits 09e88a3 and 0323f8d. Actual Disc 1 BTL_A5_3.PRG SHA256 cd4b77b2fea5d10cc1cd1eb81351f3e14b53ae213f1edc1b044598b1347035dc; BTL_A3.PRG SHA256 8812fb0e3991c718f4025409f909ea0afd5b792d8caf40f9f6d3acb054031680. Reopened supplied disc archives and used the supplied Azel SH2 disassembler with overlay base 06054000.

### Lathum

- 06055EF8..060561FE recalculates world position, branches on model phase+110, then mode+8, then calls damage06055C3C only if the updated phase is1. Original phase0 06055FD4..DE and phase1 0605601C..22 each increment engine signed-byte formation count+3B2; phase2 060560D4 emits ambient particles but does not increment. The preexisting host guard also publishes phase2 activity while hideBody is false. This is an intentional host difference, retained for now: original generic completion0605F9D0 checks signed count positive, otherwise tests intro predicate0605ADAA (flag20 clear). Current scheduler/engine order and player-turn handoff have not been compared on hardware; removing the guard risks results interrupting the cinematic. Do not describe this as exact Saturn activity parity.
- Original 06055A4C updates localZ by2000 hex; eye from dragon, target from world pos+64000 hex Z; animation stops at previous frame33. Case0 06055AE8 sets phase2, animation frame0, meter bits1|8, sound6E, retires nine groups in order, sets substate1. Authored group counts at060A3EFB = 1,2,1,2,1,2,1,1,2 (13 records). Core model descriptor060A3EA8 hierarchy4 pose144 and hotpoint table060A3E00: 21 bones, 11 total hotpoints all flags F0000001 (disabled). Preserve the separate group damage path; original death only retires those 13 group targets.
- Case1 06055B8C gates on 060598F2, which tests engine flag20 clear, sets battle mode2. Case2 06055BA4 waits engine2000, installs eye/target camera and enables attack camera, timer240. Case3 06055BDC signed predecrement, branch while >=0 (241 decrements including transition to -1). Case10 06055BF0 restores camera, sets engine100, timer15. Case11 06055C16 signed predecrement, sets +18A hide when <=0. Existing normal host ordering matches this trace.
- 09e88a3: detach defeated dragon-owned meter from actor HP/position, retain stable zero HP and copied anchor, OR native reward/fade bits9, clear actor handle; native meter Update still owns XP/dyne. Check linked scheduler task before dereferencing; missing/finished meter is a host fault, not victory, and existing formation-activity guard continues to publish count. This detachment takes the anchor snapshot at death entry rather than the meter's next Update; host ownership choice, not an authored new event. Existing init-time allocation failure, other borrowed camera/dialogue/ring handles, real scheduler and overlay teardown need further validation. No changes to normal death timer or animation progression.
- Actual production death inc included in tests/garil_lathum_death_test.cpp with controlled service/task stubs. Passed C++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie on actual BTL_A5_3.PRG; covers PRG instruction/table assertions, 13 retirements, both gates, 241 hold ticks, 15 hide ticks, animation stop and missing/finished meter handling. Tested exact death inc and fixture hashes verified. This is not full native task execution or full Vita compilation.

### 2D.4 initial route decoder (not yet active)

- BTL_A3 06061318 calls predicate060642F8, which compares current manager overlay+2 and subbattle+6, in order (11 hex,0),(4,0),(16 hex,0),(E hex,2),(1A hex,0). Lathum overlay12 hex/sub0 and Pgoraias overlay1/sub15 decimal take ordinary branch060614F6: createBattleEndTask equivalent06060266 with argument0 then camera preset reset0607A962. Do not use the field encounter index in place of remapped overlay. Special branch is Gigralyph among Garil encounters.
- 06061372 creates a 90-hex-byte child with callback06060D7C via06031184, clears VDP2 text06024384, stages min(signed current dragon level+1,7) in child+12 (does NOT write gameStats here), sets dragon+1C4 flag40 and child+13=0. Then five signed word item IDs at060A96CC are awarded in order: B2 Field Map, 9A Assault Wing, AE Protection Wing, B0 Escape, AF Swift Wing. Original sets count1 for IDs below4D, otherwise sets game bit F3+item; upstream mainGameState.setItemCount(item,1) matches this exact semantics. Do not use increment or grant these on encounter entry.
- 0323f8d adds garil_boss_result_route.h and test. Actual original BTL_A3.PRG fixture passed C++17 ASan/UBSan for all 65536 overlay/subbattle pairs, all 256 signed-byte level values, instruction identities and five-word award table; exact tested blobs verified. Helpers are NOT connected to result dispatcher; no gameplay awards added.
- Next trace and implement actual 06060D7C scheduled growth task. Original phase0 allocates 1400 hex buffer and starts file request from table060A96A8, phase1 waits then requests next dragon data, phase2 waits readiness0600B698, creates camera transition0605F6EC, sets engine/rider/camera state, phase3 has an eleven-entry subphase jump table at06060F2C, phase4 waits then calls ordinary BattleEnd06060266 and frees buffer0603165C. Resolve exact file loader/dragon morph services, animation/light interpolation, stats update, input and timer gates and ownership before exposing dispatcher. Stage next dragon level only; actual growth task commits it. Do not replace this with immediate level change or skip authored cinematic. Original task uses 060A96A8 entries and 06060D32 interpolation. Trace the remaining phase3 branches, final flags and FLD_A5 return before hardware validation.

Latest full Vita build is user-reported after pulling94d73f9 (exact local HEAD/log unknown); no full build of post-activation or these Lathum/result changes. Remaining 2D.3 hardware/scheduler checks and 2D.4 actual growth task/return integration are open.


## 2026-12-02 — authored growth timeline and MDLCHG camera decoder

Source commits 404bf73, 49886ff. Reopened original BTL_A3.PRG (SHA256 8812fb0e3991c718f4025409f909ea0afd5b792d8caf40f9f6d3acb054031680), 1ST_READ.PRG (SHA256 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6), MDLCHG.MCB (4924 bytes, SHA256 b22dffea767c86c35f6dc847c291875658b4771f28d25d9728e1a1d8825d5075), and COMMON.DAT from supplied Disc 1 archive. Used supplied Azel SH2 disassembler. No original resource bytes committed.

### Growth controller 06060D7C

- Phase0 allocates 1400 hex bytes, requests MDLCHG.MCB via table060A96A8 row0 (filename pointer060A9708, descriptor key word4). Phase1 waits file-ready06010406, calls0600B5A8 with current dragon state's parent and next file level (current signed level+1, if >=8 wrap0), stores returned context +8. This file-level calculation is DISTINCT from staged result level capped7; normal Garil evolution 1→2 agrees, cap/wrap edge cases must not be silently conflated.
- Phase2 waits0600B698, resets +14 counter and +11 subphase, creates camera0605F6EC using MDLCHG key4, both reference pointers engine+104 and flags1, stores engine+3D0, clears camera Delete callback and engine+440, calls0606BA44, clears grid+1C0, invokes0605F9BC sound helper (level8=>sound20 hex, otherwise19 hex).
- Phase3 increments one shared +14 counter BEFORE jump-table dispatch06060F2C (BRAF base06060F28). Subphases0..10:
  0: frames3..43 inclusive, flag8000 at3, morph 1-(frame-3)/40, palette refresh byte0604BCA9.
  1: wait46, flag8000 and sound at46, morph weight1 each tick46..48, advance at48.
  2: frames49..88, morph 1-(frame-48)/40, refresh.
  3: wait91, effect/sound91, weight1 at91..93.
  4: frames94..133, morph 1-(frame-93)/40, refresh.
  5: wait136, effect/sound136, weight1 at136..140.
  6: frames141..220, morph 1-(frame-140)/80, refresh; at180 create child060609E8 size28 hex via0602FB4C (trace actual visual effect before binding).
  7: start replacement0600B956.
  8: wait0600B990; when ready clear dragon+1C4 flag40.
  9: staged level to06007280, context to0600BA00, play sound1B hex.
  10: exact frame340 only overlay11/0 clears text and calls06070E9C (trace this followup; other special overlays do nothing here). At346 finish current camera task, clear engine+3D0, restore camera preset/grid refs, zero deltas, call0607AAE0 and0607B5CC(0238E38E), phase4 counter0.
- Phase4 subtract grid+1C0 by B60B6 hex each pass, postincrement +14 and if OLD >90 (92 passes) call normal BattleEnd06060266(0), free MDLCHG buffer, mark growth task finished. Audit actual host BattleEnd task relationship before using this retirement sequence: do not let parent cascade delete a newly created result/exit task.
- 06060D32 computes 1 - fixed division of signed elapsed word and duration word via06035664, calls0600B748. Implemented explicit hook timeline in garil_boss_growth_timeline.h; no live hooks, resource/level writes or dispatcher. Fail closed if host load latency misses exact 340 event, rather than skipping followup; original exact equality does not recover. Host readiness/start failures explicitly fault. Fixture verifies actual jump table, literals, all pulse/transition boundaries, waits, 92-pass exit and missing-followup/commit faults. Does not model debug text or actual task scheduling.

### Camera resource

- 0605F6EC looks up descriptor by MCB byte key4. MDLCHG offset4 -> descriptor16, long offsets eye20 hex, target850 hex, roll1080 hex; duration word015D (349), flags0078. Flags10/20/40 select the three tracks; low two mode bits0 for both vector samples. 0605F046 uses frame word+8, three signed words per vector times16, adds to source reference or transformed reference depending factory flags; roll signed word times65536 written grid+6C. 0605F600 increments frame then retires at >= duration.
- 49886ff implements bounded byte-table decoder and exact signed LOCAL samples, not final world camera pose. Reject unsupported flags/key, invalid/truncated/overlapping tracks, out-of-range frame. Tested all349 samples and selected exact raw values including first, middle and last; original PRG and MCB identities/instructions asserted. Next bind actual engine reference translation (grid+1C..24 plus28..30, eye minus center then add auto scroll delta, target plus delta), camera service calls0607AEB8/0607ABE8, roll and cancellation, preserving parent/child order. Original camera runs349 frames but growth controller explicitly stops it at346; keep separate counters.

### Remaining resource/morph integration

- 1ST_READ0600B5A8 creates context32 bytes, allocates DRAM16500 hex, VDP1 allocation4000 hex, DRAM5000 and4000, +0C aliases +8. Current base MCB/CGB into temporary bundle/VRAM, optional current transition MCB/CGB from COMMON00206510+24*level+10/+14; next base file preparation via060100F2 into canonical DRAM00220EA4/VRAM25C12000. Original table rows0..8 agree with upstream dragonFilenameTable, transition pair present levels0..4, absent5..8. 0600B698 polls base pair and optional transition pair with short circuit, then sets context+14=1 and returns false on that latch tick; next call returns true. Do not skip the latch in synchronous host adapter.
- 0600B748 on context+14==1 first rebinds active model to temporary base, copies original pose translations to task-owned storage, relocates texture data and snapshots morph vertices using COMMON002065E8 stride5C hex per current level; subsequent calls blend model geometry/pose with transition MCB via060136C0/06014FF4/0601503C/06013676. Need trace typed host equivalents (dragonData.cpp, dragonMorphing.cpp, s_fileBundle mesh cache, pose storage) and actual interpolation/texture invalidation. Do not fake pulse by a mere global scale, or overwrite active bundle before temporary ownership is secured.
- 0600B956 requests next level base pair into canonical model/VRAM, resets context latch. 0600B990 checks both then latches and returns false, next call true. 0600BA00 releases temporary assets, stores context destination level, zeroes cursor coordinates, invokes0600AE7C and0600F908, sets HP/BP from max stats, updates new dragon state cursor/archetype and retires context. Existing upstream loadDragon/loadDragonFiles/createDragon3DModel and stats service must be evaluated for task ownership and old bundle disposal before binding; no immediate level bump or renderer-only substitute. Trace actual effects and overlay11 followup06070E9C before connecting result dispatcher. No changes to normal battle-end path.

Validation: both new standalone C++17 fixtures compiled and passed with -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie on actual BTL_A3.PRG and MDLCHG.MCB as applicable. Exact source and test Git blob hashes matched locally tested files before advancing branch. No full Vita build, actual cinematic execution or latest full regression run. Result dispatcher intentionally unchanged. 2D.4 still open; no intermediate hardware test.
