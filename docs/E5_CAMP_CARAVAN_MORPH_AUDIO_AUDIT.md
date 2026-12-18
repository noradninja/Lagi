# E.5A — Camp, morph-menu audio and Caravan entry audit

2026-12-13. Baseline: G.45D accepted on VitaTV at 2e321ea, documented
at 85a2b7b. Both main and feature/field-geometry-cache were merged at
bf05a30; main's independent README revision was preserved and updated.
This is an audit-only checkpoint on the feature branch. Do not change
main, renderer, scene cadence or gameplay during audio recovery.

## A.1 — Missing morph-menu continuous sound (user report)

User reports a missing looping sound that changes pitch as the dragon
morph selector moves. The source and original Disc 1 confirm a missing
native sound-control task, not a reason to synthesize a substitute sound
or change Neptune.

Pinned Azel 4cebb24b91ed1499b8754cf992c2fc90dbfb044d,
AzelLib/menu_dragon.cpp:
- dragonMenuTaskInit creates s_dragonMenuSubTask1WorkArea as its child.
- dragonMenuSubTask1Init, dragonMenuSubTask1DrawSub1,
  dragonMenuSubTaskAdjustSoundFromCursor and dragonMenuSubTask1Delete
  are all PDS_unimplemented.
- The native child draw switch is already present: case 20 executes
  DrawSub1 then increments; case 30 executes AdjustSoundFromCursor
  without advancing; all other cases increment status.
- The cursor authority is mainGameState.gameStats.m1A_dragonCursorX /
  m1C_dragonCursorY. Do not drive audio from physical input or renderer.

### Original-disc trace

Read the user's PDS_Disc_1_contents.zip (extracted disc files).
1ST_READ.PRG SHA256
2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6,
mapped at 06006000. COMMON.DAT SHA256
c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3,
mapped at 00200000. No disc bytes copied into the repository.

MAIN 0601B512 (parent init) at 0601B524 loads definition 060436E0,
calls the native task allocator 0602FB9E with size 0x24. Definition
060436E0 is [0601B000, 0, 0601B270, 0601B46A], establishing the
sound-child Init/Draw/Delete boundaries. Definition 060436D0 is
[0, 0, 0601B2B0, 0], the deferred volume-restore task. Distinguish
these from the separate COMMON 0020FFB0 stats task and 0020FFD0
cursor task.

All commands below are bytes in original zero-filled 16-byte SCSP
driver packets; byte 1 is reserved. MAIN 0602BFF4 enqueues the
complete packet into its 64-entry SCSP command ring. It is not the
high-level sound-effect-ID queue.

| Native callback | Recovered behavior |
| --- | --- |
| 0601B000 init | Queue 05 00 04 7F 00 (control 4 volume 127); snapshot all eight native sequence control volumes, replacing negative/default values with 127; queue 05 00 [0,1,2,3,5,6,7] 64 02; queue 01 00 04 01 10 (control 4, data bank 1, sound 16). |
| 0601B270 draw | Status 20 calls 0601B220 and advances; status 30 calls 0601AEE0 and holds; other statuses advance. |
| 0601B220 initial voice trigger | Call 0601AEE0 first, then queue 09 00 01 80 39 7F and 09 00 01 81 39 7F. |
| 0601AEE0 continuous control | Read signed cursor X/Y from gameStats offsets 1A/1C, scale using native signed divider 060265FA, emit four 09 commands in order as below. |
| 0601B46A delete | Queue 09 00 00 80 39 7F and 09 00 00 81 39 7F, create 060436D0 sibling restoration task under the menu owner at 0604FD5C, copy all eight saved volumes, initialize countdown 4. |
| 0601B2B0 restore draw | Decrement countdown; on expiry queue 05 00 [0..7] [saved volume] 02, set current sequence slot volume bookkeeping to 0x80 and finish task. |

Exact cursor control (signed integer division toward zero, X/Y from
the authored selector, not a guessed pitch ramp):

    x = (20 * cursorX) / 2048 + 120
    y = (50 * cursorY) / 2048 + 64
    left  = x <= 120 ? x : 120
    right = x <= 120 ? 120 : 240 - x

    09 00 06 80 00 y
    09 00 06 81 00 y
    09 00 03 80 07 left
    09 00 03 81 07 right

The 09 parameter controls and dual voice trigger/release are the
original driver protocol. The audible pitch/timbre behavior still
requires verification on hardware. Do not infer the underlying
instrument assignment or substitute a high-level system sound number
for the raw bank/control identity.

### Vita audio boundary

src/integration/lagi_audio_vita.cpp owns the native 68K/SCSP on
LagiSCSPWorker. queue_command already accepts command type plus five
parameter bytes and writes a 16-byte packet at the existing driver
mailbox. AudioEventType::Sound/PendingSound currently resolve logical
sound IDs, then allow start/stop/control operations 1..5. They do not
expose this raw 09 control family or the native menu's complete
volume snapshot/restore lifecycle. Do not call queue_command,
inspect sound worker mutable state, or write SCSP RAM from the game
thread. Do not map raw control4/bank1/sound16 to a guessed sound ID.

Proposed G.51 audio-only checkpoints:
1. G.51A: recover exact driver 09 message semantics and verify bank1
   residency/instrument mapping, native mixer volume authority,
   existing worker transition ordering and event queue pressure.
2. G.51B: implement a worker-owned menu sound transaction with
   begin/trigger/update/release/restore events. Preserve original
   ordering and four-tick restore semantics, snapshot the actual
   sequence volumes at acquisition, protect ownership against stale
   events and sequence replacement, keep release reliable on abnormal
   teardown. Match authored status20/30 rather than wall-clock time.
   Audit the exact 0x80 volume bookkeeping semantics separately from
   the physical driver level. Add guarded generated-source hooks for
   the four Azel stubs; extern/Azel stays pinned. Any event coalescing
   must preserve lifecycle barriers, not drop required voice release.
3. G.51C: portable packet/coordinate/ownership/restore tests and
   native compile, then interactive HTML hardware validation in Camp,
   Valley and Garil: original audible effect starts on cue, pitch
   responds to all quadrants and held positions, no retrigger per
   frame, no lingering voice or incorrect BGM/SFX volume after
   exit/re-entry or scene transition, other menu sounds and normal
   combat remain correct, 30 FPS morph target preserved.

No runtime change is made by this audit. Original byte-level task
and packet producer trace completed; exact driver implementation,
runtime bank residency and device audio not yet verified.

## A.2 — Camp acceptance reconciliation

Previous E.4.1C hardware acceptance (700dd80) closed the Camp58 ->
WORLD4F intro-loop defect. G.45D hardware acceptance (2e321ea) now
also verifies WORLD trips back to Camp, persistent dragon appearance,
save/reload, Camp geometry, morph menu and normal tested interactions.
Do not reopen those fixes without evidence.

Existing docs/CAMP_CALLBACK_AUDIT.md is historical: its missing
06080148 task and 0607EB94 segmented child are now wired in the current
CMake generated Camp adapter and lagi_camp_npc_body.inc, including
typed NPC controls, actor registration and the child body factory.
Static linkage does not prove every story setup or optional dialogue.
Keep the old audit record; the outstanding E.5 Camp work is targeted
post-E022 setup 2 story/interaction coverage, actual Gash/dragon/save
task lifetime, topics and authored successor flags before Caravan
and later Camp setup 3. No guessed story-bit writes. Reconcile the
existing callbacks against the actual selected scripts, not all nine
Camp setups indiscriminately.

## A.3 — Caravan entry and return boundary

Verified directly in the same Disc 1 COMMON/MAIN images:
- COMMON mode table at 00212EAC + status*2:
  status57 = 0209; status58 = 0202; status5A = 0203.
- Town pair table 002166E4 + 9*2 = 002166F6 -> 0100.
  Town overlay index 1 has its name pointer at 002165E8 -> 00216BF8
  = TWN_CARA.PRG. Thus WORLD selection7 -> status57 -> mode2 /
  Caravan overlay1, setup0. No invented destination.
- MAIN exit table 06027AAC + 2*(57-1) resolves 060283F0,
  the same return handler as 55/56/58/5A (return WORLD4F if no
  explicit next status). Do not blindly enable status57 exit before
  completing entry and native owner lifecycle.
- TWN_CARA.PRG exists (212848 bytes, SHA256
  19fdb2939c72c332c4f27d1787a248d26e6931ac0dfaedd6c2a5b201e2697a5f).
  Archive also contains CARAVAN.EXB, CARAVMP.MCB/CGB, CARASCR0..5
  PNB/SCB, CARABGM and CARA_SE SEQ/BIN, and EVTCARA.FNT.

Pinned upstream Azel has town/cara/twn_cara.cpp (1128 lines),
overlayStart_TWN_CARA at original 06054000, ten town setups,
registration script 060542F8 and setup table 06077E44. It loads
sequence 0x3F, sound100, EVTCARA.FNT; sets clip planes, DRAM and VDP1
allocators; starts script, VDP2 planes, Edge (06077EBC), main logic
and camera. Four sibling object definitions are present (06087AE4,
06087A98, 06087AC0, 06087A84). Upstream has unresolved timer,
NPC draw mode, particle initialization, movement and default
dispatch boundaries. Lagi CMake deliberately removes TWN_CARA
from native town dispatch and does not compile the Caravan source in
the accepted build. WORLD reachability is not proof of Caravan
execution.

E.5B admission should trace setup0's reachable scripts, native call
signatures, object definition and asset table, actual bank/plane
dependencies and task teardown. Reuse shared native town services
and existing Camp fixes where contracts match, never blanket-enable
the overlay or silently skip unimplemented calls. Continue E.5C/D
presentation and progression after the audio checkpoint and Camp
audit; stop for hardware acceptance with explicit checklist.

Azel decides, Lagi implements.

## G.51A.1 — Driver semantics, bank contract and worker audit (2026-12-13)

Reopened extracted Disc 1 archive, pinned Azel source and current Vita
audio worker. SDDRVS.TSK is 25956 bytes, SHA256
cf5c1ff135df33b46dd60562fb40d7079c0de31cb0b7cef37b40080f7a091e13.
The actual driver is version 2.08. 68K code, offsets relative to the
sound RAM driver image, independently inspected using LLVM disassembly
plus opcode/table checks (some LLVM instructions unsupported, so exact
dispatch words checked separately):

| Command | Driver path |
| --- | --- |
| 09 | Dispatcher index 9 at 1B88 -> 1C02; copies four parameter bytes into MIDI FIFO at 8A00 (A6+1A00), processed at 2D00. |
| 09 / 00 | MIDI note-off subcommand, table 2D56 -> 3A34. |
| 09 / 01 | MIDI note-on subcommand -> 3444. |
| 09 / 03 | MIDI controller -> 2DE6; controller 7 table entry at 2E02 -> 3096 (channel volume). |
| 09 / 06 | MIDI pitch bend -> 3350; combines the 7-bit LSB/MSB, subtracts 0x2000, then applies program-dependent bend range. |
| 05 | Driver sequence-volume command -> 256A; accepts control 0..7, unsigned volume byte and duration. |

Byte P2 = 80/81 selects group 4, MIDI channels 0/1 (2D18..2D40
masks group and channel independently). This confirms that Y controls
both voices' pitch bend and X balances the two channel volumes. Note
57 (0x39) at velocity 127 is triggered once for each channel; note-off
uses the same key. At neutral the bend value is 8192 and channel
volumes 120/120. Extreme Y values give MSB 14/114, or 1792/14592 as
14-bit bend values; X extremes give 100/120 and 120/100. Actual
semitone range and audible result belong to the native instrument.

COMMON player-bank list 213D90 resolves levels 0..7 to 213D48:
DRG_SE.SEQ -> 25A0D000, DRG1SE.BIN -> 25A0D500, both mask 02.
Player type 1 uses list 213DC0: EDGE_SE.SEQ / EDGE_SE.BIN at the
same destinations. Type 2 uses EDGE_SE2.BIN; level8 uses KOGATA,
not admitted without its own check. Camp sequence64 has player type1,
area1. Field sequences 1/2/3/7 (A3/A5) use player type0, area0.
These are the actual lists already read by load_current_banks and
player_sound_bank_config, not assets to load separately.

DRG_SE.SEQ contains 20 entries; sound16 offset 03FA..0422.
EDGE_SE.SEQ contains 17 entries; sound16 offset 02CE..end.
The authored sequence16 contents match after trimming alignment zeros.
Both set the bank/program for channel0=0D and channel1=0E, then stop
the setup sequence without playing the two notes themselves. This
is why command01 alone does not restore the continuous effect.
There is no need for an external loop or synthesized sample. COMMON
global logical IDs 24,59,79 all have route 01/10/00/04; do not choose
one arbitrarily: original menu uses the direct native packet.
AREAMAP bank1 sequence capacity 0x500 and tone bank capacities
0x12000 (area0) / 0xC000 (area1) contain these respective files.
This establishes static residency compatibility, not proof the
files were loaded in a particular device session. Latest G.45 log
does not include detailed audio diagnostics.

Volume nuance: MAIN Init reads signed 16-bit volume entries and
substitutes 127 only for negative entries. Nonnegative 0x80 is not
the same as negative; preserve the byte when restoring, then set
logical bookkeeping to 0x80 as authored. Do not treat it as pitch
or conflate MIDI channel volume with sequence volume. Lagi currently
keeps ActiveSound.volume per physical control slot and resets it to
0x80 during loader reconciliation; worker integration must snapshot
on acquisition before altering bookkeeping.

### G.51B.0 — Portable native packet/transaction core

Commit a20066d adds include/lagi/native_morph_sound.h and
tests/native_morph_sound_test.cpp. The core emits native packets
with the existing driver fields, keeps eight saved volumes, tracks
Idle/Primed/Playing/Released and requires a matching nonzero owner
generation. Trigger sends modulation before both note-on packets;
update emits only four controls; release emits both note-offs;
restore emits all eight original volume commands. Abort performs
release/restore for an interrupted owner. Valid cursor range is
unchanged; defensive clamping of malformed coordinates is the only
additional policy. Native scheduler still owns timing; this helper
does not implement the four-draw delay itself.

Compiled the exact committed blobs with GCC C++20, -O2 -Wall -Wextra
-Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie:
PASS, exhaustive 4097 values for each axis, neutral/extremes, packet
ordering, negative and 0x80 volume entries, invalid owner, duplicate
trigger/release, interrupted release and restore. Git blob IDs matched
the tested files: c5b3cda1a5d4e4f663389880164c60c82b9e5f14 and
7444bb1213102a231f074549fcd4ef79a3c7ea36. Disc-anchor Python fixture
tests/native_morph_sound_disc_test.py also passed against supplied
extracted zip. No copyrighted disc data included. The helper is not
called by the runtime yet.

### G.51B.1 remaining integration conditions

The existing audio worker has a 256-entry SPSC event ring that can
reject events, and a separate 32-entry pending sound list that drops
its oldest request on overflow. Neither behavior alone is sufficient
for reliable morph note-off/restore. Keep generation-tagged lifecycle
events out of the evicting pending sound list; a failed critical event
must cancel/retire the generation on the worker, not leave voices
running. Modulation can be bounded without reordering begin/trigger/
release/restore. Ordinary Sound events currently defer until ready.
Preserve ordering relative to bank loads and other sound requests.

service_driver_commands sends loader commands first in the eight-entry
mailbox, then regular queued commands. A mere abort appended before
worker_load_banks can therefore be overtaken by an area-map change.
Require a drain/ack boundary or equivalent proven ordering for active
morph teardown before sequence replacement; no cross-generation writes.
Maintain control4 logical ownership coherently rather than label the
raw start as a guessed sound ID. Do not block gameplay waiting for
every modulation command. No 68K/SCSP reads or writes on game thread.

Azel menu graphics owner graphicEngineStatus.m40AC.mC is established
by s_menuGraphicsTask::Init and cleared by Delete. Use that owner
for the deferred restoration child (matching MAIN 0604FD5C), not the
morph submenu being deleted. Count four native Draw callbacks, not
wall time or audio worker iterations. Handle menu owner destruction,
early exit before status20 and reopen before restore. Guard exact
generated-source replacements for all four upstream stubs.
Full Vita compile/link and hardware sound acceptance remain pending.
This checkpoint deliberately stops before wiring the helper into an
unproven asynchronous ordering path.

## E.5A.1 — Camp setup2 registration trace (partial)

Direct TWN_CAMP.PRG SHA256
ce2b46e46c6b23f024eac4e8547d98db8ecf67e43eb536e96a03f71d8c949dc1.
At 06057FA1, opcode21 nine-entry dispatch selects setup2 target
06057FF1. It calls 06071E20(1) and enters script 06065E70.
That script's direct native calls cover setup selection/VDP2
(0600CCB4/060541C4, argument2), camera/light (060704C4/060704F2),
0606C70C, PCM start/stop (0602C2CA/0602C32A), NPC registration
06014DF2, camera 06071CA4/06071B40, and invokes shared child scripts.
Direct registered records observed include 0607BE64, 0607BE8C,
0607BED8, 0607BEB4, 0607BF08, 0607BF64, and conditional 0607BF38.
Branch on bit8 and separate operand135 check at 06065F54 retain
authored gating; no forced flag or object changes. Shared extra
NPC gate 060580F9 has setup2 target 06058125 (return), whereas
setup1/3 contain extra Gash registration checks. Do not assume
setup1/3 paths execute in current Camp2. Previous Camp audit lists
all of these direct native addresses as bound, but current runtime
semantics and nested interaction scripts still need verification.
Next audit object record definitions, script reachability/actual
dialogue and remaining callback semantics; preserve current
accepted Camp return, rendering and save state.

## G.51B.1 — Worker-owned delivery and retirement fence

ffa5e41 wires the native packet transaction into LagiSCSPWorker. Game-side
APIs enqueue generation-tagged Begin/Trigger/Update/Release/Restore events
on the existing SPSC ring, not the evicting pending logical SFX list.
The worker now peeks the ring head and advances the read index only after
the event passes its gate; no blocked bank event can be overtaken by a
later event. Lifecycle enqueue failure publishes a monotonic cancellation
watermark; a still-pending acquisition can be cancelled on early menu exit.
The worker aborts the cancelled owner, releases notes/restores volumes and
ignores its stale events. Only repeated modulation can be skipped under
command backlog (threshold 16, at most 20 queued after an update).
No game-thread SCSP access, blocking wait, or new audio render thread.

Rechecked SDDRVS.TSK: 1C02 sets A6=7000; 1C0E..1C20 appends MIDI
commands with write byte at A6+1840. Main loop 10C2/10C6 compares
A6+1842 read and A6+1840 write before servicing the mailbox at 10DA.
2D00 increments the FIFO read byte before executing the MIDI handler;
the same 68K loop cannot accept a later mailbox command until the
handler returns. Therefore software queue empty plus 04E0 bit7 clear
alone is not sufficient. The fence also requires 8840==8842, loader
idle and initialized core. Trigger waits for the setup packets; normal
restore and exceptional abort fence later events until drain. A new
begin, scene bank/fade/stack/cinematic event or ordinary logical
start replacing physical control4 aborts an outstanding owner first.
Other ordinary SFX are not deliberately stopped. Before raw
acquisition, service older pending logical sounds. Snapshot the eight
ActiveSound volumes and clear the overwritten control4 logical
identity (no guessed ID or stack replay). Restore resets all eight
logical volumes to 0080 as MAIN0601B420..0601B448 does. No raw driver
packet on the game thread.

Admission is based on successful current bank loads, exact authored
player sequence/tone filenames and locations (DRG_SE/DRG1SE or
EDGE_SE/EDGE_SE at D000/D500); with battle audio stack enabled require
both residency identities. Invalidate readiness on bank replacement;
keep it on native same-sequence no-copy state8. Log lifecycle only
([MorphAudio] owner=... begin/trigger/release/restore/abort,
unavailable, retire drain complete), even with detailed diagnostics
off. No per-frame logging. Unexpected bank incompatibility suppresses
acquisition rather than writing to an unrelated instrument. Driver
stall/recovery, actual resident bank and musical behavior still need
hardware evidence; fence intentionally does not bypass a stuck driver.

Host worker fixture directly includes the committed worker and producer
.inc files. GCC C++20 -O2 -Wall -Wextra -Werror ASan/UBSan PASS:
load-wait/cancel, initial program drain, independent mailbox and MIDI
FIFO waits, bounded repeated modulation, restoration, scene transition,
critical event overflow, stale generation rejection, immediate reopen,
ordinary SFX and control4 conflict, unavailable bank. Mocked driver
and event delivery, not a Vita compile or real SCSP playback. Blob IDs
matched the tested files.

## G.51B.2 — Native menu callbacks and independent restore task

1b1160f restores the four missing Azel callbacks via
cmake/native_morph_menu.cmake and lagi_morph_menu_task.inc. The original
menu_dragon.cpp from the user archive exactly matches pinned Git blob
046a675b9bebf86d61ed93ade7164b9babb9edcb. CMake 3.31.6 transformation
fixture PASS on that exact file; anchors must be unique. Preserve
native draw status 20/30 and the actual gameStats coordinates, not
physical controller events or renderer state. New sound/restore work
areas use the existing typed-disposal service; restore task belongs
to the linked menu graphics owner (m40AC.mC), independent of retiring
dragon submenu. If owner is missing, unlinked or finishing, request
restore immediately. Restore task deletion also restores if it has
not already done so.

Important correction to earlier shorthand "four-draw restore": native
0601B4FC/4FE initializes countdown to 4; 0601B2C2..2CC decrements and
returns while result is >=0. Restoration runs on the **fifth** Draw
callback (4->3->2->1->0->-1). Implemented exactly, with no wall-clock
delay. Original 0601B420..448 resets ALL eight logical volume entries
to 0080. Native task fixture extracts the actual transformed task
declaration then includes the production task body. Host GCC C++20
-O2 -Wall -Wextra -Werror ASan/UBSan PASS for exact status timing,
selector inputs, repeated update, release once, fifth callback,
interrupted restore child and missing/unlinked/finishing owner.
Re-ran native packet fixture and original disc fixture: PASS.
Tested/committed new helper and fixture blobs matched. Full native
Vita build/link and real scheduler/audio/GXM regression checks have
not been run here.

G.51C hardware gate: use existing accepted Release build flags.
Check Camp/Valley/Garil loop audible after entry, steady pitch at held
cursor, vertical pitch variation, horizontal change in balance/timbre,
slow/rapid motion, clean early exit, repeated reopen, normal submenu
and Start exit, WORLD re-entry, other SE/BGM levels and battle return.
Keep G.45 30 FPS and persistent appearance acceptance. Record audio
or video plus log if possible. Compare to Saturn reference if available.
Expected lifecycle markers begin->trigger->release->restore->retire
drain complete for ordinary closure; exceptional abort permitted when
ownership really changes. An unavailable message, stuck note,
wrong volume, missing effect or regression is a failure. Do not
claim audible parity until hardware test. No Caravan admission change.

## E.5A.1 — Camp setup2 direct object factory reconciliation

Read the original seven previously traced registration records directly
from TWN_CAMP.PRG (base06054000). Each definition pointer at record+4
matches a factory in the current generated Camp adapter or its pinned
upstream source. Table includes conditional record BF38, not a claim
that every object is registered on every visit.

| Record | Resource | Definition | Init / update / draw / delete | Current factory |
| --- | --- | --- | --- | --- |
| 0607BE64 | 2 | 06080124 | 0606F1B0 / 0606F1DA / 0 / 0606F210 | createCampParticle |
| 0607BE8C | 2 | 06080124 | same | createCampParticle |
| 0607BED8 | 2 | 060800E8 | 0606EC5C / 0606ECC4 / 0 / 0606EDD8 | createExcaEntity |
| 0607BEB4 | 2 | 0607B2C4 | 06057440 / 06057688 / 0 / 0 | createCampFire |
| 0607BF08 | 2 | 060800E8 | same as BED8 | createExcaEntity |
| 0607BF64 | -1 | 0607B24C | 06055440 / 060561CE / 06056328 / 060563F2 | createCampDragon (subtask) |
| 0607BF38 | 2 | 0607B5BC | 06057714 / 06057A68 / 0 / 060579F0 | lagiCreateCampInteractiveActor (generated sibling) |

Static factory coverage for these direct registrations is complete;
actual nested scripts, callbacks, optional branch reachability and
story-state behavior remain to audit. No Camp runtime edits in G.51.
Main stays at bf05a30; E.5B Caravan admission deferred until G.51C.

## G.51C — PS Vita hardware acceptance (2026-12-13)

Device report for 9f563c6: 56 PASS, 0 FAIL, 0 N/T, 0 PENDING.
All 13 measured FPS fields report 30 (four each in Camp, Valley and
Garil plus normal combat). Continuous sound, vertical pitch, horizontal
balance, neutral/extremes, rapid movement, release, BGM/SFX recovery,
early exit, Start exit, repeated reopen, WORLD transitions, encounter
and post-battle reuse all pass. User also marks optional Saturn audio
reference comparison PASS. G.45 geometry/color persistence, save/reload,
menu composition, Camp available interactions/save station, WORLD exit,
field/radar/Navigator/HUD, combat and stability pass. No new issues reported.

Runtime log lagi(20261213-212139).log corroborates lifecycle: 17 distinct
owners begin, trigger and release; all 17 retire drains complete.
Four acquisitions on Camp sequence64, one on Valley sequence1, twelve
on Garil sequence7. Sixteen owners complete ordinary restore; owner9
releases (5357), abort/restores (5360), completes retirement drain (5361)
before owner10 begins (5362). This is consistent with the intended
reopen fence, not a failed playback or stranded note. No unavailable
or audio event queue overflow marker observed. All captured owners
reach trigger; early exit before trigger is accepted from the user
checklist, not independently demonstrated by this log. Audible parity
and volume recovery are user observations, not a PCM analysis.

G.45 regression evidence: all 602 FieldStream samples with 64 model
submissions/300 polygons have matMiss=0 and material=0us. Build median
7066.5us, max7810us; 583 samples refresh77 textures, 19 refresh0.
ScenePerf menuId1/uiOnly0 n45: median render17682us, max35942us,
median build5615us, median GPU finish5386us. Compared with previous
2e321ea run (279 matching FieldStream samples, median build7078us,
max7692us; median renderer17611.5us), no sustained build-cost regression
apparent; workloads and devices differ. Presentation outliers remain:
do not interpret user-observed 30 FPS as zero missed deadlines.
Combat enters BTL_A5 sub8 (7791); ten 120-interval steady windows
7985..8450 have zero late intervals and approximately29.97 FPS.
Owner17 starts after combat at8531 and retires8573.
Retained-color probe PASS at23. Camp setup2 loads at397,5895,6861;
three Camp58 exits lead to WORLD4F at1659,6104,6924.

G.51 accepted for tested player banks and routes. No runtime change in
this acceptance commit; no further morph audio optimization required.
Do not generalize acceptance to untested later dragon levels/banks or
all future transitions. Detailed audio diagnostics were not required
for the lifecycle evidence; no claim of measured zero audio underruns.
Next: finish targeted Camp nested-script/callback reconciliation and
proceed to E.5B Caravan setup0 admission, preserving G.45/G.51 baseline.
Main remains at bf05a30 unless a separate merge is requested.

## E.5A.1 — Camp script coverage and shared-town reuse review

2026-12-13, after G.51C acceptance. Compared pinned Azel town sources,
current generated-source adaptations and original Disc1 overlays.
User specifically requires reuse of Ruins and Above the Excavation
implementations. Include the actual Excavation town and E006 shared
background/cutscene services as well. Do not create a new Caravan
renderer, collision engine, script VM, or bespoke world grid.

The repeatable host audit tests/town_script_reachability.py reads
the user-supplied extracted Disc1 zip. It starts with the selected
registration entry plus the nonzero remaining script-table slots,
walks static jump/call/switch targets and both conditional arms, and
records native addresses WITH arity and directly referenced object
records. This is a conservative closure, not a playthrough: scripts
can reach additional setups, dynamic actor scripts outside the roots
are not enumerated, and it cannot establish branch feasibility.
Camp has two unresolved out-of-overlay edges 03090009/11090008 from
the conservative traversal of switch defaults around 06060218/220.
Do not count those as executed instructions or claim exhaustive
Camp semantics. No change to the already accepted script VM.

| Static scope | Camp setup2 roots | Caravan setup0 roots |
| --- | ---: | ---: |
| Visited in-overlay instruction addresses | 1210 | 1606 |
| Distinct native call signatures | 43 | 41 |
| Unique literal NPC registration records | 85 | 68 |
| Out-of-overlay edges | 2 | 0 |
| Unknown decoded opcodes | 0 | 0 |

Camp: checked all 43 signatures against pinned townScript.cpp kernel
maps (including generated save-menu binding) and the Camp constructor
plus its generated CMake additions. All 43 have matching address and
arity. All 85 literal records resolve to existing factories: 9 dragon,
8 fire, 9 interactive actor, 18 ExcaEntity, 14 particle, 27 NPC.
Counts are not live populations. Combined with 56/56 G.51C hardware
acceptance including available Camp interactions/save, exit and
persistence, accept the targeted Camp coverage gate for E.5 progression.
Optional dialogue and state-specific branches remain subject to future
hardware coverage; do not force or modify existing story bits.

### Shared services already in the current build

| Subsystem | Existing implementation / reference | Caravan integration rule |
| --- | --- | --- |
| Overlay owner, allocators, grid, registration | town/town.cpp, kernel/worldGrid.cpp; Ruins and Excavation use these | Same native load/retire pipeline. No new direct-boot manager. |
| Town script, dialogue, LCS, save and story bits | town/townScript.cpp, town/townLCS.cpp, generated Yes/No/save/native-call fixes; Ruins/Excavation/Camp | Bind local EAs to shared typed callbacks; retain authored arguments and results. |
| Edge, walk, collision and camera | town/townEdge.cpp, town/townMainLogic.cpp, town/collisionRegistry.cpp | Reuse native actor input, fixed/follow camera, collision and view capture. |
| E0-sized entities | town/excaEntity.cpp (already built), Excavation and Camp use createExcaEntity | CARA06087A84 resolves to same factory. Preserve existing view-relative submission adapter. |
| VDP2 ground/sky | shared/vdp2PlaneTask.cpp, Ruins begin/commitRotationPass, startExcaBackgroundTask shared with E006, Camp plane task | Keep Caravan authored register/map/asset setup but reuse coefficient, rotation, clipping and renderer services. Goal5 RAMCTL and endian fixes already shared; avoid per-scene masks. |
| Above the Excavation (FLD_A3) | field/field_a3/o_fld_a3_1.cpp and shared field rendering/transition services; docs/GOAL3_TRANSITIONS.md | Reuse Neptune field material/texture/geometry and native scene transition contracts. A3 is flight mode, not a town actor controller. Keep its existing bird-gate and authored camera cut unchanged. |
| Point/directional lighting and day/night | town/townCamera.cpp, shared renderer lighting | Verify the native light selector for Caravan before broadening Camp's existing point-light adapter. No duplicate lighting backend. |
| Cutscene EPK playback | town/townCutscene.cpp, E006/E011/E014 and E021/E022 generated adapters | Bind create/start/wait/delete and use existing native playback; only recover missing timer/actor callbacks. |
| Audio and lifetime | existing sequence bank loader, SCSP worker, task disposal and G.51 fencing | CARA seq63/100 via normal native entry. No audio bypass. |

The old direct-boot files lagi_town_bootstrap.cpp and
lagi_town_runtime.cpp contain Ruins-specific preflight and preview
paths. Do not copy these as a new Caravan implementation; native
town/town.cpp is authoritative in the normal progression path.

## E.5B.0 — First Caravan shared callback adapter

79b84b9 adds cmake/native_caravan_shared.cmake, hooked to the existing
generated Azel source function for town/cara/twn_cara.cpp. The overlay
is still absent from the live source/dispatch list. The adapter
binds two previously missing zero-argument EAs directly to existing
shared functions, with unique anchor checks:

* CARA06070A14 and CAMP0606C95C have identical six-byte tail thunks.
  Their PC-relative literals resolve CARA0606EF84 and CAMP0606AECC.
  The first 0x6A bytes of the two dispatch bodies match exactly.
  Reuse setupCameraUpdateForCurrentMode.
* CARA06075B96, RUIN0605C4FA, EXCA0605D43E and CAMP06071ADE share
  identical first 0x42 bytes through the return. Reuse toggleDayNight.

The original dispatcher tests modes 0,1,2,3 (CARA0606EF94..A6).
Current shared C++ dispatcher handles 0,1,3 only. Mode2 is also
present in original Camp; its actual reachable producers and camera
math still need tracing before enabling it. Do not assume all
Caravan fixed-camera calls need mode2: upstream setupCameraModeFixed
sets mode1. Do not route mode2 to mode1 or 3 as a fallback.

Caravan static closure finds 41 call signatures and 68 records:
59 NPC (06087AE4), 4 medium (06087A98), 3 shared E0 (06087A84),
2 small (06087AC0). All four definition addresses have upstream
factory cases. 38 signatures were already bound by pinned upstream
kernel/Caravan maps before the two new bindings; remaining missing
zero-argument 06070CC6 must be traced (three sites). A binding is
not proof that the callback body or actor factory is complete.

Additional known integration blockers:
- setupCameraModeFixed and setupZoahCamera are defined in the
  uncompiled Zoah overlay. Verify CARA body contracts and extract
  shared camera services, not the entire Zoah overlay.
- Existing sCaraVdp2Plane timer callback writes to raw host offsets
  +40/+44 on polymorphic work area. Replace with typed fields,
  trace timer and reset/delete ownership; replace raw Saturn VRAM
  u16 stores with shared endian-safe setters where appropriate.
- Upstream small particle initialization, NPC draw-mode, linked
  attachment and target movement callbacks remain incomplete.
  Reuse Ruins/Excavation/Camp shared actor/particle/collision services
  where native contracts match. Verify record/resource layouts before
  sharing code; do not reuse by class name alone.
- Shared camera mode2, day/night interpolation, positional lighting,
  actor view-relative scope and typed disposal need native source
  compile coverage before dispatch admission.
- Preserve status57 return through existing WORLD path after actual
  native owner teardown; not yet enabled.

Host verification: CMake standalone transformation fixture passed
against exact pinned Azel Caravan source blob
aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac
(actual path AzelLib/town/cara/twn_cara.cpp).
Adapter and fixture blob IDs matched tested local files.
Disc reachability and instruction-body comparison fixture passed
on supplied PDS_Disc_1_contents.zip with the two Camp rejected edges
reported explicitly. No original game bytes or external source
copies added to repo. No Vita compile or Caravan runtime validation
yet. Main remains bf05a30. No rebuild requested at this checkpoint.

Next E.5B.1: trace and consolidate shared camera/NPC/cutscene
dependencies and the remaining 06070CC6 boundary; then enable
Caravan under an explicit development admission gate only when
its reachable startup callbacks are ready. Retain validated Ruins,
Above Excavation, Excavation, Camp and morph audio as regression
checks for the eventual hardware build.

## E.5B.1A — Shared automatic walk, camera and time-of-day lighting

f65ecbf resolves the last missing address in the previous 41-signature
Caravan static closure. CARA06070CC6 is the same native automatic-walk
routine already used in Ruins/Excavation/Camp. All 0xF2 bytes including
the function's local literals match the corresponding routines:
RUIN0605762A, EXCA0605856E, CAMP0606CC0E, ZOAH06098FEA, SEEK06070D3A.
The three CARA call sites are 06056AFC, 06056BDC and 06056DFC.
Bind directly to existing town/town.cpp setupAutoWalk; no change to
shared movement or collision behavior. Static address coverage is
now 41/41 for the previously enumerated roots, not 41 verified
complete implementations.

CARA06070738 and ZOAH06098A5C have identical 0x3C instruction
sequences. Both write fixed position and angular limits to main
logic E4/F0/F8, zero DC, set mode1, then tail-call the common
camera dispatcher (relocated literal CARA0606EF84/ZOAH060972A8).
CARA06075CDA and ZOAH0609DFFE have identical 0x48 setup instruction
sequences. Four relocated helpers CARA06075F50/76228/760DA/76284
match Zoah counterparts by 0x300-byte comparisons at each address;
literal relocations are +28324. Seven statically identified
CARA setup calls reference authored 0x60-byte time-of-day tables
06083074, 060830D4, 06083134, 06083194, 060831F4, 06083254.

Move the existing pinned Azel setupCameraModeFixed body to generated
townMainLogic.cpp and the existing zoahCamera_update, zoahCamera_draw
and setupZoahCamera bodies to generated townCamera.cpp via
cmake/native_town_camera_services.cmake. The adapter also removes
those bodies from a future generated Zoah consumer to avoid duplicate
definitions. Names and existing C++ function semantics retained;
no new alternate camera or lighting controller, no entire Zoah
overlay admission, no modifications to extern/Azel. Source extraction
has unique function-body guards. The current mode1 controller remains
authoritative. Mode2 recovery still separate; no evidence this
fixed-camera setup requires mode2. Return registers of the original
fixed-camera tail call have not been independently reconciled with
the upstream C++ dummy return.

Important remaining shared renderer boundary: the interpolated
lighting draw uses generateMasterLightFalloffMapInterpolated, which
writes the native 32xRGB lightFalloffMap directly, whereas
lagi_render_bridge.cpp capture_native_light currently captures
lightSetup.falloff[0..2]. Those fields are updated by
generateLightFalloffMap, not the interpolated generator. Before
admitting the time-interpolated lighting path, audit Neptune's
light-state identity and falloff evaluation for exact table support.
Do not approximate the interpolated state with stale static RGB
anchors or add a Caravan-specific shader. Preserve the G.45 material
lifetime separation and previous Ruins/Excavation/Camp lighting.

Host verification: CMake3.31.6 generated-source fixture passed on
exact upstream files from the user archive (Git blobs Zoah
9548d78e1b38fc9359d689fb4378dd65c4100e9a, townCamera
079aa3b0a8d4acf5b28ae7e1c9d1a98162c0af44, townMainLogic
cc4ff2e5ce10ae1ef1d2c0f86d0a42d489c66886, CARA
aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac). Verified body ownership
and removal, all three new shared CARA bindings, and disc comparison
fixture tests/native_caravan_camera_disc_test.py. Committed new/
updated adapter and test blobs match tested local files. No full
Vita translation-unit compile or camera hardware acceptance yet.

## E.5B.1B — Caravan background timer and typed owner

83023fc replaces native-offset writes to a polymorphic C++ object
with typed fields, preserves the existing rotation-plane task, and
uses existing linked-task lookup and typed-disposal services.
CARA0606E8A8: call0607150C, add1 at0606E8CA, store at task+44,
store duration at+40. The former upstream translation set +44 to
constant1. Original 0606E2A8 Update uses previous remaining EPK
half-position minus current, or one when the cutscene is done,
and disables BGON bit0 when timer expires. Existing native update
body is retained; only initialization is corrected. A missing,
unlinked or finishing host task cannot change the background or
receive writes. Delete clears the pointer only if it owns the
current task. Register disposer with existing task system. Use
setVdp2VramU16 for line/back color words at 2A400/2A600, following
the endian contract already applied to Excavation. No change to
shared rotation/coefficient generation or Neptune shaders.

CMake standalone generation against exact CARA blob PASS.
Host fixture extracts actual generated enable/Delete and existing
Update, then compiles with GCC C++20 -O2 -Wall -Wextra -Werror
ASan/UBSan. PASS: correct remaining-position+1 baseline, paused
cutscene frame, multi-frame advance, post-cutscene countdown,
expiry with other BGON bits preserved, missing/finished/unlinked
owner, replacement and deletion. Fixture mocks VDP2 registers
and EPK position, not actual Vita scheduler or VDP2 output.
Adapter and fixture/test blobs matched the tested files.

## E.5B.1C — Next native timed cutscene callback (trace only)

CARA060541F4 calls background timer(50), then 06054200 calls
060710C6(06082BB8) before subsequent cutscene timing operations.
Original 060710C6 checks townIsCutsceneDone, creates a draw task
under townVar0 (native owner at06052654), definition06086748
[0,0,06070F28,0], work area size0x10. Initializes +0 to
townGetCutsceneHalfPosition()+1, +4/+8 to0, +C to descriptor.
Draw begins with the same remaining-position delta convention,
but it processes timed descriptor entries and branches into
additional presentation work. 06082BB8 begins with 00400000,
06082B30, then more command data. This is not just a sleep/wait
task: recover its command/VDP1/VDP2 behavior and use existing
cutscene and renderer services; do not replace with a no-op or
wall-clock timer. No implementation of this callback yet.

Remaining admission blockers: shared interpolated falloff snapshot,
mode2 producer/semantics if reachable, actual point-light selector
contract, timed cutscene descriptor, small entity initialization,
NPC target motion/draw modes/attachments and ownership, native
source compile/link, and status57 owner/return integration. The
Caravan overlay is still excluded from active dispatch. No new
hardware gate or user rebuild requested; existing main remains
bf05a30.

## E.5B.2A/B — Native interpolated falloff publication

332eb2c adds the immutable table holder and portable tests.
2781fff integrates the native generator and Neptune live lighting
consumer. Pinned Azel menu_dragonMorph.cpp (exact archive Git blob
cf9967a39b200d296dc4a1da0d1d42cb5b41f35b) declares signed s16
lightFalloffMap[32][4], RGB plus unused padding. The interpolated
generator uses nine 16.16 values; reducing them to three packed
signed-byte anchor colors discards fractional precision. The existing
static generateLightFalloffMap updates lightSetup anchors and calls
generateMasterLightFalloffMap. Preserve that fast path unchanged.

Guarded CMake hooks publish after the interpolated generator has
finished writing the table and clear the interpolated selection
after the native static master generator completes. Both hooks are
generic, not overlay-gated. Native arithmetic is unchanged. The
game/task thread copies 96 signed words (192 bytes) at generation,
ignores padding and compares contents to reuse identical snapshots.
An allocation occurs only for changed interpolated RGB tables;
ordinary static generators do not allocate a table. Submissions
hold shared_ptr<const table>; published frames and renderer states
can outlive subsequent generation or selection resets. No mutable
native table is read by the renderer thread.

capture_current_light snapshots the optional table alongside the
existing model/light state. Both appendSceneModel and static-prefix
light refresh carry the same snapshot to LivePolygonLightState.
Existing per-polygon indices continue sharing one model light state.
The Gouraud evaluator selects the actual signed depth row when a
table is present, otherwise retains its existing three-anchor cached
generation. Static anchor cache remains intact across interpolated
models. Native depth calculation, dot product, point and transient
lights, Gouraud quantization, geometry and material keys, VRAM/CRAM
content epochs, and shaders are unchanged. No table copied per
polygon or corner; no new GPU pass or scene-specific shader.

Host verification: GCC C++20 -O2 -Wall -Wextra -Werror with
ASan/UBSan and no-PIE passed native_falloff_snapshot_test.cpp:
all rows/channels, negative values, padding, identical table identity,
changed table and retained older snapshot, static reset, fallback row.
CMake standalone generator extraction passed against exact pinned
source. native_falloff_generator_test.cpp compiles actual extracted
generator bodies with a host fixedPoint alias and the production
snapshot helper, tests fractional signed RGB (384/640/-384),
unchanged and changed tables, native row equality, and static handoff.
Fixture bridge hooks are mocked; full render bridge and Neptune
translation units were not compiled or executed. New adapter and
test Git blobs match locally tested content. Added optional shared
pointer to submission/light state (including static path); measure
cost on real hardware before asserting zero regression. Existing
native generator signed arithmetic is intentionally not rewritten.

## E.5B.1C — Timed palette presentation recovered

d0ecd0c restores CARA060710C6/06070F28 using a shared town palette
track task, native EPK clock, VDP2 asyncDmaCopy, getVdp2Cram, and
typed task disposal. Corrects prior trace-only shorthand: native
060710EA..F6 initializes descriptor at +0, remaining half-position+1
at +4, hold counter and frame index at +8/+C zero. Native Draw
06070F3E..58 advances by previous remaining half-position minus
current (or one when the EPK completes). The native loop decrements
the hold counter first, emits a frame when it becomes nonpositive,
loads its u16 duration and advances index. Descriptor format:
u16 palette slot, pointer at +4 to eight-byte frame records,
u8 flags at +8 (bit0 stop, bit1 selects 512 rather than 32 bytes).
Each frame record has a source pointer at +0 and duration at +4.
Null source terminates; loop flag behavior restarts frame0 on the
same tick, one-shot marks the task finished. DMA target is
25F00000 + slot*block size, mode0. Native CARA DMA call target
0602FD7A. Zoah060990DC has the same decrement, terminator,
flag and DMA behavior, but executes one native tick per Draw.

Direct original-disc check: CARA descriptor06082BB8 = slot64,
frame table06082B30, flags1. 16 valid 32-byte source ranges,
durations20 then fifteen 2s, CRAM offset0x800, total hold50
ticks. First DMA at tick1, last at tick49, retirement at tick51.
Previous initial trace called this a timed presentation task; it
is specifically CRAM palette animation, not VDP1 geometry or sleep.
Current traced registration/script roots contain the descriptor call
at06054200. No new texture animation path; use existing dirty
publication through the normal VDP2 DMA service.

NativePaletteTrack parser validates source/table/descriptor ranges
against current overlay and 4096-byte CRAM, keeps only source EAs
and timing (no proprietary bytes). NativePaletteCursor supports
both block sizes and termination policies, can skip held ticks
without skipping DMA events. Negative playback deltas are treated
as zero rather than unsigned wrap. Shared task can select ordinary
draw clock for later compatible overlays; only Caravan binding
added now. Current source address and owner checked before task
creation; task finishes on overlay replacement, disposer releases
vector ownership. Preserve original script-facing upstream return0
convention; exact native pointer return is not represented. Invalid
descriptor or unavailable owner does not start a task. Actual
scheduler/EPK and palette visuals need hardware acceptance.

Verification: CMake standalone CARA stub transformation PASS.
GCC C++20 ASan/UBSan native_palette_track_test.cpp and
native_town_palette_track_test.cpp PASS (bounds, one-shot, loop,
32/512-byte sizes, hold/advance, clock pause and negative delta,
post-EPK ticks, overlay replacement, owner finishing and retirement).
Task test includes actual committed production .inc with mock
scheduler, memory and DMA. tests/native_caravan_palette_disc_test.py
PASS on supplied Disc1 archive, including original descriptor and
CARA/ZOAH instruction anchors. No full Vita build performed.

Next: E.5B.3 native NPC target motion, draw modes, attachments,
small particle and typed object lifetimes. Audit remaining mode2
camera and point-light producer contracts before live admission.
Keep Ruins, Above Excavation, Excavation and Camp regressions in
the eventual hardware gate. Caravan is still outside live dispatch;
main remains unchanged. No rebuild requested at this checkpoint.

## E.5B.3A — Shared native 0x28 town particle factory

b63c315 removes Caravan's incomplete small-entity task and moves the
existing Camp particle implementation to generated town/town.cpp.
The two native task definitions are identical in size (0x28), with
the same Init, load Update, active Update, Draw and Delete semantics.

| Callback | CARA | CAMP | Compared bytes |
| --- | --- | --- | ---: |
| Init | 06073268 | 0606F1B0 | 0x2A |
| Load Update | 06073292 | 0606F1DA | 0x36 |
| Active Update | 0607322C | 0606F174 | 0x2C |
| Draw | 06073258 | 0606F1A0 | 0x10 |
| Delete | 060732C8 | 0606F210 | 0x36 |

All compared instruction bytes match. PC-relative long literals
also match except relocated active Update and Draw addresses.
Load Update reads the quad table pointer at descriptor+20, VDP1
allocation base from the resource owner, and calls MAIN0602CF2A.
Two literal Caravan records 06082F84/06082FAC select resource2,
definition06087AC0, quad tables06082BC4/06082D14, mode0 and slot-1.
Camp definition06080124 matches the original native 0x28 size
(the old upstream C++ comment said 0x26).

Generated shared createNativeTownParticle retains Camp's existing
initVdp1Quad, particleInitSub, sGunShotTask_UpdateSub4 and
drawProjectedParticle calls; retains the parsed vector in its own
work area. Mode1 removal uses existing removeNPC, matching the
old Camp clear-cell/decrease-reference/finish sequence for valid
descriptors. Typed disposal frees the vector at native retirement.
Both overlays call the one factory; no scene-specific billboard
path, no renderer changes, no proprietary assets embedded.

## E.5B.3B — Shared native NPC motion

c5f9be4 removes the incomplete Caravan rotation/target-motion
reconstruction and its incorrectly labelled movement stub.
CARA06074106 is an animation completion flag callback: if
mE_controlState==0, clear bit2 of mC. Six overlays match the
whole 0x10-byte routine. The 0x23A-byte target-motion instruction
sequence also matches across all six, including PC-relative
literal values except relocated stepNPCForward. The first 0x80
bytes of each relocated step helper match.

| Overlay | Animation completion | Target motion | Step helper |
| --- | --- | --- | --- |
| RUIN | 0605AA6A | 0605ACA6 | 06059D20 |
| EXCA | 0605B9AE | 0605BBEA | 0605AC64 |
| CAMP | 0607004E | 0607028A | 0606F304 |
| CARA | 06074106 | 06074342 | 060733BC |
| ZOAH | 0609C42A | 0609C666 | 0609B6E0 |
| SEEK | 0607417A | 060743B6 | 06073430 |

Generalize the existing townEdge.cpp updateEdgeSub1/Sub2 functions
from sEdgeTask* to sNPC*, with names lagiUpdateNpcAnimationCompletion
and lagiUpdateNpcTargetMotion. Function bodies are unchanged. The
normal Edge path still calls the same fixed-point arithmetic,
look-at pose-dependent angle limits, body turn clamps, destination
arrival and forward-step routine. Caravan now uses these callbacks
instead of the unimplemented flag-completion branch and a duplicate
motion body which omitted the pose-dependent head-angle limit.
Camp's Zoah-derived generated actor uses the same shared callbacks;
its original patrol, idle, segmented body, animation scheduling,
collision and draw routines remain intact. A future Zoah consumer
also uses the shared functions. Above the Excavation flight
control remains untouched; this is the shared ground/town service.

Host evidence for both commits: local standalone CMake generation
on user archive exact pinned source (CARA aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac,
CAMP f9a31d919a84475f9b5885cb3fb5b5601c817223,
town.cpp 8c7bcad9ea9330f533697aa6b33714275bc3d144,
townEdge.cpp c7c4a021151823e81917e8d68b9d92add410bf64).
The committed adapter blob IDs match the locally executed adapters.
Combined particle/motion generation for CARA passed; separately
tested the extracted Camp actor fragment with the exact current
CMake start/end anchors. Reversing the four Edge name/signature/call
edits recovers its original source exactly. Direct Python disc
assertions passed for all compared bodies, literal relocations,
task definitions and two Caravan particle records. Repeatable
CMake and Python fixture files added under tests/. The local
standalone fixture scripts and direct assertions exercise the same
conditions, not an execution of the full committed test suite.
No actual Vita compile/link, scheduler execution, GPU measurement
or hardware regression test in this checkpoint.

## E.5B.3C — Remaining NPC draw/attachment trace

CARA06073F5C dispatches four draw modes; original instruction body
selects 06073E08 for mode0, 06073E80 for mode1, 06073EF4 for mode2,
null for mode3. Modes0/1/2 also update native model flag bit 0x4
at NPC+3C (clear for mode0, set for modes1/2). Mode3 changes the
draw callback only. Two literal aligned script call candidates
060541A0 (NPC0, mode3) and 060542B5 (NPC0, mode0) show why a
Caravan-only sCaraNPC cast would be unsafe: NPC0 is the existing
sEdgeTask. Need recover both nondefault draw bodies and correct
typed dispatch for Edge and overlay NPCs; do not substitute a
global hide flag, alter collisions or pause actor updates.
Native entry and motion/particle services do not resolve this
missing draw-mode callback. Attachment initializer0606ECA0 also
has matching prologue bytes in RUIN06055604, EXCA06056548,
CAMP0606ABE8, ZOAH06096FC4, SEEK0606ED14; compare full bodies
and reuse existing Camp segmented-body implementation only when
descriptor/state contracts are established. No changes to these
callbacks in this checkpoint.

Next E.5B.3C draw-mode and attachment reconciliation, then audit
medium entity and NPC task disposers, animation state fields,
camera mode2/positional lighting, followed by build/dispatch
admission. Caravan remains outside live dispatch. Existing
Camp and Ruins use the consolidated services, so include them
in the next hardware gate alongside Above Excavation, Excavation,
G.45 morph and G.51 sound. Main remains bf05a30.

## E.5B.3C — Shared attachments and typed NPC draw modes

7092c20: compare native CARA0606E940..0606ECB7 with
CAMP0606A888..0606ABFF (0x378 bytes). Entire code/literal region
matches after relocating only the attachment vector, part table
and task definition addresses. CARA definition06086530
[0606EABC,0606EC40,0606EC8A,0] matches CAMP0607EB94
[0606AA04,0606AB88,0606ABD2,0]. Seven 0x14-byte part records
CARA06086498/CAMP0607EAFC match byte-for-byte, as do the 12-byte
attachment vectors CARA06086524/CAMP0607EB88. Shared native task
size0x34 is indicated by the creation callback (not a host size).
Move the existing Camp body implementation into shared generated
townEdge.cpp, retaining the same model8/pose70 seed, seven-link
physics, animation pose capture, transform ordering, impulse,
draw and body deletion. Pass the two actual overlay pointers as
typed init arguments; register the work area disposer. Camp and
Caravan use one implementation, not separate physics paths.

406fd0a: recover CARA06073F5C and its draw functions. Native mode0
clears model m8 bit4 and installs the normal actor draw, modes1/2
set bit4 and install alternate callbacks; mode3 clears Draw
without altering the animation flag, Update, collision or task
lifetime. Invalid mode leaves state unchanged. Native mode1
06073E80 copies the first uninterpolated pose translation into
NPC+E8, calls model+18 draw, then draws the shadow if root Y is
<=0x2000, using separate X and Z matrix translations and the
existing shared shadow resource. Mode2 06073EF4 pushes the
matrix, translates by NPC+E8, applies YXZ rotation from +F4
(MAIN06035D70), calls the model draw and restores the matrix.
No shadow in mode2. Existing Edge normal draw body (with current
view-relative scope) is generalized to sNPC*, retaining its
arithmetic and shadow resource lookup; the original typed Edge
callback becomes a forwarding wrapper. Caravan normal draw uses
that same implementation. The new alternate callbacks use the
existing model/matrix and bridge services; no shader or camera
override. Select callbacks using the actual linked task type
(Edge or Caravan NPC) with typed function pointers; no receiver
reinterpret casts, no writes to stale/unlinked/finished tasks.
Retain existing upstream script return0 convention. Guard missing
model draw data rather than dereference uninitialized poses.

Direct aligned two-argument script sites 060541A4 (slot0, mode3)
and 060542B8 (slot0, mode0) confirmed. The third aligned reference
at06071650 is a callback table entry, not a literal script call.
Modes1/2 are implemented from native body trace, but the aligned
call scan does not establish that every dynamic caller or later
overlay has been audited. The upstream interpolated animation
root flag path contains an assert in one position decoder;
review that path if alternate modes are exercised. Do not claim
alternate animation modes fully validated. No new binding for
other overlays yet; existing normal Edge drawing remains shared.

Host evidence: exact attachment disc fixture
tests/native_town_npc_attachment_disc_test.py PASS (blob
0111ab78ee64e0223e531b6567dd8fffd1203d43). Standalone CMake
attachment transform against pinned CARA source PASS; adapter
blob d555cda3e03051043a544527c1b363577c26e950 matches local test.
Exact native draw-mode disc fixture PASS (dispatch, flags, native
matrix calls, threshold and script sites). Standalone CMake draw
source fixture PASS; reversing the shared Edge signature rename
and appended include recovers the original source unchanged.
GCC C++20 -Wall -Wextra -Werror ASan/UBSan test of the production
typed draw-mode header passed for two different mock actor receiver
types, all four modes, invalid mode, null receiver and hide/show
with unchanged update state. Tested header, adapter and dispatch
test blobs match committed versions. Alternate draw .inc and
shared attachment task bodies have NOT been compiled in the full
Vita build or executed on hardware. The standalone fixture tests
the transformation and dispatch helper, not GXM or actual task
scheduling. Need compile/link, animation-root behavior and
resource lifetime coverage before hardware acceptance.

Next E.5B.3D: reconcile NPC control-mode initializer, idle and
animation queue paths, medium entity collision/draw/disposal and
slot ownership cleanup, then remaining camera mode/point-light
contracts. Keep Caravan outside active dispatch until admitted.
No rebuild requested at this checkpoint. Main unchanged.

## E.5B.3D — Shared NPC initialization, animation and ownership

9ac4d0a: CARA animation reconstruction used m1C for current
animation ID even though native init writes movement/turn rate to
m1C. The shared native animation controller instead uses
m2C_currentAnimation. Recover this through the existing Edge
implementation rather than a second controller. Native comparisons
against RUIN (original Disc1):

| CARA address | RUIN address | Compared bytes |
| --- | --- | ---: |
| 06075858 | 0605C1BC | 0x11E |
| 06075976 | 0605C2DA | 0x1B8 |
| 060734A8 | 06059E0C | 0x140 |
| 06073652 | 06059FB6 | 0x320 |

All compared regions match after relocating the identified
local literals. The idle table is identical (20 bytes) in
RUIN060604B0, EXCA06066324, CAMP06080180, CARA06087B1C,
ZOAH060BA9F8, SEEK0608351C, E0060605FBAC, E011060621E8,
E0140605FCF8. Shared Edge state machine is extracted unchanged
except the typed sNPC receiver and call to shared walk/run.
The existing idle selector receives the active overlay's
authored descriptor, retaining the old Ruins fallback only
for unaudited overlays. Lookup happens only in the idle branch.
Caravan uses the shared animation queue consumption, idle
selection, interpolation, fixed-point movement-distance
accumulator, walk/run thresholds and footstep timing. Retains
its own motion dispatch and collision registration; Camp's
previously tested animation-state consumer is not changed here.
Above Excavation flight animation is untouched.

162a0e5: native CARA06074B74 and CAMP06070ABC match over 0x3FC
bytes after relocating three local helper pointers
(06074A8E/060709D6, 060733A8/0606F2F0, 060733BC/0606F304).
Two explicit CARA mode2 actor records 06083C30/06083D3C have
native patrol bounds at 06083A40/06083D2C. Move the existing
Camp patrol adapter (including animation lookup) into generated
townEdge.cpp. Both Camp and shared init control mode2 select
lagiUpdateTownNpcPatrol. Portable patrol core, arithmetic,
collision solve, bounds and RNG handling unchanged. No new
AI or scene-specific movement. Literal scan of all candidate
aligned CARA 0x17C descriptors found 61 candidates, 58 mode4,
2 mode2, 1 mode3 (Edge). This is a candidate scan, not a live
actor count or proof of all dynamically reachable records.

5278a83: explicit host initialization of shared actor motion
and animation fields, preserving m1C authored rate. Native
mode4 initializer uses MOV.B 1 at Saturn+14E; the host field is
s16, so initialize 0x100, consistent with Camp. Edge and
Caravan person tasks register typed disposers. On Delete,
clear both host proxy views only when the slot still belongs
to that actor, using checked slot bounds. Medium non-NPC
registration clears a stale person view when replacing a slot;
its deletion preserves a successor. Medium task definition
06087A98 has size0x90, native callbacks 06072F5A/06072F9A/0/
06073060. 0x170-byte region at CARA06072EF0 matches
RUIN06059854, EXCA0605A798, CAMP0606EE38, SEEK06072F64,
ZOAH0609B214 after relocating the two active callbacks.
Keep current CARA descriptor layout and native update/removal
ordering; the other translated overlay entity types are not
assumed interchangeable merely because of size. Existing
collision, VDP1 model lookup and authored YXZ matrix path
retained. Add view-relative submission scope as for existing
ExcaEntity/Edge. No change to Neptune or flight controllers.
Medium factory not moved into common source in this checkpoint;
further reuse can follow a descriptor-layout audit.

Host verification this session:
- Direct Python comparisons against user-supplied extracted
  Disc1 archive passed for the listed native animation and
  patrol regions, idle tables, two patrol descriptors and
  medium task instruction region across six overlays.
- Exact pinned source blobs checked locally: townEdge
  c7c4a021151823e81917e8d68b9d92add410bf64, CARA
  aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac, CAMP
  f9a31d919a84475f9b5885cb3fb5b5601c817223.
- Standalone CMake generation passed; combined NPC adapter
  ordering passed on the original files (particle, motion,
  animation, lifetime, patrol, attachment, draw as applicable).
  This is a source transformation check, not the complete
  CMake Vita build. Adapter blobs 2fdd89a/30afdc1 and slot
  helper edb92f2 match local tested files. Added reusable
  source and disc fixtures under tests/.
- GCC C++20 -Wall -Wextra -Werror -fsanitize=address,undefined
  -no-pie compiled/executed exact slot helper/test blobs
  edb92f2/d7802ae: PASS replacement, stale owner rejection,
  both proxy views cleared, absent slot and bounds.
- The shared patrol/controller body has not been executed
  in a new target runtime test; actual resource teardown
  and actor animation/footsteps require Vita validation.

Next E.5B.3E: remaining camera mode2 and point-light producer
contracts, then native overlay admission and compile/link
verification. Earlier alternate draw animation-root assertion,
other task ownership and complete callback semantics remain
review items. No claim of full Caravan readiness. Main remains
bf05a30; no rebuild requested at this checkpoint.

## E.5B.3E — Shared positional light and camera mode 2

d9b1aff: Disc1 comparisons of the positional light producer
(0x4E bytes) and draw callback (0x30 bytes), including resolved
PC-relative literals:

| Overlay | Setup | Draw |
| --- | --- | --- |
| CARA | 06075D5C | 060762C8 |
| CAMP | 06071CA4 | 06072210 |
| ZOAH | 0609E080 | 0609E5EC |
| RUIN | 0605C6C0 | 0605CC2C |
| EXCA | 0605D604 | 0605DB70 |
| SEEK | 06075DD0 | 0607633C |

All six setup and draw instruction regions match. Setup selects
the positional draw callback and calls the same native kernel
0601E0B4 boundary. Draw calls 06036034, 0601E200, 0601DF14
(transform position, publish point-light parameters, setup
zero-direction RGB). CARA already binds 06075D5C to
townCamera_setupWithPosition. d29272d extends the existing
hardware-validated Camp selector adapter to CARA only: activate
once after reset, not on each Draw. Existing Camp behavior,
directional/interpolated producers, field lighting, Neptune
and other overlay activation remain unchanged. No second light
controller. The comparisons establish equivalent producer/draw
contracts, not independent verification of the kernel body or
runtime selector persistence in Caravan. Other overlays'
live producer paths must be audited before enabling them.

9c1933c: recover shared mode2 callback, rather than alias mode1
or mode3. CARA0606FEB8 through 0606FF9B (0xE4 including the
LCS wrapper and local constants) matches CAMP0606BE00,
ZOAH060981DC, RUIN0605681C, EXCA06057760, SEEK0606FF2C.
Dispatch selects the LCS wrapper at +B0 or normal update;
LCS first calls the existing shared cursor movement routine
(CARA0606F3EC), then tail-calls the same mode2 body. The
normal update clears m2C, uses held button config indices
15 (subtract) then 11 (add) with 15 taking precedence,
updates m30 by +/-0x2D82D8 with 32-bit wrap, sets distance
0x5666, copies yaw to m68[1], uses m18_position as target,
and sets interpolated camera position from that target with
0x4800*sin(yaw), +0x3000, 0x4800*cos(yaw). It does not
overwrite raw camera position or the other rotation axes.
Reuse fixed-point MTH_Mul/getSin/getCos and shared cursor
movement. Integral switch accepts native mode2 without
changing the pinned enum layout or other modes' behavior.

9049938: add reusable Disc1 mode2 fixture verifying callback
bytes, dispatch literals, shared cursor instructions, and
the fixed-point/angle constants across all six overlays.

Producer reachability: the CARA native dispatcher has a
mode2 branch, but the local direct/literal references found
at 0606ED76, 060706E8, 06070768, 060707BE, 060708B8,
06070A14 do not establish a reachable mode2 setter.
The explicit nearby writes at 060706EC, 06070772,
060707C2 and 060708BC use 0/1/1/3. The immediate-2 write
at 06075DE8 belongs to the separate lighting camera task,
not sMainLogic tracking mode. Do not invent a mode2
producer, force it during fixed-camera setup, or infer
unreachability solely from this scan. Existing mode1 and
mode3 setters unchanged.

Verification this session:
- Both native Disc1 fixtures passed using the user-supplied
  PDS_Disc_1_contents.zip.
- Standalone CMake 3.31.6 mode2 transformation passed on
  the exact pinned townMainLogic.cpp blob
  cc4ff2e5ce10ae1ef1d2c0f86d0a42d489c66886.
- Extracted generated mode2 callbacks and dispatcher passed
  a GCC C++20 ASan/UBSan host harness using the upstream
  fixedPoint header and CosSinTable, with mocked input,
  task state, cursor callback and fixed-point multiply.
  Checked missing Edge guard, normal/LCS selection, target
  and offset, unchanged raw position/other axes, positive
  and negative held buttons, both-buttons precedence,
  yaw wrap, quarter turn, and unchanged modes 0/1/3
  dispatch. This was an ad hoc extracted-code harness,
  not a full compiled town translation unit or Vita test.
- Reviewed the committed CMake selector and mode2 patches.
  Full generated-source/target build, native mode2 producer
  reachability and actual camera/light behavior remain open.

Next: audit remaining animation-root assertion and native
callback/ownership contracts, finish any relevant producer
reachability trace, then gated Caravan compile/link and
dispatch admission. Keep Caravan outside active dispatch
until those checks pass. No user rebuild requested; main
unchanged.

## E.5B.3F — Shared interpolated animation root contract (part 1)

1978ad5: resolve the alternate NPC draw mode root assertions in
the common generated kernel/animation.cpp rather than introducing
a Caravan-only animation path. The two missing root flag 4
branches at MAIN0602265A (mode4) and MAIN06022762 (mode5)
match across 0x32 bytes, including the test, three track calls
and stores. The PC-relative literals at 06022638/06022740
resolve the same track decoder 06022D44. When the flag is set
on frame zero, the returned track 0/1/2 samples replace the
three root translation components. When clear, retain the
existing default-pose assignment and track advancement.
Reuse stepAnimationTrack; preserve two-/four-frame
interpolation, track status, and the other model callbacks.
Apply in generated source only. No changes to extern/Azel,
the renderer or overlay dispatch.

850c203: the native signed CMP/GE at MAIN060226CE/060227D6
skips look-ahead when current frame >= frame count - 1.
Mode4 previously used >= in the opposite (sample) condition,
which advanced the track on a terminal sample frame. Correct
to the strict condition already used by mode5. No other
animation arithmetic changed. Extend the reusable Disc fixture.

Verification on the supplied extracted Disc1 and Azel archive:
- MAIN load base 06006000 confirmed in PDS_Tool.cpp.
- Disc fixture tests/native_animation_root_disc_test.py PASS.
- Exact archive animation.cpp blob
  86e2042df39c0dbaf51586f2a260e5682d277394.
- Standalone CMake 3.31.6 generation PASS. GCC C++20
  -Wall -Wextra -Werror ASan/UBSan extracted callback harness
  PASS for flags clear/set, modes4/5, signed initial samples,
  signed deltas, subframe interpolation, track advancement and
  terminal look-ahead guard (eight combinations). Reusable host
  fixture added. The vector track decoder and generated callback
  bodies are real source; model/vector/track types in the
  harness are mocks, not a full native translation unit.
- Committed adapter/disc fixture blobs match tested
  86235a86fed86b9bf4952591560f19e8f1ee0901 and
  95f0157559368a3f60d8599562b3e322cee5beb5.

Remaining E.5B.3F: continue task ownership/callback review.
The upstream CARA atmosphere Update 0607232C directly
publishes color and range to the camera task; creator
06072440 has a 0x1C native task size and references from
multiple scripts. Audit the camera/owner lifetime and
authored parameter math before changing this producer.
No assertion that every callback or producer is complete.
Full Vita build, Caravan dispatch admission and hardware
validation remain pending. Main unchanged. No rebuild
requested at this checkpoint.

### E.5B.3F — Atmospheric lighting producer (part 2)

5a7e767: native atmosphere Update/creator instruction region
(0x134 bytes) and common literal block (0x1C bytes) match
exactly across CARA0607232C, CAMP0606E274, RUIN06058C90,
EXCA06059BD4, ZOAH0609A650, SEEK060723A0. Each creator
allocates 0x1C native task bytes under townVar0 (06052654);
the four-word native task definition has only Update.
All use the same camera global (0605265C), RNG, sine table,
modulo and fixed-point multiply boundaries. CARA has 26
aligned creator references, all immediately following
positional light setup 06075D5C, with exactly three 0x28
parameter records (06083404/0608342C/06083454). All three
modulo divisors are nonzero and phase increments plus maximum
jitter are below a full turn. This is a static scan of aligned
references, not a guarantee of all dynamic call paths.

Move the existing upstream CARA implementation into generated
townCamera.cpp and bind CARA06072440 to the shared creator.
No new light renderer. Retain the original RGB fixed-point
modulation, range modulation, two phase accumulators and
one RNG sample per valid update, shared by all wrap jitters.
Do not alter Camp's separate fade/name-entry producers or
activate unverified consumers in other overlays. Preserve
upstream script return-zero convention; native creator returns
a task address, so script-result semantics remain a review
item if a consumer uses that value.

Host lifetime changes: explicitly initialize phases/jitters,
register a typed disposer, borrow the current subscene root
and retire if replaced/finished/unlinked. Resolve the live
camera through the linked task registry before accessing
typed fields; skip writes when absent, wrong type or
finishing/deleting. No extra selector pushes or direct GPU
state updates. The current shared camera owner lifecycle
itself is unchanged; real scheduler deletion, transitions
and renderer output need target verification.

Verification:
- Exact pinned CARA and townCamera blobs
  aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac and
  079aa3b0a8d4acf5b28ae7e1c9d1a98162c0af44.
- Native disc fixture PASS across all six overlays and
  all 26 aligned CARA sites.
- CMake 3.31.6 standalone generation PASS for both files.
- GCC C++20 -Wall -Wextra -Werror ASan/UBSan host fixture
  PASS: generated code, original sine table and all three
  authored descriptors, 120 frames each (360 total),
  RGB/range compared against a signed 64-bit reference,
  phase/jitter and one RNG sample per valid update, missing/
  wrong-type/finished/deleting camera, replaced owner,
  invalid creator root and typed disposal. Task registry,
  RNG and runtime interfaces are mocks; no hardware test
  or full translation-unit compile.
- Adapter and disc test hashes match locally tested
  a92f229da1806ab8f3ee6277a61eae5ad4fb3a22 and
  4f5db7a4f9dd70737b3f97cc03eed429be60ced0.
  Host fixture tested blob 07b78c671e0696da88efd0eaf344939c1afc76c4.

Next: finish callback/ownership admission review, including
timed cutscene descriptor task 060710C6 and any remaining
mode2 reachability evidence, then gated compile/link.
Caravan remains excluded from active dispatch. No new
hardware build requested; main unchanged.

## E.5B.3G — Timed palette closure and staged Caravan admission

The timed CARA060710C6 task was already implemented by d0ecd0c
(E.5B.1C), so do not replace it with another controller. Rechecked
the native body, creators and literal pool (0x1F0 bytes) at
CARA06070F28, CAMP0606CE70, ZOAH0609924C, RUIN0605788C,
EXCA060587D0 and SEEK06070F9C. All six match after relocating
six known local pointers. Confirmed CMP/PL after decrement,
u16 hold, stop/loop semantics, native DMA and CRAM target.
The one aligned CARA creator reference at 06054204 is the
ordinary call at 06054200 with descriptor06082BB8. Following
opcode46 (0605420C) uses the EPK frame, not the previous
native return; subsequent native call overwrites that return.
Do not invent a host pointer-valued script result for this
site. Other dynamic scripts remain outside that proof.

807851e adds shared palette ownership protection: preserve the
original native subscene owner address at creation, retire when
the owner changes, unlinks, finishes or enters deletion, even if
the same overlay remains current. Reject a deleting root at
creation. No changes to native clock, palette parser, DMA or
renderer. GCC C++20 -Wall -Wextra -Werror ASan/UBSan standalone
task fixture passed old timing/ordinary draws, overlay change,
same-overlay replacement, unlinked/finished/deleting owner and
invalid creator cases. The committed service/test blobs are
a09252b1e32078fe565c51d70a16fb9f250eebf1 and
e929aec165ff41a7949d02353e1f64d71b5f52bd. The unchanged
palette cursor header is c05b46af7cd9ee7a2ed679116fb18f91fcf4dc39.
a296081 adds a reusable six-overlay Disc1 fixture; PASS on
the supplied archive, blob6051b693d5e9d3ae7e397bed93afb9f6f2c27a4f.

bcd0490 stages a separate LAGI_CARAVAN_BUILD_SERVICES option
(default OFF). It appends the native CARA translation unit to
the existing generated-source list, adds the local town include
directory and explicitly retains the native entry symbol at
link time so --gc-sections cannot conceal its dependency graph.
Host GCC/nm smoke check confirmed the Itanium C++ mangled name
_Z21overlayStart_TWN_CARAP10s_workAreaj. This is not a Vita link.

6f158b7 adds opt-in LAGI_CARAVAN_ACTIVATE (default OFF, requires
BUILD_SERVICES and E022_ACTIVATE). Native loadTownPrg admits
only the exact status57/overlay1/setup0/TWN_CARA combination.
No manual story flags, alternative boot path or other Caravan
setups. Module exit follows the same MAIN return-WORLD handler
as status55/56/58/5A; existing setNextGameStatus preserves an
already authored pending destination. Wait in module state1
while the retiring town work area is still linked, including the
interval after its shared Delete clears manager m8. Do not
dereference the old townDebugTask2 address. When build services
are enabled, shared registerNpcs uses linked-task lookup before
retiring the previous subscene root, rather than dereferencing
a possibly retired townVar0. The runtime gate defaults OFF.

Verification this session:
- Native entry fixture PASS: COMMON status57 0209, pair9 0100,
  overlay filename, MAIN BRAF base06027AA8 and common exit
  handler060283F0, required CARA assets present.
- Standalone CMake 3.31.6 dispatch fixture PASS on pinned
  town/town.cpp (with original CARA branch removed as production
  trim does) and moduleManager.cpp. The fixture does not execute
  all the production CMake transforms or compile those TUs.
- Exact committed adapter/fixture blobs checked against local
  tests: 9ad20e06fb50915b0c69bd0051c496b84bd95924,
  c1a429cb61b071a9ae4beb58da47d569fbc7ced6,
  79b3a8c73b594f093d6263d10ac512c4d6f168d3.
- Re-ran local native mode2, positional light, interpolated
  animation-root and atmosphere disc fixtures: PASS.
  Re-ran root and atmosphere sanitizer host fixtures: PASS.
- No VitaSDK or PSP2CGC in this environment. Full generated
  source configuration, target compile/link and hardware
  validation are not established. Native mode2 setter reachability,
  dynamically reached callbacks, all story branch semantics and
  actual native scheduler/graphics/audio lifetime are still
  runtime review items. Do not report them as accepted.

### First target build gate

Use the existing successful Windows Vita build configuration,
retaining all normal native/A3/WORLD/E021/E022 flags. First set
-DLAGI_CARAVAN_BUILD_SERVICES=ON -DLAGI_CARAVAN_ACTIVATE=OFF and
build Lagi.vpk-vpk. This is the compile/link checkpoint only:
do not select Caravan in this configuration. If it fails,
capture the complete configure/compiler/link log and stop.
If compile/link passes, enable both flags and rebuild before
the first Caravan runtime test. Do not bypass the source/link
gate or claim runtime acceptance from a successful host test.

Hardware checklist for the opt-in candidate:
- Startup, save load, Camp morph audio/colors, menus and WORLD
  unchanged; no regression to validated flight and battle.
- From the native WORLD route, choose Caravan, verify status57
  and setup0; correct assets, transition/fade, sound bank/BGM,
  opening EPK, timed background/CRAM, camera and lighting.
- Check Edge movement/collision/LCS, visible NPC animations,
  patrol/attachments and normal interaction; record missing
  callbacks, hangs, visual deviations and frame-rate.
- Exit through authored path to WORLD; no owner reuse, stale
  palette/lighting writes, looping or crash. Re-enter and repeat
  where the game permits without modifying story bits.
- Capture complete log plus video for first failure or successful
  traversal, including startup and transitions. Compare to Saturn
  for visual/sequence acceptance before considering main merge.

Main unchanged. First target build is now requested; hardware
readiness remains conditional on target compilation and linking.

## E.5B.3G — Hardware results for 0b12fb6 (2026-12-13)

User report: 39 PASS, 2 FAIL, 1 PENDING out of 42. Both build
gates and installed target passed. All seven reported FPS
measurements are 30. Caravan opening cinematic, native
status57/setup0 admission, geometry, background, timed CRAM,
NPCs, camera, lighting and repeated WORLD exit/re-entry pass.
Forbidden Zone unlocks. Failed dialogue/story interaction:
NPC speech absent, text advances too quickly, shopkeeper Talk
does not respond correctly, shop functions incomplete.
Additional presentation issue: fire ground glow should blend
like Camp. Dragon saved geometry/colors pending, not failed.
Subsequent-area failure: log reaches status61/mode3 and zero
model submissions; Forbidden Zone is a separate field admission
boundary, not evidence of failed Caravan teardown. Preserve
the validated Caravan entry/exit and do not force story flags.
Evidence: lagi(20261214-014322).log and
Lagi - Lagi(20261214-014331).mp4. No new implementation of
Forbidden Zone at this checkpoint.

## E.5B.4A/B — Shared town speech and playback lifecycle

63a1aa7 binds missing one-argument CARA060715FA to existing
townCreateCutscene (the already used Camp speech path), rather
than adding another audio engine. Native 0x3E creator region
matches CAMP0606D542, ZOAH0609991E, RUIN06057F5E,
EXCA06058EA2 and SEEK0607166E. Literal targets agree for
npcData0, cutscene global, main-logic owner, task creation
and start callback. Native scan: 294 aligned one-argument
references, 255 distinct PCM names, 96 present in supplied
Disc1, all present sizes positive/even. The other 159 names
are absent from this archive; do not infer that they are
reachable on Disc1, or fabricate replacement audio. Dynamic
script reachability and disc selection are separate checks.

f7d585e binds zero-argument CARA06071638, native BRA tail
wrapper to already-bound 06071544, to townDeleteCutscene.
One direct aligned call confirmed in shared script06072C54.
The existing wait/remaining-frame callbacks remain intact.

98a03e3 closes shared raw PCM after both source consumption
and playback queue drain. Previously raw updater published
state5 directly, making generic stop return before releasing
its mounted GFS handle. Raw early close also avoids EPK-only
font and entity teardown; null metadata (failed open) handled
without dereference. Stop/close is idempotent; read failure
cannot submit a new packet after closing. Delete clears the
stream pointer after stop and clears the global cutscene
pointer only if still owned. EPK parser and rendering unchanged.
Shared raw updater is also used by field/battle voices;
natural raw closure applies there too. Regress those paths.

6cdf035 compares distinct speech Draw bodies, 0x42 bytes
identical across all six overlays: CARA060713C8,
CAMP0606D310, ZOAH060996EC, RUIN06057D2C, EXCA06058C70,
SEEK0607143C. Native speech calls common input service with
parameter4 (EPK uses7), calls raw updater0600F308, retires
on VM skip flag or playback state5. Native creator does not
assert EPK mF4 or overwrite mF0. Separate raw speech Draw
from EPK control handling using existing metadata marker,
retain VM flags, and keep superseded speech tasks from
taking the single host PCM queue back from the new owner.
Continue using actual 60Hz consumed-audio timeline for
opcode46 subtitle wait; no arbitrary text delays.
The EPK creator remains unchanged. Host-only owner fence
is intentional; actual runtime scheduling and skip behavior
still require target tests.

Verification: extracted Disc1 native fixture
tests/native_town_voice_disc_test.py PASS. Standalone
CMake source transformation PASS against pinned CARA source
aaeb34ae00f46363b7a7a4aaef1fdce28e1578ac and townCutscene
87168de3e22ec479531eff85c90ba0206a716c41. Host GCC C++20
-Wall -Wextra -Werror ASan/UBSan fixture
tests/native_town_voice_host_test.py PASS: busy retry,
queue drain before close, natural/failed close, read error,
repeated delete, successor ownership, raw vs EPK Draw,
native input parameter4, skipped creation and VM flags.
Fixture extracts actual raw update and new guard bodies;
uses mocked disc/audio/task APIs and EPK remainder. It is
not a full generated target TU or actual audio playback test.
Committed adapter/test hashes match tested
82a28abd923a9db8fbca387e52c2d6e5ef40ef54,
f5004ac577472449824cf9c5d9429d3a2171e00c,
218d04e578be32987846ddc5df0be21235b410c9.
Need target compilation and voiced dialogue duration/skip/
repeated interaction acceptance. Do not claim audio parity
or full completion of the VM audit yet.

## E.5B.4C — Shopkeeper dialogue callback reconciliation (part 1)

187b266: four native NPC script entry points match already
used Camp bodies: CARA06074250/CAMP06070198 (0xD0),
06074320/06070268 (0x60), 06074618/06070560 (0x104;
only relocated helper pointer at +8C), 0607471C/06070664
(0x94). Respect the same native argument narrowing and
return-register behavior, not a generic return0 fallback.
Move existing generated Camp wrappers to common
townScript.cpp under shared town/WORLD build flags, bind
both Camp and CARA to the same implementations; leave
other overlay bindings unchanged. No copy of NPC animation
state machine or new renderer path. Existing setup/queue/
turn/return code bodies are retained with shared names.
Dynamic actor validity remains to audit, as before.

Aligned CARA references: turn toward 156, restore turn 51,
set animation 754, schedule animation 437. Counts are static
literal references, not executed events. Six identified
shop two-option menu sites (0605B5AC, 0605B91C, 0605BB28,
0605BE44, 0605C1BC, 0605C48C) use opcode39, add1, then
opcode22 three-arm call. Choice result1 (Talk) maps to arm2;
choice0 maps to arm1, shared script0605AF24. Native shop
entry06077C80 has four two-argument sites at0605AF38,
0605AF60, 0605AF88, 0605AFA0 selecting authored record
tables06083A10/060839D8/060839A4/06083978 by story state.
The actual shop task/service and transaction semantics
remain unimplemented. Do not change menu result indexing
without evidence; Talk includes missing voice/animation
callbacks now bound, but branch correctness still needs
hardware testing.

Verification: tests/native_caravan_npc_script_disc_test.py
PASS. Standalone CMake extraction/binding transform PASS on
pinned townScript3001d56ee42e5ecc1fed49268b80f0d1ac377289,
Zoah9548d78e1b38fc9359d689fb4378dd65c4100e9a and CARA
source. Ad hoc GCC C++20 ASan/UBSan mock harness compiled
generated shared bodies: zero/local/external animation,
signed-byte narrowing, queue, return registers and turn
restore PASS. Full target TU/link not attempted.
Committed adapter/header/disc fixture match tested hashes
4356d5969fab2bad7247256b9037aa7e2714eda9,
3660c78122c7f90c9825eaeb65a3b30d1a69f96b,
c108ed201580037db76f1eb4ac0cda3573e4685a.

Next: finish E.5B.4C dynamic topic/actor callback audit;
E.5B.4D native shop menu owner, tables, buy/sell item and
gun-part transaction boundaries, using existing inventory
and native UI services. E.5B.4E compare fire glow material
with Camp's existing correction before changing Neptune.
No shop transaction or glow fix in this batch. No hardware
rebuild requested yet, and main unchanged.

## E.5B.4D.1 — Native shop catalog and transaction core

59e9720 adds portable native_shop_catalog.h. 9830f14 adds
native_shop_transaction.h. e755d2c verifies original entry and
arithmetic anchors across twelve town overlays. Neither helper
is yet invoked by the live town dispatcher. Keep the shop
entry unbound until its UI and scheduler owner are integrated.

Reopened the user-supplied extracted Disc 1 archive and pinned
Azel source. CARA0605AF24 checks story bits 0x61, 0x5D, 0x59
in that order, then passes one of four original descriptors
to CARA06077C80 with second argument zero. The descriptor
contains two EAs to big-endian s16 item-ID lists terminated
by -1, with authored order retained.

| Descriptor | Items | Gun parts |
| --- | ---: | ---: |
| 06083978 | 4 | 1 |
| 060839A4 | 12 | 4 |
| 060839D8 | 15 | 5 |
| 06083A10 | 16 | 5 |

COMMON0020EFBC slots 0/3 select the original sale ordering
(56 item IDs at 0020EE74, eight gun-part IDs at 0020EFAA).
These are eligible merchandise lists, not the player's owned
stock; the eventual UI filters by actual inventory. Slots 1/2
are not the shop's consumable/gun-part sale lists. Read price
from COMMON0020C3F6 + 12*id as unsigned halfword, verified
against the native buy branch at CARA06077510 and displayed
price at 06076C58. Do not treat the signed individual bytes
in sObjectListEntry as the price or apply this interpretation
to other object classes. Sale at 060778E0..E8 zero extends the
price and halves it before multiplying by quantity. Native
quantity editing at 06077680..86 and 060776D4..DC constrains
count to 99 and quantity to 9. Buy confirmation at 060777DA,
sell confirmation at 060778C0 use MAIN game's Dyne field
offset 0x2FC; sale saturates at 9,999,999 (literal at
060778C4). No new saved-state schema or wallet.

Portable quote helper verifies catalog membership, quantity,
count and funds before producing a post-trade balance.
Rejected trades leave the supplied balance unchanged. This
prevalidation of invalid/corrupt host values is intentional;
it is not a claim that Saturn itself guarded every invalid
call. Gun parts use the same count storage as other IDs
below 0x4D. Native Delete at 060779E4 reads equipped
weapon at gameStats+0xA (state+0x2C4), checks inventory
(state+0x276), and clears weapon only if no copy remains.
Keep equipment repair at retirement, not on every sale.
The eventual adapter must call existing mainGameState
getItemCount/setItemCount and m38_dyne; do not implement
parallel inventory or speculative story flags.

### Native shop owner and presentation boundary

Compared nine instruction spans and shared literals for
CARA06077C80, CAMP06073BC8, E0060605DBAC, E0110605EC58,
E0140605DEF8, E0210605E528, E0220605DC40, EXCA0605F528,
JIRI0605DC68, RUIN0605E5E4, SEEK06077CF4, ZOAH0609FFA4.
These specific native entry/arithmetic/lifetime spans match;
the entire shop body and every possible script call have
not yet been proved equivalent.

CARA06077C80 tail branches to 06077A46. Creation at
06077A48..62 calls MAIN0602FA66 with size0x40C, task
definition06087EF4 = {0, 06077284, 060779DE, 060779E4}.
MAIN0602FA8A..98 follows next-sibling links, not the child
link. MAIN060304E8..FA publishes script work area at
0605264C; creator06077A64..76 pauses that exact owner
via TASK_FLAGS_PAUSED=2. Native Delete06077A2E..44
restores the script pause state. This matters in Lagi:
paused tasks skip their children in processTasks, so a
shop child of the paused script cannot update. Use a
typed sibling, live-owner lookup and retire/resume fencing.
Verify native UI resource restore before enabling it.
Original labels: Buy Item, Sell Item, Buy Gun Part,
Sell Gun Part, Switch Sell/Buy. Native graphics init
06077B18..6E loads SHOP.SCB and SHOP.FNT/ITEM.FNT,
CRAM transfer at 06077B2A..34. Reuse native VDP2/text,
menu cursor, font, input and sound services. Do not
replace with a new renderer or pause the whole engine.

Verification in this session:
- C++20 -Wall -Wextra -Werror ASan/UBSan no-PIE:
  native_shop_catalog_test.cpp PASS on actual extracted
  TWN_CARA.PRG and COMMON.DAT, all four descriptors,
  shared sale lists, price/half-price, malformed pointer,
  missing terminator, invalid ID and unchanged output.
- native_shop_transaction_test.cpp PASS: capacity/funds,
  quantity bounds, half-unit rounding, wallet saturation,
  item and gun-part trades, reject without mutation,
  equipment retirement rule. Pure functions only; no
  actual save or runtime game-state write tested.
- native_shop_disc_test.py PASS on extracted Disc 1,
  including sibling allocator and script pause anchor.
- Tested Git blobs for catalog/header test:
  210d6e01a276efd8d7a983210dea64b1748754e3,
  f38f41ae93428f4e6ffca6693c6b9e9f01792f4d.
  Transaction/header test:
  bd73d4664149f5c52ffea346613a8320ecc45ea9,
  9dd46d724c925ad95f5cb910a68c0423676e81b8.
  Expanded disc test: 87908676d35bd300abf478df16a7ec53d3f20f6b.

Next E.5B.4D.2: native menu owner, input state machine,
font/VDP2 state acquisition and restoration, typed game-state
commit boundary, row selection and quantity controls. Keep
Talk verification and fire glow on the remaining list. No
Vita rebuild requested at this isolated checkpoint.

## E.5B.4D.2 — Shop navigation, live state boundary and ownership helpers

7b739d4 introduces the portable shop navigation controller,
ebe724f adds the typed session and 9b9429d adds script-pause
ownership guards. All remain outside active runtime dispatch.

CARA native update 06077284 dispatches work-area byte +3
states 0 entry, 1 category, 2 buy/sell selector, 3 merchandise,
4 quantity and 5 closing. Native input at 060501B8 uses word
+8 (new edges) for category, direction, list and confirmation;
quantity up/down reads word +C (repeat). Native masks:
up=10, down=20, left=40, right=80, confirm=06, cancel=01
(hex). Category enter accepts mask86. State1 category rows
use native indices 0/3 (items/gun parts); beyond either row
moves to state2. State2 up/down returns to category selection,
left/right selects buy/sell. List state3 wraps within the
current page; left from first page and cancel return to
category. Page helpers at 06076C98 and 06076DDC step by
five for authored buy rows and filter owned sale rows.
Quantity state4 processes repeat before confirmation,
increments only within the existing transaction constraints,
and cancel returns without a commit. Confirmation commits
once, refreshes rows, clamps page/row, and moves to state2
if no sale rows remain. State5 counter initialized to two
at 06077274..76; 060779B2..BC decrements until negative.
Host model has an explicit Retired state. Sound IDs returned
to the eventual native sound service: 0 enter/confirm
quantity, 1 cancel/close, 2 row, 5 invalid, 6 page,
10 category/mode, 40 quantity, 41 completed transaction.
The controller retains the verified input priorities but
does not yet reproduce every original drawing, cursor,
fade, text or opening/closing resource side effect.
Stale or corrupt live balance rejection is an intentional
host safety check, not an assertion about original invalid
input handling. Quantity is not committed on entering the
quantity state or on cancel.

Session loads both catalogs and all referenced COMMON prices
before becoming ready. It retains only authored IDs/prices
and transient navigation; reads current counts and Dyne on
each confirmation using the existing getItemCount and
setItemCount API and gameStats.m38_dyne. The enum type is
derived from gameStats.mA_weaponType; this matches the pinned
common.h declarations. Commit revalidates the live balance
and updates the existing two fields synchronously. It does
not maintain a second wallet or inventory. Retire applies
the recovered equipped-gun rule to supported gun IDs and
is idempotent. Invalid catalog load leaves an existing
session unchanged. No runtime game-state mutation is
enabled by this commit.

ScriptLease checks the root, exact direct-child script
anchor, live script-owned subscene and overlay identity.
It uses linked task lookup and node identity rather than
dereferencing a stale work area. Acquire refuses an already
paused script; caller must first acquire presentation.
Valid requires the same live root/script/subscene and pause.
Release clears only the owned live script pause; an invalid
subscene with the same still-live script can resume, but a
replacement/deleting/unlinked script/root is not touched.
The eventual concrete task must be a sibling and release
after presentation cleanup; a single active shop must fence
re-entry. This helper is not the concrete typed task or a
scheduler execution proof. Node addresses are borrowed
identities, not generation tokens; no claim of arbitrary
allocator ABA protection.

Verification this session:
- C++20 GCC -Wall -Wextra -Werror ASan/UBSan no-PIE:
  native_shop_navigation_test.cpp PASS (entry, category,
  mode, list wrap, page boundaries, quantity repeat/limit,
  cancel, changed wallet, trade, empty sale and retirement).
- native_shop_session_test.cpp PASS on actual extracted
  CARA and COMMON data with a mock of the existing Azel
  game-state API. Purchase, sale, live rejection and
  equipment retirement verified; not actual save writes.
- native_shop_owner_test.cpp PASS using production linked
  lookup helper and mock scheduler nodes (pre-paused,
  duplicate acquisition, replacement subscene/script,
  deleting root, unlink, invalid sibling anchor and overlay).
- Expanded native_shop_disc_test.py PASS on Disc 1:
  seven additional code-only spans across twelve overlays,
  input global and masks, five-row page helpers, close
  counter anchors. Does not prove every presentation call.
- Committed hashes match tested navigation/header test
  3eba06a11d05bf3d11dedbe89c7a3ac9c4a3f583,
  53da2fa22347ec1b477039f9b462f2b91d86d936;
  session/header test 742ac1ac2c8ec132060a54206e58530a72eae869,
  5b40fc41e8bb064deb926b6000c99ee35bb5ed5d;
  owner/header test 58a9df7a652ffe31f0919fa26f6667ff017cf9a6,
  8347e71c47e04870f25e255d833541d904ab2c1f;
  expanded Disc fixture 51770d94bf10130fe4f6631d26c84c34cf182097.

Next: E.5B.4D.3 recover original shop presentation resource
acquisition/restore (SHOP.SCB, SHOP.FNT, ITEM.FNT, native
VDP2 and cursor/text services), attach concrete typed sibling
task to currentResTask, validate native script yield and
close ordering, and only then bind CARA06077C80. Remaining
E.5B.4E fire glow and E.5B.4F hardware validation unchanged.
No full Vita compilation, activation or rebuild requested
at this checkpoint. Main unchanged.

## E.5B.4D.3A — Shared shop art and VDP2/font acquisition

705f57b recovers native art by resolving PC-relative literal
loads relative to the verified shop entry, not by copying
Caravan-specific data into other overlays. All twelve prior
shop overlays have identical authored compressed map, CRAM,
layer descriptor and cursor data at their relocated EAs.
CARA data addresses: compressed map06087BCC (0x128-byte
consumed stream, exactly0x800 decoded), palette06087D10
(0x120 bytes), layer06087EA0 (six command/value pairs
2/0,5/1,6/1,7/1,12/0,40/6 and terminal0), category
cursor06087E8E, NTSC row cursor06087E66, PAL row cursor
06087E7A. Category coordinates (28,28/60/92/124);
row coordinates (80,16/40/64/88/112) or PAL
(80,32/56/80/104/128). Native uses only category indices
0/3 for item/gun. The same resource names SHOP.SCB,
SHOP.FNT, ITEM.FNT are recovered from native literals.
Actual Disc1 lengths: 12160,626,9586 bytes; font type4.
Map preflight bounds-checks the existing compression grammar
and verifies exact consumption/output extent. The original
Azel unpackGraphicsToVDP2 performs the actual decode; no
new graphics decoder or embedded disc asset.

79ccae8 stages the presentation class in generated
townScript.cpp under existing CARAVAN_BUILD_SERVICES.
Prepare reads/validates all three original assets before
touching video state. Acquire uploads original map to
VRAM6E000, SHOP.SCB to70000, CRAM C00..D1F using existing
asyncDmaCopy and dirty-page services. Native CARA060764FE
and MAIN06032DAC/06028A26 specify NBG1 and identical
four plane bases. Cycle words are exact stores (not AND):
CYCA0=3FFF7FFF, CYCB1=012F456F. PRINA=0500,
PRINB=0700, PRIR=0, all sprite priority pairs=0606,
VRAM7FFFE back-screen word8000, BKTA low bits3FFFF.
Use existing setupNBG1/initLayerMap/loadFnt/setActiveFont.
No Neptune changes. Host scoped backup of touched map,
character, palette, back word, pending register and scroll
state is taken once at acquisition, not each update. Native
register/palette backup at06076348/06076384 informed this
boundary. Font ownership is checked using linked node plus
index, and unload uses the existing by-index cleanup. On
normal retirement restore prior font, clear text, restore
video and scroll. On invalidated owner, do not copy old
video into successor state. Font identities are borrowed
addresses and indices, not ABA-proof generation tokens.
This is a staged resource adapter, not the complete shop
UI or an activated runtime task.

Verification this session:
- tests/native_shop_art_test.py compiled actual extracted
  pinned Azel VDP2.cpp map decoder with GCC C++20
  -Wall -Wextra -Werror ASan/UBSan; PASS all 12 actual
  Disc1 overlay descriptors, byte-identical decoded maps,
  palettes and cursor data, malformed literal/stream/file
  rejection. Blob hashes 27104b6ec6770e7ac7c9fcd40187e308e7efb139,
  2cd2d05dfd772795a976535d230ae2aea92c3d96.
- tests/native_shop_presentation_test.py compiled the actual
  staged resource adapter and extracted Azel decoder against
  mock VDP2, disc and font services with actual Disc1 assets.
  GCC C++20 ASan/UBSan with -fno-sanitize-recover=all PASS:
  invalid/missing preflight, original memory writes, register
  values, font switching, duplicate acquire rejection,
  rollback after simulated second font failure, idempotent
  retirement and no successor video restore. Blobs
  7011ff758e1e897ace308c9998fa89eb9d4cd0d2,
  820c9bac7d254dd02e902b702533d77e63c82a03.
  Mock font failure does not establish recovery from real
  loadFnt allocation asserts. Full Vita TU/link and actual
  font cache, graphics output and lifetime remain untested.
- Expanded native_shop_disc_test.py PASS on all twelve
  overlays with four additional code spans and absolute
  presentation service/target literals, including precise
  cycle-word stores; blob c08b31c34b3c4bc5e7807dccc77ef6dde4990934.

Next E.5B.4D.3B: recover dynamic text and icon presentation,
category highlight, cursor tasks, stock/price/quantity/Dyne
display and native scroll/text timing. Note current shared
setActiveFont clears text and character maps on change;
trace native font selection/draw order before mixing SHOP
and ITEM font content. E.5B.4D.3C: concrete typed sibling
with ScriptLease and Session, validate VM yield at authored
opcode7 continuation (pausing scheduler does not itself
stop the currently executing interpreter loop), restore
presentation before resuming script, reject concurrent menu,
and only then bind CARA06077C80. No runtime callback binding
or shop activation in this batch. Do not rebuild yet.
E.5B.4E fire glow still outstanding, main unchanged.

## E.5B.4D.3B — Dynamic shop text, icons and cursor services (staged)

2d0b443 adds a presentation-only DrawPlan and category tile
palette update. f2592f4 stages a text publisher and bindings
to the existing native menu cursor factories in generated
townScript.cpp (CARAVAN_BUILD_SERVICES). No shop callback
activation, renderer changes or live inventory writes.

Native layout recovered from CARA06076AEC..B7E (buy rows),
06076BFA..C86 (sell rows), 06076696..766E (stock),
06076770..B0 (wallet), 06076FB0..770B4 (quantity),
060770BE..77184 (description and category label).
Original text cell layout (x,y):
- Five rows, y=4+3*row; icon x11, name x13, price x34
  with six-character right-aligned price.
- Stock label 17,21, selected count 23,21 (width2).
- Dyne 28,21 (width8); quantity marker x30 and count x31
  on selected row, with unit price multiplied before display.
- Detail window 2,24,40,4; native labels Buy Item,
  Buy Gun Part, Sell Item, Sell Gun Part, Switch Sell/Buy.
- Palette12 normal,13 quantity,14 unavailable. Shared
  printVdp2StringTable maps these to context indices0/1/9.
- MAIN060353E6 resolves the original object type against
  COMMON00216E58; actual 10-entry table is identity. Existing
  getObjectIcon/displayObjectIcon implement that path.
- Native category highlight06076ECE updates four pattern
  halfwords, preserving low12 tile bits. Category origins
  x2, y2/4/6/8, normal high nibble3, selected6. Only
  category state selects highlight; selected item/gun
  categories are native indices0/3.
- Native cursor selection06076594..C6 shows category
  cursor only in state1; row cursor at state>=3. Snapshot
  hides cursor during closing/retirement as an explicit
  host owner policy. Quantity keeps the selected row.

Publisher selects font before rebuilding the entire text
layer, then uses existing drawObjectName, displayObjectIcon
and VDP2 scalar writes. MAIN06025104 confirms font switching
clears 44x32 text cells. This avoids the missing-text failure
from switching fonts mid-publication. Identical snapshots
do not clear or rewrite video. The concrete owner must
enforce exclusive text ownership; call invalidate on a
presentation reacquire. Snapshot construction itself still
has small transient allocations; do not confuse the dirty
publication gate with zero CPU work. Existing cursor tasks
are created with stable owned coordinates (NTSC/PAL row
table selected by caller); one-shot binding prohibits
reattach while child pointers might still exist. Live
lookup fences selection and retirement. The parent must
outlive these child tasks. No concrete shop owner yet.

Verification this turn:
- tests/native_shop_draw_disc_test.py actually executed on
  supplied PDS_Disc_1_contents.zip: PASS eleven code-only
  spans, shared service literals and relocated labels across
  12 overlays, MAIN font-clear sequence, identity icon
  table, names/descriptions for all 64 eligible IDs fit
  native fields (ASCII, names <=17 cells, details <=40
  cells per line and <=2 lines). Git blob
  4cb58d76b0def3942c6d82c98ccfac85629288ab.
- tests/native_shop_draw_test.cpp passed local C++20 GCC
  -Wall -Wextra -Werror ASan/UBSan -fno-sanitize-recover=all
  with locally copied relevant Navigation/quote interfaces.
  Checked buy/sell prices, quantity totals, unavailable
  palette, page/cursor states, owned count, wallet, detail,
  2x2 highlight nibble preservation and no repeat writes.
  Committed header/test hashes match executed copies:
  75424d81f36861a10dd4896241a0d2ca798ebff1 and
  365547dc47673eb61c389476bd20b3f7ee1b3944.
- Ad hoc local mock harness compiled the committed drawing
  adapter (95dc86f449e47cafe4d72dd9fe307d6f96f4d0d0)
  against copied relevant interface definitions and mock
  VDP2/font/cursor/game-state services: PASS publication,
  font-before-clear, unchanged-snapshot gating, font
  selection failure/retry, PAL coordinates, linked cursor
  selection and unlink/one-shot retirement. This does not
  test full generated Azel TU, actual font cache or hardware
  rendering; harness not yet a committed repository fixture.
- Reopened pinned VDP2.cpp/h, items.cpp/h, menuCursor.cpp/h,
  common.h, and actual disc instructions for source API
  verification. No VitaSDK build in this environment.

Remaining D.3B presentation work: native direction
buttons/page indicator sprite submission (snapshot exposes
previous/next flags but does not draw those sprites).
CARA0607660C references descriptors at06087E30/3A/44/4E/58;
native 06076430/060763A8 use source, size, control/flip,
offsets and palette addressing distinct from the ordinary
cursor helpers. Do not substitute unverified cursor
sprites or arbitrary palette values. Trace common sprite
memory ownership and emit via existing native VDP1 menu
services with general support for those command fields.
Then D.3C concrete sibling task, exact VM yield and
presentation retirement before script resume; bind
CARA06077C80 only when the complete resource, input and
owner path is ready. E.5B.4E fire glow pending. No rebuild
requested; main unchanged.

## E.5B.4D.3B/C — Native indicators and gated shop admission

70125fb completes original page/direction sprite descriptors by
reading five relocated literals in each caller overlay (CARA
06076626/34/50/5A/86). Compared actual twelve overlays; each
descriptor is identical. Page arrows use absolute SRCA20D0,
SIZE0108, one uses CTRL flip10, both use PMOD0080 and
COLR4680. Direction buttons use original first-town-file
bundle VDP1 base (dramAllocatorEnd[0] live owner) plus the
authored relative source, color04660/04670, and authored
position/size. The selector uses 04640. Submit normal sprite
commands to existing VDP1 packet service; no extra renderer.
The current host page indicator mapping uses left=previous,
right=next; compare against Saturn on hardware.

7f50c38 connects Session, Presentation, TextPublisher,
CursorBindings, Indicators and ScriptLease in a concrete
typed sibling ShopTask. Native creator is CARA06077C80;
admission only under new LAGI_CARAVAN_SHOP_ACTIVATE option
(default OFF, requires LAGI_CARAVAN_ACTIVATE). Other native
overlay entries remain unbound. Shop opens only with linked
town root/script/subscene, known overlay, valid tables,
no existing shop or main menu, and a free script pause.
Resource/lease failure rolls back before returning. Exact
opcode7 continuation is captured before dispatch and yielded
if the shop owns the script pause; scheduler pause alone
would not stop that current invocation. Scope does not
change opcode31 or other native callbacks. Entry first tick
consumes no navigation action. Update/Draw check live owner;
Draw is suppressed on a finished task even though scheduler
may still call it in that pass. Cursor children retire before
typed disposal. Restore same-town presentation and equipment
state before unpausing script. Reject successor video restore
on root/script/subscene/overlay invalidation. Shop logs
[TownShop] opened/rejected/retired. Actual target task
execution, font layout, palette, input and transaction
writes remain hardware checks.

a3eb73d forces _Z22lagiOpenNativeTownShopii into the
link graph whenever CARAVAN_BUILD_SERVICES is ON, including
activation OFF. Local GCC/nm confirms exact mangling.
This is the same compile-only gate pattern as native CARA
entry. No full Vita configure, compile or link in this
environment.

## E.5B.4E — Caravan fire glow / general compositor eligibility

ccfd659: actual user E.5B.3G log lines3291-3302,
3766-3780. During ordinary Caravan BGON111A (NBG0 off),
CCCTL0153, SPCTL1223, PRIR0003, PRINA0605, PRINB0700,
PRISA0204, PRISB0407, SFCCMD0008, CCRR0000. Existing
Camp path used CCCTL0152 with identical priority selection;
the Caravan bit0 was set despite NBG0 being disabled.
rbgLayerCompositeSupported rejected this bit; actual
[VDP2SpriteComposite] active=0 rbgRatio=0. A dormant
NBG0 color-calculation bit cannot participate in source
selection, so mask that bit ONLY for eligibility when
BGON bit0 is clear. Published registers, palette data,
shader, geometry, CC arithmetic and supported priority
policy unchanged. Existing compositor now eligible in the
captured ordinary Caravan state, subject to other runtime
resource/priority gates. Active NBG0 (BGON111B during
some cinematics) with CCEN0 still set remains rejected
rather than pretending its actual color calculation is
opaque. The recorded NBG1 per-dot mask was zero; no
unverified line-color insertion support added. No promise
of actual GPU appearance or speed before hardware.
Check Camp and other native field/battle composites for
regressions. This is not a scene or effect exception.

Verification during this turn:
- Actual supplied Disc1 archive: all five sprite descriptors
  compare identical across the 12 overlays.
- Local C++20 GCC -Wall -Wextra -Werror ASan/UBSan
  -fno-sanitize-recover=all: actual new indicator header
  (blob d05f99eab8b20720a497b3d66c4b7fd2f5350f20)
  and test (e225fc9d13fa8527156ae825315f829b0d20c32c)
  with copied relevant OverlayView/Navigation interface
  methods, actual TWN_CARA.PRG: PASS positions, page
  bounds, flip, relative texture and palettes.
- Local mock task fixture compiled actual shop task inc
  (40e6ea5cce705af4a2f84203c461bb9fd04829dc)
  and ScriptLease (58a9df7a652ffe31f0919fa26f6667ff017cf9a6)
  against mocked scheduler/session/presentation/cursors:
  PASS admission, sibling placement and pause, duplicate
  rejection, finished Draw guard, rollback, replaced
  subscene. This is NOT the actual scheduler or target
  translation unit. Committed host fixture and runner
  use real repository headers when run in full checkout.
- Local isolated C++20 sanitizer harness copied actual
  compositor eligibility/lookup bodies; PASS captured
  register state, all 256 lookup decisions unchanged by
  inactive CCEN0, 65,536 active/inactive register cases.
  Added captured-state regression to existing
  tests/vdp2_sprite_color_test.cpp; full repository
  test not executed in this container.
- Checked actual upstream API declarations from supplied
  Azel-master.zip, and inspected remote CMake changes.
  Full generated source transformation, link, PSP2CGC
  and on-device results are still unverified. No claim
  of complete shop or glow acceptance.

## E.5B.4F — Candidate target gate

Retain successful E.5B.3G Windows configuration. Pull the
branch. First configure CARAVAN_BUILD_SERVICES=ON,
CARAVAN_ACTIVATE=ON, CARAVAN_SHOP_ACTIVATE=OFF. Compile
Lagi.vpk-vpk; this is compile/link only, do not exercise
unbound shop. If successful, configure all three ON and
compile/link/install. Do not proceed to hardware if either
build fails. Verify LAGI_VDP2_SPRITE_COMPOSITE=ON and
all existing E021/E022/WORLD/battle options retained.
Collect complete build output on failure. No main merge.

Hardware acceptance covers voiced speech pacing and skip,
shopkeeper Talk, shop menu presentation and input,
purchase/sale validation and live inventory/Dyne/equipment,
cancel and repeated close/reopen, WORLD return/re-entry,
Camp/Caravan glow with dialogue UI, 30 Hz performance,
Camp morph/field/combat regressions. Use separate spare
save slot for irreversible shop trades. Forbidden Zone
status61 remains E.6 scope (unlock is expected, functioning
field not required). Do not classify this candidate as
hardware validated until user supplies the results.


## E.5B.4F — Actual hardware acceptance (2026-12-14)

The report template says c88ee5a; the tested build followed
the two configuration/header repairs e79f6ad and f419b43.
Both Stage A and Stage B configured, compiled and linked.
51 PASS, 4 FAIL, 2 N/T of 57. All ten transaction checks,
including equipment retirement and save persistence, passed.
Natural speech, subtitle pacing, shopkeeper branches,
town/script restoration and all five glow/composition
checks passed. Preserve these paths.

Remaining failures: advancing voiced dialogue crashes;
shop backing/category artwork absent; cursor alignment/
animation incorrect; Caravan misses the 30 Hz deadline.
User reports minor speech skips with audio core at 65–90%.
The additional fire placement defect concerns the ENTIRE
assembly: wood pile (pyramid in QUADS), flame and particles
float together. Do not interpret this as a flame-only
billboard defect or change individual component heights.

Evidence: user log lagi(20261214-172939).log (4359 lines),
two Vita photos 172905/172911. [TownShop] open at 3183
and 3650; retired at 3571 and 3713. Native PCM file
markers present; no crash PC in this capture. Old
nbg1Cells diagnostic reads the fixed 5800 map, so zero
does not establish the new shop map is empty. Current
shop PRIR=0, PRINA=0500, PRINB=0700, sprite priorities
0606. Normal Caravan BGON111A now admits sprite composite.

## E.5B.5A — Speech interruption correction

7eb5a37: MAIN0600CEF8–0600CF04 writes zero to m100
and mF8, then ONE to mF0 on confirm/cancel when the
existing mF4 gate permits interruption. Original
translated code erroneously stored zero in mF0.
The generated shared VM adapter corrects that exact
sequence. Raw PCM Draw stops the stream before another
disc read or PCM submission if skipped or superseded;
retirement remains scheduler-owned. Null stream guard
also added. Existing EPK input-control gate retained.
Original-disc instruction comparison and CMake
adaptation regression PASS (native_town_voice_skip_test.py,
actual supplied Disc1 and Azel sources). This does not
prove the hardware crash resolved; no crash PC supplied
and no target rebuild yet.

## E.5B.5B — Native NBG1 map/character/palette decoding

b4443d0: the old renderer assumed map 5800, CNSM0,
CAOS7 and 64 atlas tiles. Actual shop map is 6E000,
CNSM1, CAOS6, and contains 94 unique visible pattern
names (22x14 cells). SCB starts at 70000; palette
starts at C00. Capture the actual frame-matched
NBG1 UI configuration from BGON, CHCTLA, PNCN1,
PLSZ, MPOFN, MPABN1 and CRAOFA in existing sprite-color
publication. Support both auxiliary character modes
for 16x16 4bpp one-word single-page patterns; do not
claim general scrolling/zoom or other formats.
Retain legacy frontend fallback when no scene capture.
Reuse existing decoder, extend atlas to 256x320
(320 tiles), only emit visible cells, overwrite
allocated tile contents without clearing unused slots.
Atlas allocation increases by 256 KiB; no separate
shop compositor or copied shop artwork.

native_vdp2_nbg1_ui_test.py PASS with actual compressed
map decoded by extracted Azel unpackGraphicsToVDP2,
original SHOP.SCB, both auxiliary modes, all pattern
words and tested SCN values, all 94 visible patterns
and palette/address bounds. GCC C++20 ASan/UBSan.
Header/test blobs a71657b7aa041b628ade4bba21c6d4c1e226fd65,
1dbf451cf66566be2dfe29c6c1a10b3eb63db1c0.
Full target compile, atlas sampling, real GPU output
and Camp/frontend regressions remain unverified.

## E.5B.5C–E — Remaining investigation

C: distinguish category art now decoded by B from
item-type glyphs (visible next to names in photo).
The native NTSC row cursor table starts at (80,16)
with 24-pixel spacing, PAL (80,32) with same spacing.
Text starts at cell y4 with three-cell spacing.
Existing shared cursor subtracts native center 176/112.
Trace original display reset, NBG3 scroll/origin and
cursor presentation before modifying any coordinates.
No guessed positional offset. Preserve the validated
navigation, price and equipment logic.

D: source comparison shows Camp fire and separate
particle task read authored position at descriptor+8;
Caravan small/medium and shared excavation entity
also use descriptor+8. Need identify the actual
Caravan fire assembly's placements, cell origin,
transforms and authored ground-plane height, then
compare against the reference Saturn path. The log
contains CampCircleMatrix/FloorFix at 2183–2237 during
Caravan; floor-only -0.03 correction applies to
matching glow quads, not evidence that it causes the
whole assembly to float. No placement correction yet.

E: rough log comparison, filter ScenePerf records by
latest AzelVDP1 mode2/status87, excluding intervals
between TownShop opened/retired. Before glow change
014322 log: 288 samples, median render 19.410 ms,
GXM wait 7.360 ms, CPU prep 9.183 ms, tasks 2.568 ms.
After glow change 172939 log: 199 samples, medians
30.849,18.783,8.174,2.571 ms respectively. Median
polygon count 847 in both; render max 51.739 ms after.
These are sampled non-identical scenes/runs, not
controlled benchmarks; frame sub-timers may overlap.
The +11.423 ms median GXM wait is a strong lead,
not proof of which GPU pass dominates. Prioritize
existing compositor pass timing/coverage, bandwidth
and GPU synchronization; retain correct glow. Record
PCM occupancy/read latency/underruns before changing
audio architecture. No performance fix or acceptance
claim yet. Keep transaction/retirement passes intact.
No new hardware gate until remaining implementation
and target build are ready.

## E.5B.5C.1 — Native shop text-plane origin

Hardware photo 172905 shows the selected third-row text about 16
native pixels below the spinning cursor. Original CARA06077A98–B12
checks TVSTAT bit0 (clear=NTSC), selects +16 for NTSC, zero for PAL,
and calls MAIN06028914 for NBG0 (16.16) and NBG3 (integer). The
same four code spans compare identical across all twelve audited
shop overlays. NBG1 uses the reset origin. The existing host
presentation omitted these scroll writes; the general scene text
renderer also discarded the captured NBG3 integer scroll.

Publish the original origin with the existing scroll state/register
backup, use live TVSTAT for the cursor's PAL/NTSC table, capture
NBG3 scroll per frame, and reuse the existing menu row raster for
nonzero scene scroll. Retain the original zero-scroll tile path.
No row/icon coordinate nudges, navigation changes or second
renderer. Local C++20 ASan/UBSan isolated row-raster body PASS:
NTSC/PAL, fine and wrapped scroll. Actual Disc1 byte comparisons
PASS for twelve overlays. Expanded presentation mock and new
source-extraction regression are provided for repeatable testing;
full Vita build/output and cursor animation acceptance still open.
Remaining C: verify animation/other indicator state against native
behavior. D fire assembly, E compositor/PCM profiling still open.


### E.5B.5D.1 — Caravan shared fire-anchor evidence

The Disc 1 TWN_CARA.PRG entity descriptors below are recurring together in the town entity pointer lists. All four use file index 2 (CARAVMP.MCB/CGB) and identical authored X/Z coordinates (raw 16.16). The Y values are deliberately different:

| Descriptor EA | Task definition EA | X | Y | Z | Model / effect fields |
|---|---|---|---|---|---|
| 06082F08 | 06087A84 | 0002C000 | 00000000 | 00033199 | hierarchy 000C, animation 01F0, pose 01D8 |
| 06082F58 | 06087A98 | 0002C000 | 000003E3 | 00033199 | model 0058, collision descriptor 06082F38 |
| 06082F84 | 06087AC0 | 0002C000 | 00000199 | 00033199 | particle descriptor 06082BC4 |
| 06082FAC | 06087AC0 | 0002C000 | 00000000 | 00033199 | particle descriptor 06082D14 |

Verified by reading the supplied original overlay directly, including cross-references to the four descriptor addresses in the entity lists beginning near 060548DC. The supplied Azel source reads position at descriptor +8 for all three task types; the medium model and generic hierarchy draw through the shared world transform, and the small task through projected particles. Preserve the original relative Y values rather than flattening or nudging each component. The identification of the exact wood-pile mesh versus the other fire-area geometry still needs a model/transform comparison.

The Neptune Camp floor correction is not strictly overlay-scoped: the existing predicate checks scene game mode 1/2, six quads, COLR 2100, PMOD 0480/0440, zero local vertex Y and a model matrix, then applies -0.03 to world vertex Y. Thus its presence in a Caravan capture does not by itself prove the fire task is wrong, and the diagnostic scope=camp-only label is misleading. Need establish whether the corrected floor geometry is the support surface in this view and compare the original model, collision and RBG plane origins before altering the predicate or any entity translation.

No fire transform change or target validation is claimed by this trace.


### E.5B.5C.2 / D.2 — Original cursor and fire geometry cross-check

The original COMMON.DAT tables at 0020DC60 / 0020DCA0 exactly
match the shared Azel menuCursor.cpp's eight spin frames and
two category cursor descriptors. MAIN06015E36..54 matches
subtract-vblank, advance once, add two ticks and wrap at eight.
MAIN06015E94..A2 and 06015EB8..C0 confirm the category
countdown and blink threshold; palette words 07F0/0760 match.
Retain the existing shared animation service. C.1's corrected
scroll is the pending visual alignment change, not yet a
hardware-proven animation fix.

Directly decoded CARAVMP.MCB using the upstream bundle offset,
hierarchy and model record layouts. Hierarchy table offset 0xC
leads to 0x9778 (root sprite model 0xA48) and children
0x9784/0x9790 (models 0xA88/0xB58). Both children have
11 planar vertices, six quads, PMOD 0480/0440 and COLR 2100.
The medium entity model table offset 0x58 leads to 0xC28,
ten vertices and eight quads with repeated apex indices:
the two nested pyramids in the user's quad view. Its base
Y coordinates are -62/-61 in the signed 16-bit vertex
format. With <<4 promotion and authored +0x3E3 translation,
base Y is +3/+19 fixed-point LSBs, essentially zero.
The upstream Caravan rotation plane task sets m38=0 and
uses camera Y minus m38. Therefore the authored fire hierarchy,
wood base and nominal VDP2 ground agree on Y=0.

The existing hardware log at lines2183..2237 corroborates
the glow meshes' anchor (world X=180225, Z=209385 in first
record, against descriptor X=180224, Z=209305; animation/
fixed-point reconstruction can change the precise values).
Published world Y=-1 or 0, round-trip error <=1 LSB in
those records. Neptune nevertheless applies its old -0.03
Camp correction to the two glow meshes. It cannot translate
the wood or particles, and correcting it alone is not
proof of a fix for the whole floating assembly.
Next compare VDP2 floor projection against VDP1 projection
for this shared anchor. Do not add an arbitrary entity offset.

Validation: executed tests/caravan_fire_cursor_disc_test.py
against supplied PDS_Disc_1_contents.zip in the host container:
PASS original cursor tables/timing and fire hierarchy/wood-pile
ground anchor. This is a disc-format regression, not target
runtime execution. The previous complete hardware log contains
no GpuPassTiming records; the existing LAGI_GPU_PASS_TIMING
option is OFF by default. Need controlled pass timing before
assigning the increased GXM wait to a specific shader.


### E.5B.5F.1 — Exact-rate shared PCM mix optimization

The existing StreamedPCM consumer used two 64-bit signed
interpolation divisions and 64-bit phase division/remainder
per output frame. Native Disc1 town speech is 22050 Hz and
the audio worker output is 44100 Hz. Add exact 1:1 and 2:1
paths to the shared consumer, gated by rate and reachable
phase. Preserve signed difference truncation, interpolation,
saturation, end-of-available-data hold, queue read publication,
pause and generation acknowledgement. Other rates (including
Disc4 18000 Hz), or noncanonical phase after an output-rate
change, retain the existing generic path. No PCM queue size,
producer timing, resampling quality or SCSP changes.

Actual host validation (GCC C++20 -O2 -Wall -Wextra -Werror,
ASan/UBSan, no-PIE): 120000 randomized enqueue/mix iterations
against a copy of the old implementation, then 120000 against
an independent scalar deque oracle. Exact output and queued
count match, mono and planar stereo, 8/16-bit, wrapped packets,
backpressure, pause, reset, saturation and mixed output rates.
Pinned input header blob 1b160fdafdfe44c327259be44231dca5516a32a9;
tested candidate 47fd2397f92ea8b16a8ee990d948ebfd897a9ad8;
tested independent oracle 3678f74255182338717b1cd6c725d36d9122c7be.
Reproduce: g++ -std=c++20 -O2 -Wall -Wextra -Werror -Iinclude
tests/streamed_pcm_rate_test.cpp -o streamed_pcm_rate_test.
No Vita cycle measurement or underrun improvement is claimed.
Need separate queue/read/mix telemetry and controlled on-device
comparison, retaining the already validated speech pacing.


### E.5B.5E.1 — Opt-in simple additive final composite

The captured ordinary Caravan CCCTL=0153, BGON=111A and
LNCLEN disabled fit the already admitted completed-image
additive route with no NBG0 or line-color source. The general
ratio shader still contains NBG0 sampling, ratio arithmetic and
three line-color branches. Stage LAGI_RBG_SIMPLE_ADD_COMPOSITE
(default OFF), a dedicated three-sampler fragment program.
Eligibility requires existing RBG ratio compositor admission,
no diagnostic, no NBG0, no RBG line-color enable, lineMode=0
and additive CCCTL. Failed preparation retains the established
program. No scene ID, priority change, reduced color precision,
new surface or changed UI/metadata/retention policy. Preserve
float texture coordinates, selector decoding, RGB555 rounding
and VDP1 priority ties. Log shader transitions [RBG0SimpleAdd].
The opt-in object is added to the target only when enabled.

Executed tests/rbg_simple_add_oracle.py in host container:
PASS symbolic source selection for all sprite/RBG priorities,
presence/operation combinations and all RGB555 channel pairs.
This verifies the reduced mathematical case, not PSP2CGC
compilation, USSE code or actual pixels. Use the existing
LAGI_GPU_PASS_TIMING=ON for sparse serialized comparison with
the opt-in OFF and ON; the historical log has no pass split.
No speedup or hardware acceptance claimed. Do not replace
the generic program until the target build and visual/perf
A/B pass.


### E.5B.5D.3–D.4 — Preserve shadow clearance; paired ground-projection trace

User clarified the validated -0.03 glow translation is needed
to keep Edge's shadow visible. Keep it exactly as-is. Do not
lower the wood, flame or particles to match it. Saturn VDP1
has command ordering rather than a conventional Z-buffer;
a future bias must preserve authored coverage/order and be
tested against the shadow, not just applied to every coplanar
polygon. Do not claim a depth-bias fix for VDP1/VDP2 alignment.

Source trace (supplied Azel-master.zip): PDS.cpp
initVDP1Projection uses live VDP1 clipping width, fixed-point
trig and one of three projection modes, then stores m18/m1C.
getVdp1ProjectionParams exports the integer pixel scales.
Camp campVdp2Plane.cpp and Caravan twn_cara.cpp both consume
those native scales for beginRotationPass and the rotation
table. Neptune azelProjectionScales currently reconstructs
the scales from full FOV, fixed 352x224 and mode zero; this
is a measurable boundary difference, not proof that it is
the cause of the floating assembly. Preserve existing wide
X compensation (RBG applies its inverse).

Add opt-in LAGI_GROUND_PROJECTION_TRACE (default OFF). Stage
the exact integer projection parameters after scene sync and
consume once with the existing immutable native frame. The
current glow-model signature selects a diagnostic reference
only. Compare unmodified world anchor under render vs native
scales and the -0.03 baseline using the same view, logical
352x224 viewport and inverse-wide RBG dot. Report unwrapped
parameter-A source map coordinate through the existing exact
fixed coefficient decoder. Invalid/absent coefficient or
B-selected pixels do not report a valid ground reference;
window visibility and actual specialized GPU sampling are
not claimed by this raw reference. Existing scene draw,
transforms, RBG state, depth and shadow clearance unchanged.
First eight distinct eligible publications then one per 60,
maximum 64 samples per process, no GPU readback/extra pass.
Logs [GroundProjection] and [GroundReference] include frame
identity and all three reference cases. Native Camp/Caravan
ground scale is 16 times the X/Z coordinate promotion of
16 (=256 map units/world unit); compare raw coordinates
against the authored scale offline, with raster quantization
and map wrap accounted for. No new per-scene offset.

Actual host check: GCC C++20 -O2 -Wall -Wextra -Werror
UBSan PASS tests/ground_projection_audit_test.cpp, centered
and translated camera, inverse-wide X, lowered reference,
map transform, behind/outside and invalid input. ASan could
not reserve its shadow region in this environment; no ASan
pass claimed. Tested blobs:
df4198256d2a466526948419bdd48115e25d0c49 (header),
c769a4f0fa537b719f2d949bf5486cd94886df90 (test).
Full generated TU/Vita build and hardware sampling not run.

Next: collect the paired logs in Camp and Caravan, compare
native/Neptune projection and RBG map coordinates with the
original anchor before changing shared projection. Separately
trace actual shadow/glow command ordering and depth state;
evaluate constant raster depth bias as an isolated opt-in
candidate only once coverage/order has been established.
Retire the world-space correction only after a controlled
hardware comparison preserves both shadow and ground effect.

### E.5B.5E.1 — Restore Caravan Edge scripted-animation mode

The fb223b2 core failed in getAnimation(0x7B78): COMMON3.MCB[0x7B78] = 0xFF12FF03. Rechecked original TWN_CARA.PRG: Edge descriptor 06077EBC, NPC index 0, default table 06087AF8 has only nine four-byte entries before unrelated data. Index 15 reads 06087B34 = 06087B78 (not an animation entry). The dialogue at 06060458 explicitly calls 06075B30 before PCM 0606140C and later Edge animation 10 / 15 at 060604C4 / 060604E4. Native 06075B30 calls getNpcDataByIndex(0), stores 06087420 at NPC+30 and ORs NPC+C with 1; 06075B48 stores 06087AF8 and ANDs NPC+C with FE. The scripted table entry 15 is file selector 1 / offset 008C, not 7B78. Neither callback was registered in the upstream CARA constructor or the shared adapter. Bind both original callbacks; preserve the shared setup/queue functions and script sequence, no suppression of animation 15 or audio changes. The original native bytes and tables were inspected directly from the supplied disc archive. Generated C++ and hardware are not yet validated; check the script reaches these registered callbacks and restores the walking table on exit. General bundle bounds hardening remains separate.

### E.5B.5E.2 — Checked town animation admission

Validate the overlay entry, live town resource allocation and exact animation parser reads before the shared immediate/queued NPC script callbacks mutate state. Use the existing dramAllocatorEnd size/refcount rather than guessing allocation size; validate nested headers and positive signed track lengths. Preserve native animation zero and valid callback behavior. Reject missing allocation evidence and malformed offsets with [TownNpcAnimation], -1, and no animation/queue mutation. This hardens the shared script admission, not every possible getAnimation caller; runtime queue consumption and non-town callers still need a separate ownership audit. GCC C++20 O2 Wall Wextra Werror UBSan passed synthetic truncation/overflow cases and all 113 COMMON3 animation entries 0x5C..0x21C, rejecting the actual 0x7B78 crash offset. No generated Vita build or hardware pass claimed. Header blob 7b55080f3c276d4001af49240a5223ac2302f295; test blob f182b5b135c8091d27f3eee197872c938f14db3d.

### E.5B.5E.3 — Restore native backing scroll, not a text offset

Correction to the earlier D.4 NTSC trace: CARA06077A7C is BT/S (8D03); ED01 in its delay slot executes regardless of condition, setting R13=1. 06077AFC 2AD0 writes R13 to the scroll-layer selector 0605036C, then MAIN06028914 receives Y=16<<16. The selected plane is NBG1, not NBG0. 06077B06..B10 selects NBG3 and receives Y=16. PAL chooses zero. The original decoded map has the list opening at row 2 (Y32); the NTSC row cursor starts at Y16. Subtracting the same native 16 from the backing, while retaining text and row cursor coordinates, aligns the list. The category cursor receives its native scroll pair via the shared menuCursor task. Restore both pending and software scroll on release as before. Neptune now captures NBG1's four map bases and integer SCXN1/SCYN1 from the same register snapshot, wraps in the four-plane 1024-pixel address space and clips partial edge tiles. Keep current atlas route/material handling, no new passes. Capacity 345 visible tiles (352 slots in 256x352 atlas); +32KiB atlas vs previous 320 height. Legacy zero-scroll and tile-aligned geometry unchanged except atlas normalization. Host GCC C++20 O2 Wall Wextra Werror UBSan passed all 1024 origins on both axes and plane boundaries; blobs 1bafa2eeb53de0a38f27b7c8399e31bc085fbed0, 7f33352f8994f688ce3bc6405a4e465d2c26030d. Actual GPU alignment/build still pending.

### E.5B.5D.5–6 — Native ground-plane alignment / depth bias candidate

Both native RBG tasks explicitly use world Y=0 (Azel campVdp2Plane.cpp Update m34=0; twn_cara.cpp Update m38=0). Original CARA descriptor 06082F58 has Y=0x3E3; model 0x58 resolves to 0xC28 with wood-pile base vertices -62/-61 in 12.4 units, giving 3/19 16.16 LSBs above zero. Native ground projection hardware samples show very small Neptune/native projection differences; existing -0.03 glow-only correction puts Caravan substantially below authored ground, whereas Camp starts at +994/65536. No wood, flame, particle or camera translation introduced. Preserve baseline with option OFF. ON aligns the existing recognized near-horizontal/near-zero ground effects to the verified ground plane using -originY; no scene/object polygon numbers added. Apply constant positive GXM depth bias factor=0 units=8 on only those native ordered runs in FULL, separating run state and restoring both faces even on early return. This is an A/B candidate, not a validated replacement: actual GXM bias strength and shadow overlap require hardware. Diagnostics keep current geometry but don't apply bias outside FULL. Host policy test (GCC C++20 O2 Wall Wextra Werror UBSan) passed known Camp/Caravan origins and rejection/baseline cases; exact test blobs ebcd123be1773f56b82592fcffb14e7f49443a59, 41a78ff7430144c23b581513a4e43b927e6685af. Full Vita build not run.

### P1.4A — Dedicated additive compositor register validation

Keep LAGI_RBG_SIMPLE_ADD_COMPOSITE default OFF. Factor its unchanged extra register gate into rbgSimpleAddRegisterSubset; existing rbgLayerCompositeSupported, diagnostic/line mode exclusion, successful patcher creation, and generic fallback remain mandatory. fb223b2 hardware log captures Camp CCCTL=0152 SPCTL=1223 BGON=001A LNCLEN=0002 and Caravan CCCTL=0153 SPCTL=1223 BGON=111A; both can use the no-NBG0/no-RBG-line route, while Camp's active NBG0 state BGON=0019 cannot. The actual lookup selects additive op 3 or opaque op 1 (or absent 0) with CCCTL bit 8 set. Compare generic and specialized shader winner/second-source logic; equal priority remains VDP1, and RGB555 saturates rather than alpha blends. Host GCC C++20 O2 Wall Wextra Werror UBSan tested the extracted production decision and admission functions with a minimal state fixture, including 67,108,864 metadata decisions; repository test includes the complete production header (blob 58b4be44d882d8851fcf4b3dc05fb8678f8e3296). Test fixture uses compatible NBG priorities where the log omits PRINA/PRINB. No PSP2CGC or GPU validation yet. Compare FULL OFF/ON using same save and camera; require [RBG0SimpleAdd] active=1 before claiming specialized timing. Existing [GpuPassTiming] measures serialized passes, not ordinary cadence; turn timing OFF for actual FPS. Preserve all original VDP2 UI, line and ratio routes.


### Standard hardware-validation handoff

Use the repository-wide [Hardware validation protocol](HARDWARE_VALIDATION_PROTOCOL.md) for this and subsequent checkpoints. Supply a standalone interactive HTML audit at every hardware gate; record explicit PASS/FAIL/N/T/PENDING results, build identity, per-check observations, evidence and copyable/exportable text. E.5B.6 uses 24 checks and separates serialized compositor A/B timing from uninstrumented FPS acceptance. This documentation-only update does not change the candidate code or imply hardware validation.


### E.5B.6 — PS Vita hardware receipt, 2026-12-15 (526ee17)

User audit: 22 PASS, 2 FAIL, 0 N/T, 0 PENDING out of 24. Build/install metadata left Pending; actual tested HEAD reported 526ee17. Runtime execution and receipt establish successful on-device use, not a separate recorded build-gate result. Evidence: lagi(20261216-005846).log (13065 text lines; timestamp in filename UTC). No crash reported.

- Baseline 3/3 PASS: startup/save, Camp geometry/lighting, morph.
- Ground 7/9 PASS: Camp fire and glow; Caravan wood, flames, particles and glow; camera rotation. FAIL: Edge shadow over glow in both Camp and Caravan. Keep the validated plane alignment; the factor=0, units=8 depth-bias candidate is not accepted as a shadow solution. Log lines 2824–2833 confirm Caravan authored Y=-1/65536 corrected to zero and bias submitted on nine visible quads; eight bounded bias messages all report scene mode 2 (Camp and Caravan share mode 2). They do not prove which shadow fragments survive. All 469 Publish trace messages report shadowPolys=0 and edgePolys=0: those legacy counters cannot identify the current native shadow submission. Trace actual native submitted shadow material/coverage, command order, depth compare/write and completed VDP1 pixel metadata before choosing a correction; do not return to translating the glow or change arbitrary scene geometry.
- Shop/dialogue 8/8 PASS: artwork/text, stock/currency, description, both cursor types, transactions, normal and rapid dialogue, walking/animations. No [TownNpcAnimation] rejection in this log. NativeNBG1UI line 4446 confirms map 6E000, scroll=0,16. Retain the shared fixes.
- Performance 4/4 PASS as reported, but notes explicitly report intermittent night Caravan drops near large foreground flames, especially with objects behind them. Camp and Caravan normally reach 30 FPS; sustained worst-case acceptance remains open. The attached log contains 207 [GpuPassTiming] serialized samples, so this evidence is not an uninstrumented cadence run. No matched OFF/ON comparison supplied in this receipt.

Recomputed timings from this complete log (microseconds converted to milliseconds). Group mode=2 by last SceneComposite BGON and RBG0SimpleAdd active=1; BGON 001A Camp, 111A Caravan. This is observational, not a matched camera benchmark. Serialized GPU waits (median/max): Camp n=52 RBG 8.463/8.753, world 3.118/3.826, final 5.905/10.132; Caravan n=155 RBG 8.441/8.782, world 4.048/6.217, final 5.924/9.911. Nonserialized ScenePerf samples with sprite composite active: Camp n=103 median render 22.272, Caravan n=160 median render 23.698, max Caravan 33.101 (line 4953; tasks 4.049 additional measured ms, not necessarily serial with all render work). Previous fb223b2 generic Caravan serialized medians reported 8.39/2.19/15.78 ms; the new final pass is about 9.86 ms lower in the unmatched samples. This is strong directional evidence, not a controlled speedup measurement. RBG0SimpleAdd active=1 for 001A/111A (lines 380,733), falls back for 0019 (653,910). Keep specialized path opt-in pending matched and regression tests.

Flame stress: line 3504 logs two world-tagged sprites, aggregate bbox 318034 pixels (~61% of 960x544 surface, not unique covered pixels), render 26.285 ms; line 4252 records world wait 6.217 ms, final wait 9.105 ms. Largest coverage is not identical to slowest frame. RBG wait is relatively flat; larger world/final variation, CPU prep, and instrumentation all need to be separated before attributing remaining drops solely to alpha overdraw. Inspect world-tagged sprite coverage, clipped bounds, native blend/depth state and shader/texture sampling; no extra passes, resolution reduction, or visual changes as a shortcut. Profile the same stress view with specialized shader ON/OFF and timing ON, then measure actual cadence with timing/trace OFF.

Gate: partial acceptance, not E.5B.6 complete. Next atomic checkpoints: (1) trace true native shadow submission and correct coverage/order while retaining plane alignment; (2) targeted shared sprite/overdraw performance investigation with frame-matched evidence; (3) issue interactive HTML revalidation including Camp/Caravan shadow, near-camera fire stress, previous passing shop/dialogue and baseline regressions; (4) accept only when the remaining visual issues and intended 30 FPS cadence are verified. No runtime code changes in this receipt.

### E.5B.6C.1 — Native town shadow provenance

Reopened upstream town/townEdge.cpp and the generated shared draw adapter. Normal draw submits the shadow inside the actor transform before its hierarchy when mF bit 7 is clear. Root-motion mode uses the same native resource after the hierarchy and only when root Y<=0x2000; transformed mode does not draw a shadow. Both native calls now use one explicit bridge wrapper which forwards to the existing record_submission with a per-call shadow role and authored table offset; the default normal/billboard/animated submissions retain no role. No scene guessing, pending scope, geometry, ordering, or state change. The role is stored on the immutable RenderSubmission rather than inferred from physical mesh range counters. Disc 1 TWN_CARA walking table 06087AF8 and scripted table 06087420 both start 0001 0050; COMMON3.MCB[0050] -> model 2498, vertices at 24C8, four corners (+/-64,0,+/-64), one quad indices 0,2,3,1, lighting control 2500, CTRL 0002, PMOD 050C (mesh), COLR 093C, SRCA 082C, SIZE 0420 (before native relocation). This confirms the authored model is flat at local Y=0, not that its transformed world plane or effective raster coverage is identical to the glow. Preserve the validated ground-plane candidate and existing bias until actual native draw/coverage evidence. Full generated Vita compile and hardware not run.

### E.5B.6C.2 — Frame-matched native shadow overlap trace

Opt-in LAGI_NATIVE_SHADOW_TRACE=ON with LAGI_GPU_PASS_TIMING=ON and LAGI_GROUND_EFFECT_DEPTH_BIAS=ON. Map producer-proven shadow roles through current exact scene submission ranges and inspect actual ordered draw runs, not cached frame-local indices. [NativeShadowSource] reports authored offset and world translation; [NativeShadowDraw] records actual replay ordinal, PMOD/COLR/SRCA, compare/write, mesh/blend and bias plus conservative projected bounds and unbiassed depth; [NativeShadowAudit] reports per-frame counts and overlapping pairs. For at most 12 points on the same sampled publication, [NativeShadowPixel] reads completed VDP1 RGB/selector and resolves priority/operation after the existing timed GXM world-pass drain. No extra scene/pass/wait; CPU audit overhead is excluded from the final pass timing start but may affect whole-frame CPU cost. Bounds are not fragment ownership, and near-plane crossings are omitted from overlap probes. Keep FULL and the aligned glow; no bias/order change. Host GCC C++20 -O2 -Wall -Wextra -Werror UBSan passed projection/clipping/overlap test, tested exact header/test blobs 304768a8c17fd24e0cdd4e0578967b63e67db172 and ba45e98a7f1c3d95b6c7f0cb0f9683423fb8ce66. Full Vita compile and GPU receipt pending.

### P1.4B.1 — Frame-matched world-sprite stress audit

Opt-in LAGI_WORLD_SPRITE_TRACE=ON with LAGI_GPU_PASS_TIMING=ON. On the same sparse FULL timing publications, compute the clipped geometric area of the actual two submitted projected textured triangles (native indices 0,1,2 / 0,2,3), after any native quad expansion. Report individual PMOD/CTRL/COLR/SRCA/SIZE, texture dimensions, half/mesh/shaded/point flags, real depth-write policy, endpoint view Z, draw result, bbox and clipped triangle area in [WorldSpriteDraw] (up to 16 detailed draws per sample). [WorldSpriteTiming] records totals, half/mesh coverage and RBG/world/final wait on the same publication. This measures pre-depth/pre-transparency area, not unique pixels, actual shader invocations or a separate sprite-only GPU time. Existing geometry, texture filtering, programs, blend, depth and submission order unchanged. Host GCC C++20 -O2 -Wall -Wextra -Werror UBSan passed full, oversized, half-clipped, outside, degenerate and diamond coverage cases; exact tested blobs a4b246c8b1013eb3532b693218b8a5a5d2b9c6dc and dcd95f889ef03f0bf5db206ab820390fc7001fce. No extra GPU pass/wait; diagnostic CPU work only on sparse timed frames. Need actual matched low/high coverage samples before optimizing; the plain point-sampled texture shader is already one fetch plus transparent-texel discard, and the shader's fixed-function blend variant is chosen from PMOD. Do not assume large flames use half transparency before recording it. Full Vita compile/hardware pending.

### E.5B.6C / P1.4B.1 — PS Vita receipt, 2026-12-16 (23d4937)

User audit 28 PASS, 4 FAIL, no N/T or PENDING. Build/install field not recorded; execution on device confirmed. Complete log lagi(20261216-144101).log and video Lagi - Lagi(20261216-144107).mp4. Both glow and whole fire assembly placements are accepted. Shadow visible off glow, absent on glow in both scenes. Shop alignment, cursors, transactions, rapid dialogue, speech and locomotion accepted. Camp day/night and normal Caravan 30 Hz accepted in timing-OFF test; large flame and flame-with-objects Caravan holds fail.

All 85 sampled [NativeShadowSource] records report authored worldY=-86 (33) or -87 (52) in 16.16 units. [NativeShadowDraw] at publication 517 records shadow Y=-0.0013125..-0.0013120, PMOD 050C, ordinal 0, depth compare LEQUAL, write=1, mesh=1, bias=0. Ground runs later at ordinal 286..297, aligned Y approximately zero, depth write=1 and bias=1. Overlap probes are conservative bounds-only and cannot uniquely attribute surviving fragments; no claim that their classification alone proves the failure stage. Preserve fire and glow placement. A render-only positive ground-relative lift is an opt-in candidate to address the observed plane separation; hardware still needed.

Coverage audit does not establish a flame-only bottleneck. Unmatched diagnostic medians for Caravan over 100K geometric sprite pixels: RBG wait 8.50 ms, world 2.79 ms, final 5.85 ms, geometry submit 3.22 ms (n=20). Complex surroundings can be slower than larger flames. RBG wait near 8.5 ms across holds. [NativeVdp1CommandOrder] in one Camp sample reports 395 visible quads, 314 runs, 309 texture transitions; current program/texture/depth/cull/write state is already tracked and coalescing is limited by actual native order/material transitions. No justification for reordering world commands or reducing flame quality.

### E.5B.6D.1–2 — Ground-relative native shadow candidate

Commits b92e839 and 764cb8c. New LAGI_NATIVE_SHADOW_PLANE_ALIGN default OFF, requires the existing ground-alignment flag to take effect. Admit only producer-tagged native flat one-quad mesh with centered native town projection, near-horizontal basis (within 2 fixed LSB), origin in [-128,0] fixed units. Correct a render-only copy to +64/65536 world Y (observed shift +150/+151 LSB); no change to Azel actor/task state, native order, glow placement, mesh shader, blend, depth compare or writes. Shared dynamic classification also excludes these candidates from resident source-matrix geometry and static-prefix retention. Elevated or tilted geometry and non-proven materials remain unmodified. This is a small candidate lift, not an asserted Saturn ground-height correction. [NativeShadowPlane] reports authored and render Y; [NativeShadowDraw] remains the actual transformed bounds receipt. Host GCC C++20 -O2 -Wall -Wextra -Werror UBSan PASS with exact committed header/test blobs 5a139129cf91f68d7872439cb5913530dd6453fd and b518772a04d0a8cb46139f95af33a731881d1d09. Full Vita compile and mesh occlusion/overlap not yet validated.

### P1.4B.2A — Ordered range membership index

Commit 7880869. LAGI_NATIVE_ORDERED_RANGE_INDEX default OFF. The existing ordered subdivision loop scans every mesh/half-transparent physical range for every visible polygon; Azel replay indices are not monotonic. Replace only membership lookup with a rebuilt byte index of current physical slots. Preserve the exact predicate, legacy shadow range, PMOD blend authority, index layout, run boundaries, raster policy, draw ordering and all fallback routes. Clip ranges without addition overflow, tolerate overlapping/out-of-order ranges; no persistent cache invalidation dependency. Cost O(P+sum clipped ranges) instead of O(visible*range count); impact may be small with few ranges. Host GCC C++20 -O2 -Wall -Wextra -Werror UBSan PASS, 2000 seeded randomized cases plus empty/overlapping/overflow cases. Exact blobs 817ab3531aea1d708682bca75e348f79168ed426 and aaeeba5d98bfd34f68dc45d4185a073cfd9488fe. No measured Vita improvement yet.

### Next hardware gate — E.5B.6D / P1.4B.2A

Keep FULL and LAGI_GROUND_EFFECT_DEPTH_BIAS=ON, LAGI_RBG_SIMPLE_ADD_COMPOSITE=ON. Compare diagnostic A (both new options OFF), B (shadow ON, index OFF), C (both ON), keeping camera/save/clock/timing/trace flags fixed. Prior 23d4937 is useful but not a matched baseline. Then D (both ON, timing and traces OFF) for cadence. [NativeTownCandidates] identifies configuration; [NativeShadowPlane] confirms admission; [NativeShadowDraw]/[NativeShadowAudit]/[NativeShadowPixel] confirm actual world data; [WorldSpriteTiming], [GpuPassTiming], [ScenePerf], [NativeVdp1CommandOrder], [RBG0SimpleAdd] for performance evidence. Require shadow over and off glow, no floating or x-ray effect, same authored mesh, no fire placement regression; confirm camera rotation, walking/dialogue, other geometry and previous regressions. Compare low coverage, large flame and flames with other objects in the same views. Preserve complete logs. Do not claim 30 FPS or performance win until uninstrumented device results arrive.

Further run batching, translucent fragment optimization and RBG resolve changes are deliberately deferred until this independently controlled receipt. The existing draw loop already tracks most state; specialized additive final compositor is not the same pass as the ~8.5 ms RBG resolve. The existing decoded-page/row shaders share vdp2_rbg0_f.cg, so inspect actual runtime route and measured resolve before altering precision, texture coordinates or sampling. No further shader edits in this gate.

### E.5B.6D / P1.4B.2A — corrected hardware receipt (2026-12-16)

PS Vita, FULL 960x544, reported maximum clocks/500 MHz CPU, HEAD
`42f4495`. The first receipt was from a mismatched executable (serialized
timing and shadow/world sprite traces still active, no candidate marker).
The clean-first retry removed configure-generated Azel sources; rerunning
CMake with the existing cache restored them. Do not use --clean-first
without regenerating the Azel sources afterwards.

Corrected runtime `lagi(20261216-213210).log`, line 5:
`[NativeTownCandidates] shadowPlane=1 groundAlign=1 orderedRangeIndex=1 gpuTiming=0 shadowTrace=0 spriteTrace=0`.
Line 361: `[NativeShadowPlane] offset=0050 authoredY=-86 renderY=64 scene=2`.
The owner explicitly confirms Caravan shadows also pass. Retain the
alignment, residency exclusion and ordered membership candidates. Camp
night 30 FPS; Caravan distant/low flame coverage and flame with other
geometry 20 FPS; close flame/open sky 30 FPS. Four Caravan checklist
items were initially pending; the owner confirms shadow resolution, not
a new complete regression sweep. No independent A/B speedup established.

### P1.4B.2B.1 — point-light / ordered submission audit

Unserialized ScenePerf samples from the corrected log (microseconds):

| Line | Polys | Primary tests | Reuses | Light | gourIndex | Submit | Render | Tasks | Sprite bbox pixels |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2162 | 1498 | 4636 | 2164 | 8261 | 6157 | 6216 | 32557 | 4175 | 17935 |
| 2321 | 1479 | 2068 | 1069 | 3811 | 3489 | 3540 | 25544 | 4050 | 279400 |
| 2425 | 1489 | 1060 | 558 | 2098 | 1945 | 1998 | 23626 | 4083 | 397246 |
| 2752 | 1485 | 4316 | 2107 | 7781 | 5619 | 5666 | 32678 | 4161 | 340454 |

Visibility is prepared before lighting. The primary corner evaluator currently
uses a 4096-entry shared direct-mapped frame-stamped table keyed by light slot
and exact float position bits. Its low-bit-only hash does not avalanche fixed
point-derived coordinates. Frame stamps discard even unchanged view/point/
basis inputs. Primary evaluation consumes world position, all five point
parameter words, all twelve view words and nine basis words; the color is
copied after evaluating the vector and is not an acceptance input. Normals,
base color, directional light, falloff and final RGB555 accumulation must
remain per corner. A bounded independent primary cache may retain vector
and acceptance only with exact input equality; transient sources keep their
existing frame cache. No camera-invariant approximation is admissible.

The ordered subdivision path already uses immutable resident indices when
eligible and coalesces contiguous equivalent runs, tracks GXM cull/depth/
write/program/texture states, and tracks both resident vertex stream binds.
The current gourIndex interval begins at tPayload, before subdivision
payload preparation, and ends after GXM draw submission; it includes
payload, run construction, setup and draw, not pure index generation.
Do not infer an additional 6 ms index-building cost or reorder translucent
commands. Separate low-overhead run preparation/draw measurements before
attempting further run or resident fallback changes. Keep FULL resolution,
all existing material semantics, exact lighting and one next hardware session.

### P1.4B.2B.2–4 — single-build performance candidates

- `9b9badb`: `LAGI_NATIVE_PRIMARY_CORNER_CACHE` (default OFF).
  An independent 8192-entry, two-way table folds upper float bits into the
  index. On first use of a light-state slot each frame, compare all 26
  original signed fixed-point words (five parameters, twelve view words,
  nine model-basis words); assign a new generation on any difference.
  World position bits and generation must match. Retain only acceptance
  and the signed rotated vector; copy the current native color on every
  accepted lookup. Normal, base color, depth falloff, transient lights and
  final RGB555 are unchanged. Moving view/point/basis safely invalidates
  retention; collisions cause misses only. This does not promise a
  cross-frame hit when the camera or light changes.
- `c1cd55e`: `LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE` (default OFF).
  The existing visibility rule rejects a quad if any corner has
  clipW <= 0.00001; stop evaluating it at the first such corner. Keep the
  old shared-outcode test otherwise, including its NaN comparison behavior.
  Native ordered submission bypasses unused fallback texture-bucket setup.
  Skip the nine-vertex write loop only if neither XYZ nor shade changed and
  no split-primary-to-legacy repack is required. Diagnostic payload reads
  and revision/validity bookkeeping remain.
- `d61e5c9`: with the same subdivision flag, skip fallback restoration
  walks only when no visible canonical slot has deferred XYZ or retained
  pending UV in the current transaction. The flag is conservative once
  set. The original restoration walk, periodic forced fallback, residency
  proofs, native run sequence, blend and depth states are retained.
  `[NativeOrderedPerf]` samples town FULL runs every 60 submissions:
  publication, visible quads, run/texture counts, payload, plan, setup,
  CPU draw and resident/fallback/stream-change counts. No added GPU finish.
  `[NativePrimaryCornerCache]` samples primary lookups, hits, retained hits
  and misses independently. These samples are not synchronized GPU timings.
  Existing `gourIndex` is preserved for backward-compatible log comparison.

Host test: `tests/native_primary_corner_cache_test.cpp` built with GCC
C++20 -O2 -Wall -Wextra -Werror -fsanitize=undefined
-fno-sanitize-recover=all; PASS. All five local inputs match remote Git
blob hashes. 40,000 seeded corner queries plus state-key mutation, current
color, slot isolation and retained-hit checks match the uncached evaluator.
No VitaSDK available in this environment; integration build and device
performance remain unverified. Subdivision changes were source-audited,
not hardware-tested.

Next gate: one existing-cache configure/build/install, no --clean-first,
FULL 960x544 and prior maximum clocks for comparability, existing accepted
ground/shadow/range and RBG flags ON. Enable both new flags:
`-DLAGI_NATIVE_PRIMARY_CORNER_CACHE=ON -DLAGI_NATIVE_SUBDIV_PREP_OPTIMIZE=ON`.
GPU pass timing, native shadow, world sprite and ground projection traces OFF.
Verify both startup receipts, including
`[NativeTownPerfCandidates] primaryCache=1 subdivPrep=1`.
Test Caravan distant/low coverage, open-sky flame, flame + tents, rotation,
Camp night, field/battle lighting and morph regressions. Capture matched
20–30 second stationary holds and moving views, complete fresh log and video.
No separate A/B builds required. Accept sustained 30 FPS, no lighting or
visibility regression. If still slow, use the new CPU phase evidence to
decide whether to attack draw fragmentation, remaining primary evaluation,
or fixed RBG cost; do not reduce flame quality or reorder commands.

### P1.4B.2B.1–4 receipt — e7c17b9 (2026-12-16)

21 PASS / 4 FAIL / 1 N/T. FULL, reported 500 MHz CPU/max clocks.
Both configuration receipts present in `lagi(20261216-230632).log`;
no serialized GpuPassTiming entries. Camp day/night, all shadows,
fire assembly, point-light appearance, world travel, morph, shop and
field regression passed. Normal combat N/T. Caravan wide and complex
background holds 20 FPS; open-sky flame 30; movement 20–30.
88 primary-cache samples: 215668 tests, 134277 hits, 81391 misses,
**zero retained hits**. Do not equate same-frame hit rate with lower
CPU time; the persistent candidate did not pass the performance gate.
116 NativeOrderedPerf records: run planning is not the dominant cost.
Keep the old candidate reproducible, disabled for the next run.

### P1.4B.2B.5A–E / P1.4B.3A–B — next candidates

- `8b522dd`, 5A: `LAGI_NATIVE_FRAME_CORNER_CACHE` default OFF.
  Direct-mapped 8192 entries with improved hash, 32-bit frame/slot stamp,
  exact position bits, complete within-frame result and lazy prepared
  basis. No cross-frame 26-word comparisons or second-way lookup. Reset
  stamps on wrap; the light slot is immutable within one traversal.
  Enable frame cache and disable the old persistent flag.
- `a2afb79`, 5C/D: `LAGI_NATIVE_POINT_RANGE_REJECT` and
  `LAGI_NATIVE_POINT_IDENTITY_EVAL` default OFF. Only contiguous
  same-light spans of >=16 polygons whose first corner fails the
  existing broad phase get a world bounds walk. Transform the extrema
  in the same double accumulation order and apply the same signed
  rounding/clamping as the old evaluator. Reject only if the minimum
  possible distance fails its existing bound. Nonfinite bounds reject
  nothing. No change to directional/ambient/falloff, other light sources,
  original visibility or final RGB555. Count skipped corner evaluations.
  Identity specialization removes the temporary identity 3x4 and its
  redundant matrix-vector MAC while preserving the exact distance,
  sqrt, signed division, narrowing and prepared model-basis rotation.
  Identity candidate requires the frame-local cache.
- 5B/E, `4f1bed7`: sample adjacent light-state slots every 120 lighting
  traversals: point position, radius, view rotation/translation and
  model-basis changes; report common view count. Slot equality is not
  object identity. Sharing a view matrix alone does not establish
  shared world positions across different slots. Do not add another
  cross-slot vertex cache without evidence; 5E remains an investigation.
- 3A: RBG0 already resolves at 352x224 into a point-sampled surface,
  independent of FULL 960x544 final presentation. Decoded pages,
  palette LUT, scanline coefficients and one RPMD2 draw are already
  present. No need to reduce resolution, approximate coordinates,
  change shader precision or redo those optimizations. Previous
  serialized RBG wait near 8.5ms is a diagnostic wait, not an exclusive
  cost under the asynchronous schedule. In the corrected e7c17b9 log,
  34 of 59 ScenePerf records with 1400–1600 model polygons, RBG enabled
  and uiOnly=0 have rbgRawBytes=0. This proves opportunities for no
  upload, NOT identical rotation state or a resolved-surface cache hit.
- 3B, `2a4702d` and `4f1bed7`:
  `LAGI_NATIVE_RBG_RESOLVE_REUSE` default OFF. Only decoded RPMD2
  scanline coefficients, zero effective RBG layer offset, no serialized
  timing and an already retired successful native resolve qualify.
  Compare the complete RbgGpuState byte representation, all 129
  published raw block generations, zero uploaded bytes and captured
  offset. Padding differences can only reduce hits. Stage only after
  successful RBG submission/end and actual rows shader binding;
  publish certificate only after the existing final GXM finish with
  successful end. Invalidate before frontend/disabled/miss/new target
  teardown. Nonzero offsets and per-dot/other modes use live fallback.
  No new wait, shader changes, resolution change or frame interpolation.
  The old resolved target is reused, not a previous complete frame.
  Sample hits/misses every 120 eligible frames.

Host verification at this checkpoint: copied all six headers and three
test sources and verified Git blob hashes against the branch tree.
GCC C++20 -O2 -Wall -Wextra -Werror -fsanitize=undefined
-fno-sanitize-recover=all:
- frame-local cache: 40000 queries each, identity specialization OFF/ON,
  exact evaluator comparisons PASS;
- identity/bounds: 240000 corner comparisons over 30000 seeded boxes,
  22578 conservative box rejects, all checked corners rejected by
  reference when admitted, PASS;
- RBG certificate: exact state/generation/offset changes, pending,
  successful retirement, failed retirement, invalidation PASS.
These are CPU helper tests, not a Vita integration build or GPU image proof.
No VitaSDK in this environment. Potential benefits and cost of bounds
walks, state churn, exact RBG reuse hit rate remain hardware questions.

Next one-run build: prior accepted flags ON, prior persistent primary cache
OFF; frame corner cache, identity eval, range rejection, subdivision prep
and native RBG resolve reuse ON. Keep FULL, same clock settings and save,
all four expensive traces/timing OFF. Do not use --clean-first.
Check configuration receipts, stationary and moving Caravan holds, RBG
camera rotation/sky/ground/transition/fade correctness, firelight, shadows,
Camp, field and normal combat. New low-rate logs NativeFrameCornerCache,
NativePointKeyAudit, NativePointRange, NativeRbgResolveReuse and existing
NativeOrderedPerf. One combined test; no claim of individual speedup.

### P1.4B.2B.5 / P1.4B.3 receipt — 86ab1ea (2026-12-16)

Owner report: 20 PASS, 4 FAIL, 1 N/T, 5 PENDING. FULL, reported
500 MHz CPU/max clocks (not independently confirmed). Startup receipts
in `lagi(20261217-013420).log` match intended candidates: frame cache,
identity eval, range reject, RBG reuse, subdivision prep enabled;
persistent primary cache and serialized GPU timing disabled. Existing
save/build/install checklist entries remain pending as recorded.
Camp day/night, Caravan lighting, fire assembly, shadow, shop and
RBG visual checks pass. Wide Caravan 20 FPS; large flames/open sky
30; complex background and rotation 20–30. Field typical 30,
minimum 20; normal combat N/T. No isolated candidate A/B speedup.

### P1.4B.4A — residency attribution before changing eligibility

Recounted the current log. For 73 NativeOrderedPerf records with
scene=2 and 1400–1600 polygons (Caravan-sized workload):
mean 747 visible quads, 553 runs, 549 texture transitions,
111 resident draws, 442 fallback runs (79.94% of runs), 28 stream
changes. Mean payload 2.421 ms, plan 0.503 ms, setup 0.151 ms,
CPU draw 0.927 ms (max 1.599 ms). These are sampled CPU phases,
not exclusive GPU execution. Do not label the inclusive gourIndex
interval or total scene submit as 5–7 ms of GXM draws.
The fallback percentage is a count of runs, not geometry bytes,
quads, cache misses or a proportional speedup opportunity.

Across 66 scene-mode-2 NeptuneResidentModelWindow records, aggregate
1,737,166 range candidates, 184,739 eligible, 307,284 combined
visibility/texture/overlap rejects, 148,532 hits, 366 uploads,
741,405 resident draws, 2,873,423 fallback runs, zero bind/proof/
certificate faults, 226,308 deferred XYZ quads and 5,720 restored.
These windows include other mode-2 workloads; do not interpret them
as a matched Caravan-only benchmark. Resident hit/upload counters
have different semantics from eligibility and draw counts.

Source audit at 86ab1ea: resident split XYZ/UV and per-frame shade
streams already exist. Lighting is not directly in the representation
key, and shade updates already compare exact corner bits. Preflight
excludes invalid range, missing adapted model/matrix, billboard,
dynamic (including corrected shadow and auto-dynamic identities),
animated color, nonstandard origin, any invisible quad, invalid
texture, overlapping binding, and invalid/unsupported resource.
The fully-visible admission rule protects canonical storage: invisible
slots are skipped during payload prep. Blindly admitting a partially
visible range could certify stale XYZ/UV bytes. Transformed geometry
key includes all twelve model matrix words; changing transforms and
authored local origin are not interchangeable. Animated color can
affect CPU flattening/admission and must not be assumed geometry-only.
Ordered runs may cross binding boundaries; local index offset proof,
paired stream binding, forced reconstruction audits and epoch
retirement remain mandatory.

`c06be53` adds one NativeOrderedResidency record on the existing
NativeOrderedPerf cadence (every 60 eligible submissions). It counts
first-failing range gates; separately counts acquire misses, certificate
hits, resident/fallback quads and mutually exclusive draw fallback
reasons (no binding, no geometry, blocked proof, cross range, forced
audit, bind failure). active=0 means no resident attempt. It does not
alter visibility, admission, draw order, data dependencies or GPU
synchronization. No new build flag or clock calls; the diagnostic is
sampled, not a guaranteed zero-overhead measurement. Remote diff
reviewed; Vita compile and hardware behavior not yet verified.

Next gate: existing-cache FULL configure/build/install with exactly
the 86ab1ea candidate flags; verify fresh log/receipts and repeat
matched distant, close/open-sky, complex-background and rotation
Caravan holds. Include Camp, field and combat regressions. Match
NativeOrderedResidency and NativeOrderedPerf by publication.
When active=1, sum first-failure range counts plus eligible should
equal ranges, sum fallback reasons should equal fallbackRuns, and
residentQuads+fallbackQuads should equal visible. Count acquireMiss
and certified as subsets, not extra range exclusions.

P1.4B.4B–F remain conditional: prioritize exact partial-visibility
residency or other admission changes only if evidence supports it;
prove complete immutable XYZ/UV bytes or per-visible-range validity,
preserve canonical fallback and paired stream index domains. If
texture fragmentation dominates, investigate same-order binding
reduction without moving any authored commands. Audit transformation/
subdivision cost and asynchronous frame retirement/deadline headroom;
use a separate controlled timing investigation if GPU attribution is
still needed. Keep exact lighting, depth, mesh, blending, FULL and
Azel authority. Do not implement a Caravan-specific workaround.

### P1.4B.4B.1–3 — opt-in reuse of already-certified partially visible models

- `78f2107`: add `NEPTUNE_RESIDENT_PARTIAL_CERTIFIED` (default OFF);
  requires deferred resident geometry and its existing transitive
  prerequisites. No new arena or shader representation.
- `c47956b`: allow a partially visible static-prefix range to request
  an **existing** exact certificate. Require at least one visible quad,
  valid texture indices, no overlapping bindings, the existing model,
  transform, resource and lifetime gates, and a non-audit transaction.
  The existing findCertified() validates the complete owner/key, byte
  length and every quad dependency (including invisible quads) before
  pinning the allocation in the active epoch. A miss, disabled proof,
  incompatible resource, fully hidden model or periodic byte-audit
  frame retains canonical behavior. Never acquire/upload/certify a
  range containing unwritten invisible canonical slots on this path.
  Do not change visibility, authored ordering, exact Gouraud shade
  payload, ground bias, mesh, blend, depth, or source transforms.
  Existing forced fallback and per-run local index/paired-stream
  proofs remain; deferred canonical writes are restored as before.
- `8834547`: distinguish range admissions from actual resident draw
  runs and quads. Add a default-OFF source guard. Startup receipt:
  [NativeResidentCandidate] partialCertified=1.
  [NativePartialResidency] reports candidates, hits, misses,
  resourceRejected, hidden, draws and quads on the same publication
  as NativeOrderedResidency / NativeOrderedPerf.
  candidates = hits + misses + resourceRejected; draws and quads
  are subsets of actual resident draws/quads, not extra draws.
  A certificate admission alone does not establish an actual resident
  draw or a speedup. Audit frames use the original full-visibility gate.

This is a deliberately conservative first expansion: it does not
construct new resident bytes for a model that has never received
a complete exact certificate. Full certification and audit behavior
are retained. All-hidden static ranges may take a longer visibility
walk when enabled; extra dependency comparisons can offset savings.
The old fallback share is by run count and is not a speedup estimate.
The existing ordered CPU draw mean is only 0.927 ms for the 73
Caravan-sized samples; test total preparation and deadline behavior,
not just the resident percentage. The existing log has no per-reason
P1.4B.4A records; do not claim visibility is the dominant rejection
reason yet. This candidate is an opt-in experiment based on the
source audit, not a hardware-confirmed optimization.

Validation: confirmed remote commits/diffs and existing proof/fallback
control flow by inspection; reproduced the 73-sample baseline counts
from the attached 86ab1ea log locally. No VitaSDK integration compile
or host test of the changed renderer in this environment, and no
device validation. Keep 86ab1ea as the comparison baseline.
No additional shader or texture reordering changes in this gate.

Next hardware build: existing-cache FULL configure with all accepted
86ab1ea flags unchanged, enable NEPTUNE_RESIDENT_PARTIAL_CERTIFIED=ON
and preserve NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ=ON and its dependency
chain. GPU timing and detailed traces OFF. No --clean-first. Match
the previous clocks/save/camera holds. Verify all previous receipts
plus NativeResidentCandidate. Capture wide Caravan, open-sky flames,
flames plus complex background, movement/rotation, Camp night/day,
field flight and normal combat. Check visibility transitions,
shadows, texture/shading correctness, and no proof/certificate/bind
faults. Compare per-publication residency and timing, and sustained
30 Hz with the baseline. Partial hit rate, actual resident draw share,
preflight/payload cost and total ScenePerf are independent measurements.
If misses dominate or net frame cost rises, switch the flag OFF and
keep P1.4B.4A instrumentation. Further P1.4B.4C–F work remains
conditional on this evidence; do not assume more residency will fix
presentation timing or shader load.

### P1.4B.4A–B hardware receipt — 0b55233 (2026-12-17)

PS Vita FULL, CPU/GPU/bus 500/222/222 MHz. Owner audit 24 PASS,
3 FAIL, 3 N/T, 7 pending diagnostic review. Build, installation,
startup receipts, retained-color probe, visibility transitions,
firelight, shadows, ground effects, RBG, Camp day/night, WORLD, morph
and shop passed. Field and combat N/T. Wide Caravan 24–28 FPS,
walking/rotation 20–26, sky-to-geometry rotation 24–30, foreground
flames/open sky and tested flame/complex-background holds 30.
FPS minimum/typical entries transposed in places; interpret as ranges.
Owner identifies two remaining slow views: small fire with tents
behind, and fire between Edge and NPC. Flame coverage alone is not
a sufficient explanation. Matched controlled A/B performance gain
not established; retain partial residency behind its opt-in flag.

Fresh log lagi(20261217-214527).log independently re-counted:
160 each NativeOrderedPerf/Residency/PartialResidency records;
all mode-2 samples combined: 547 partial candidates, 318 hits,
229 misses, 4328 resulting draws, 5386 quads, 7487 fully hidden
ranges. 84 NativePointKeyAudit records, all 19075 active state
observations share the sampled first view, zero of 18966 adjacent
paired slots have identical full input keys; range changes in every
pair. Slot equality is not object identity. Two range-rejected spans
skip 256 corners; do not assume bounds rejection is the main win.
83 NeptuneResidentModelWindow records: zero bind, epoch, proof and
certificate faults. Aggregate includes Camp and transitions, not
a matched Caravan-only dataset. Timing/traces OFF; GPU pass cost
and net causal gain remain unresolved.

### P1.4B.4C.1–4 — independently gated exact preparation candidates

- 277705c, 78ea7d2: LAGI_NATIVE_BILLBOARD_BASIS_REUSE (OFF by
  default). Camera position/target/up are the only inputs to the
  existing billboard basis normalization and cross products.
  Reuse the three computed axes on exact equality of all nine
  camera float representations. Actor matrix, transformed corners,
  projection offsets, lighting and materials still use existing paths.
- 5e21bce, 7e5a6b6: LAGI_NATIVE_POINT_VIEW_REUSE (OFF).
  On a primary-cache miss only, share exact rounded view-space
  position across slots with all 12 captured view words equal to
  the traversal's first view; others bypass. 4096 direct-mapped
  entries keyed by all three world float bits, frame stamped;
  frame wrap clears stamps. No sharing of light params, basis,
  final vector or color across slots. No fixed-point arithmetic
  changes. Requires frame corner cache and identity evaluation.
  NativePointViewReuse hits+misses+bypass should equal the matching
  NativeFrameCornerCache misses. Same view does not establish
  shared world positions; actual reuse and net cost remain unknown.
- cbf2d19, fa509de: LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE (OFF).
  Reuse existing exact 12-corner position tag type for dynamic
  suffix slots in canonical FULL split-stream native rendering.
  No new GPU allocations or persistent actor identity assumptions.
  Reset on storage replacement, scene change, release/shutdown,
  inactive/legacy diagnostic paths and static-prefix boundary changes.
  A tag is published only after actual canonical XYZ writes; a
  mismatch invalidates it. Shade/UV, visibility, command order and
  geometry revision stamping for actual writes remain independent.
  A deferred write cannot establish a tag. NativeDynamicSubdiv
  reports candidates, exact hits and writes on existing ordered
  sampling cadence. This does not eliminate CPU actor transformation
  or admit deforming actors/billboards to immutable model residency.
- 7e5a6b6: NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT (OFF). For partial
  eligibility on non-audit static ranges starting invisible,
  test remaining prepared visibility only; if all hidden, skip
  canonical position-validity/texture/overlap walks and resource
  lookup. Mixed ranges retain original validation. All-hidden ranges
  may now be attributed to visibility before other disqualifiers.
  No effect on visible geometry.
- 1000f38: extend host frame-corner test for same world/different
  slot, independent params/basis/color, mismatched views, resets
  and counter accounting. bf06a72: enforce option dependencies.

Verification: source and remote diff inspection only; added host
test has not been executed in this environment and VitaSDK is
unavailable. These are opt-in performance candidates, not proven
speedups. Additional cache traffic can offset arithmetic savings.
No new GPU wait, shader precision change or scene-specific policy.
Static geometry/shade separation and exact field placement cache
already exist; do not duplicate them. Cross-frame full-light cache
remains OFF.

Next single hardware gate, preserve all 0b55233 flags/clock/save
and enable:
  -DLAGI_NATIVE_BILLBOARD_BASIS_REUSE=ON
  -DLAGI_NATIVE_POINT_VIEW_REUSE=ON
  -DLAGI_NATIVE_DYNAMIC_SUBDIV_REUSE=ON
  -DNEPTUNE_RESIDENT_HIDDEN_FAST_REJECT=ON
Startup NativePreparationCandidates should be
billboardBasis=1 pointView=1 hiddenFastReject=1 dynamicSubdiv=1.
Keep partial certified ON for this combined comparison, prior
persistent corner cache OFF, FULL and traces/timing OFF.
Check both specific slow Caravan angles, walking, sky flame,
visibility transitions, moving characters/billboards, exact
light and shade, shadows, shop, day/night Camp, field flight,
laser/point lights, normal combat and morph. Collect fresh log
and video. Compare point-view hit counts, dynamic slot hits/writes,
preflight/payload, lighting and total renderer/deadline behavior.
If costs regress, isolate the independent switches. P1.4B.4D–F
remain pending; no texture ordering or presentation changes yet.

### P1.4B.4C.1–4 hardware receipt — 89a5774

Owner reports build/identity, FULL 960x544, clocks 500/222/222,
startup, all tested visual cases, day/night Camp, WORLD and morph
PASS; 28 PASS, 4 FAIL, 5 N/T, 10 pending before log review.
Shop, field and battle regressions N/T. Four remaining performance
FAILs: small fire/tents, NPC/fire, walking/rotation and transition
between sky/complex background. Large foreground flame holds 30.
The capture repeatedly shows ~20 FPS when the seated animated NPC
enters view and ~30 when it leaves; wireframe/flat control 30,
Gouraud diagnostic and FULL ~20. Diagnostic paths differ in more
than lighting, and camera visibility changes other geometry. This
is a strong correlation, not proof of the individual NPC cost.
User did not fill exact tested HEAD/date or FPS range fields;
reported identity check PASS and log receipts confirm all four
C.1–4 switches were enabled.

Recounted lagi(20261217-225059).log:
- 72 NativeFrameCornerCache samples: 221780 requests, 137710 hits,
  84070 misses. 72 NativePointViewReuse: 2861 hits, 81209 misses,
  zero bypasses (3.40% of primary misses). Additional lookup has
  weak reuse opportunity; keep code, switch OFF next build.
- 91 NativeDynamicSubdiv: 44032 candidates, 3485 hits, 40547
  writes (7.91% exact reuse). Keep code, switch OFF next build.
- 91 NativeOrderedPerf/Residency/PartialResidency samples:
  284 partial candidates, 254 hits, 30 misses, zero resource
  rejects, 3748 hidden ranges, 3274 partial draws, 4257 quads.
  Retain partial certified and hidden fast reject provisionally.
- 49 resident model windows; no recorded bind/proof/certificate/
  epoch fault in those records. All primary/partial/dynamic
  counter relationships reconciled in prior review.
- Prior review of lit Caravan-sized frames: low/high lighting
  work averages 1615/4239 requests, 3.27/8.19 ms lighting,
  24.80/33.86 ms render. Not controlled same-camera A/B;
  task ~4.14 ms in both groups. Do not add inclusive renderer
  substage timings as if independent.
- Net gain from C.1–4 not established. Retain billboard basis
  and hidden rejection provisionally; persistent full-light
  cache stays OFF. No change to default flags.

### P1.4B.4C.5–9 — model attribution and exact arithmetic experiments

22e3409: four independent, default-OFF build switches.
ffc9acd: sampled NativeModelWorkGroup/NativeModelWorkRange.
Use existing append sample (publication divisible by 120), FULL
mode 1/2, valid prepared visibility and exact physical range
replay. Count actual primary corner requests/cache hits per
polygon from existing counters. Match the publication to the
ordered run plan, not adjacent log entries. Classes 0 static,
1 dynamic nonbillboard suffix, 2 billboard, 3 unranged. Report
group totals, plus union of top 8 ranges by requests and by run
starts with producer order, model pointer/generation, bundle,
cell/object/table and physical extent. A run start is attributed
to its first quad; quads attributed individually, crossRuns is a
publication-wide count repeated in group lines. Planned runs/quads
are not measured per-model GPU time. No actor identity assumed
from model pointer or order; skeletal parts can occupy multiple
ranges. No clocks in corner loop, GPU serialization or visibility
policy change. Extra sampled processing/logging is not free.
NativeModelWorkInvalid indicates bad mapping; discard that sample.
Sum of group requests/hits should equal the actual lighting
traversal totals; misses=requests-hits. Sum of plannedQuads and
runStarts should equal same publication's ordered plan if present.
Bounded range reports need not sum to group totals.

4acc76b: native_point_exact_quotient for already checked
positive nonzero divisor and dividend <= 2^24. For n<d return
zero. Float division only estimates integer quotient, correct by
one and prove q*d <= n < (q+1)*d using exact integer products.
Fallback to signed division for any failed proof or unsupported
domain. No change to distance, integer sqrt, signed overflow,
rounding, narrowing, color or final RGB555. C7 candidate does
not replace native division with approximate reciprocal.
a39f101: host test covers candidate and full signed domains,
boundary and near-integer cases. Isolated x86-64 test using
exact extracted quotient function and byte-identical test source
passed 3,032,771 comparisons (g++ -O3 -fno-fast-math
-ffp-contract=off, assertions enabled). Full renderer not compiled.

579bc0a, 70096e0, a800c80: native widening NEON basis rotation.
Prepare signed 32-bit packed rows once per exact basis only if
all nine int64 columns fit int32; otherwise original scalar
rotation. Widened signed 32x16 MAC sums fit int64; shift and
narrow preserve low signed output bits. SIMD lanes are basis
axes, not four independent point corners. Full batched lighting
evaluation remains an investigation, not implemented. Exact
view-space double transform, broad-phase, sqrt/divide semantics
remain scalar. Candidate benefit unknown; call/packing cost
may exceed savings.

dda59c1, e44dd3, 722bd4f: guard and vectorize RGB midpoint
shade-grid generation for native FULL canonical model updates.
Identical add-then-half and center operation order, no new
quantization, no fused operations. Scalar fallback for other
views or unusual inputs. Only shade interpolation, not XYZ,
texture UV, authored Gouraud accumulation or draw order.
Isolate native_point_neon.cpp with -mfpu=neon, -O3,
-fno-fast-math and -ffp-contract=off; no ISA changes to the
rest of Neptune. Both point candidates require existing frame
corner cache and identity evaluator.

345f7bf, 7b5d7a6, 10dd88a, 564184f: startup SIMD probe,
512 deterministic trials including signed extremes, random
RGB555 shade values, signed zero and rejected subnormal.
Compare widened rotation and exact midpoint float representations
against scalar references, enable each only if it passes.
NativeNeonProbe rotate=1 shadeGrid=1 trials=512 expected.
Final exact NEON translation unit (Git blob
2716a60710d70cef4ace1500488c29a4a7d26b0d) cross-compiled
successfully with clang++ armv7-none-eabi/cortex-a9/NEON.
No ARM execution or full VitaSDK integration compile here;
startup probe has not yet run. Float grid equivalence assumes
normal round-to-nearest mode as in existing renderer; bounded
normal/zero inputs avoid subnormal intermediates. No shader changes.

### Next hardware gate — C.5–9

Retain FULL, 500/222/222, same save/camera, existing accepted
configuration, primary frame cache ON, persistent primary cache OFF,
partial certified ON, billboard basis ON, hidden fast reject ON,
detailed timing/traces OFF. Use existing build cache.
Explicitly disable LAGI_NATIVE_POINT_VIEW_REUSE and
LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE.
Build A: LAGI_NATIVE_MODEL_WORK_AUDIT=ON; exact quotient,
NEON rotation and NEON shade grid OFF.
Build B: same settings, enable LAGI_NATIVE_POINT_EXACT_QUOTIENT,
LAGI_NATIVE_POINT_NEON_ROTATE and LAGI_NATIVE_NEON_SHADE_GRID.
Independently switch off any regression or negative candidate.
Both builds startup NativePreparationCandidates:
billboardBasis=1 pointView=0 hiddenFastReject=1 dynamicSubdiv=0.
NativeLightingCandidates:
A modelWork=1 exactQuotient=0 neonRotate=0 neonShadeGrid=0;
B modelWork=1 exactQuotient=1 neonRotate=1 neonShadeGrid=1
plus successful NativeNeonProbe. No change to default options.

Capture repeated NPC visible/offscreen transitions, same static
holds with tents/small fire, flame-only sky control, close NPC
without flames, walking/rotation and grayscale/FULL controls.
Compare matched non-audit steady frame timing, lighting and
submission; attribute workload via sample records. Do not
interpret per-range request counts as timing. Need 30 FPS and
unchanged exact lighting, animation, geometry, UV, shading,
occlusion and blend/order. Camp/morph/shop/field/battle regression
checks remain required. If the audit reveals heavy static
rather than dynamic costs, redirect effort accordingly. If
arithmetic candidates fail to help, investigate a better
batched evaluator or producer/model grouping rather than
assuming SGX fill rate or lowering resolution. P1.4B.4D–F pending.

### C.5–9 hardware A/B receipt and occlusion direction — d86a7ab

A_lagi.log startup confirms model-work audit ON, exact quotient,
NEON rotation, NEON shade grid OFF. B_lagi.log confirms all three
arithmetic candidates ON and NativeNeonProbe rotate=1 shadeGrid=1
trials=512. Both retain frame-local corner cache, billboard basis,
partial certified and hidden fast reject, with point-view reuse and
dynamic subdivision reuse OFF. Previous review of Caravan-sized
samples with >4000 primary requests: A/B average light 7.38/7.96 ms,
payload 3.68/4.51 ms, submission 5.87/6.67 ms, render 31.90/33.89 ms,
tasks 4.11/4.11 ms. Not matched same-camera A/B. No convincing
speedup; preserve the three arithmetic candidates but use A
configuration for the next diagnostic gate.

Owner's B video/wireframe observations: slow views contain multiple
layers of tents, several animated NPCs and fire; reversing camera
reveals a second overlapping geometry configuration. Wireframe
does not fill interior depth and by itself is not proof of absent
occlusion rejection. Source confirms the current native Gouraud
visibility predicate only checks positive clip W and shared six-plane
outcode. Depth testing and backface culling are later GPU work.
NativeModelWorkGroup A publications 7440 vs 3840: 1489/1498 total
quads, 331/1183 frustum survivors, 232/810 dynamic nonbillboard
survivors, 1296/4680 primary requests, 519/1764 misses and 253/868
planned run starts. B publication 3600: 808/810 dynamic quads
survive. These are counts, not evidence of pixel visibility or
individual NPC timing. Prior NPC-only interpretation is incomplete.

### P1.4B.4O — first diagnostic hardware gate

0abbead: portable OcclusionAuditGrid at 120x68, 8x8-cell tile
hierarchy, 15x9 tiles. Model actual nine midpoint vertices and
eight subdivision triangles, not only world bounding boxes.
Reject nonfinite, near/far clipped, degenerate/folded or
inconsistently oriented occluders. Rasterize only a convex projected
quad with consistent subdivision triangle winding and grid points
within its projected boundary. Require the entire expanded cell
to fit within one quad; no partial-cell union or center-sample
coverage. Use farthest of nine vertex normalized depths with
outward rounding, take minimum across covered occluders, and
store maximum over each tile (uncovered = infinity).
Query outward-expanded bounding rectangle and nearest vertex depth;
strict depth separation required, with 0.25-cell and 1e-4 NDC
depth guards. Use tile max when sufficient, otherwise check cells.
Per-winding cap 2M cell/tile tests per sample; exhausted results
must not be interpreted as complete. These are deliberately
conservative heuristic estimates, NOT certified GPU raster
equivalence. Actual GPU clipping/rounding and command order still
need validation. Two winding hypotheses must NEVER be combined.

621ee46: LAGI_NATIVE_OCCLUSION_AUDIT default OFF, requires
LAGI_NATIVE_MODEL_WORK_AUDIT. 10f147c and f7877fb: sample only
native lit FULL mode, scene 1/2, no menus, existing append cadence
(publication divisible by 120). Require current native layout,
exact mapped submission prefix and depth scene. Classify using
current resolved GPU texture dimensions/opacity metadata, command
PMOD equality, replace or Gouraud color mode (low bits 0/4),
ordinary nonmesh/non-half-transparent commands, centered local
origin, valid model matrix. Exclude authored ordered ranges,
billboards, native shadow submissions, ground bias, unclassified
tail and any unproven texture. Only static non-dynamic non-animated-
color sources establish coverage; both static and dynamic ordinary
opaque targets queried. This is an initial restrictive subset,
not all renderable or all actually occluded geometry. Report
eligibility rejection classes and validate visible accounting.
Projection uses existing float midpoint order then double clip
arithmetic. Two independent grids for positive/negative screen-space
winding until real GXM convention and precision proven. All static
occluders contribute independent of order, so this estimates final
opaque coverage, not command-order-safe early removal.

Separate mask g_nativeOcclusionMask is never used by lighting,
visibility, subdivision, GPU submission, material or task logic.
No culling applied; no change to visible image intended. Work
attribution joins exact publication and model work sample after
successful ordered replay: candidate static/dynamic quads, actual
primary requests/hits/misses and planned hidden quads. Count full
and touched planned runs; partial runs are not assumed removable,
and no draw reordering is proposed. No GPU readback or added wait.

f62d6e7/bf275f5: offline diagnostic coverage/target maps, 15x9
row-major ASCII per winding; coverage '.' uncovered, 'p' partial,
'F' fully covered; target 'X' marks candidate bounding tile, not
pixel coverage. Eight highest hidden-corner-work submission
ranges per winding, with model identity and order. Report combined
build/query CPU time (both grids; repeated in the two records,
not additive). Timing excludes output formatting and post-draw
work attribution. Sample frames intentionally cost more; do not
use them as steady FPS comparison. On-device overlay/view mode
remains pending; no new rendering view introduced yet.

d402e13/360f0ad: isolated host test passed using g++ C++17,
-O2 -fno-fast-math -ffp-contract=off -Wall -Wextra -Werror,
also with ASan/UBSan. Verified local files match committed blobs:
grid f1abe8893308076ab50168b189eb9349d56618e1,
topology a733c45127ebd848f44ca81a8c9359ea3fd0f58a,
test 92a530e62cd333781d402d06c19b719fb607ba58.
Covers coverage gaps, overlapping occluders, depth ties/guard,
nearer candidate, invalid and folded geometry, both windings,
far-depth bound, tile map encoding, reset and fail-open budget.
Not a full VitaSDK build, not on-device GPU equivalence, and
does not demonstrate positive performance payoff. No active
occlusion culling or actor-level early rejection yet.

### O.1–5 next hardware gate

Preserve d86a7ab Build A configuration, FULL 960x544 and
500/222/222 clocks, existing cache and save. Explicitly set
LAGI_NATIVE_POINT_EXACT_QUOTIENT=OFF,
LAGI_NATIVE_POINT_NEON_ROTATE=OFF,
LAGI_NATIVE_NEON_SHADE_GRID=OFF,
LAGI_NATIVE_POINT_VIEW_REUSE=OFF,
LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE=OFF,
LAGI_NATIVE_MODEL_WORK_AUDIT=ON,
LAGI_NATIVE_OCCLUSION_AUDIT=ON.
Retain frame corner cache and identity evaluation, persistent
primary corner cache OFF, partial residency/billboard/hidden
fast rejection ON; GPU timing and expensive traces OFF.
Expected NativeOcclusionCandidate audit=1 applied=0 grid=120x68.
NativeLightingCandidates modelWork=1 exactQuotient=0 neonRotate=0
neonShadeGrid=0. NativePreparationCandidates billboardBasis=1
pointView=0 hiddenFastReject=1 dynamicSubdiv=0.

Capture matched 20–30s stationary holds of both overlapping
Caravan angles, fire/NPC view, opposite tent view, open-sky flame,
NPC offscreen and ordinary walking. Also Camp day/night and
visibility edge/turn-back controls. Full visual behavior should
remain identical; this is a diagnostic, not 30 FPS acceptance.
Capture wireframe as reference, but audit records only FULL mode.
Keep fresh log and video. Match publication AND winding.
NativeOcclusionEligibility: visible=eligible+unranged+source+
order+texture+opacity+pmod; queried=eligible-targetProjection.
NativeOcclusionAudit hidden<=queried; coveredCells<=8160,
coveredTiles<=135; staticCandidates<=eligible. Discard exhausted
or invalid samples; NativeOcclusionSkip explains unsupported
layout/accounting. NativeOcclusionWork: staticHidden+dynamicHidden
=hidden; requests=hits+misses; fullRuns<=touchedRuns<=totalRuns;
plannedHidden<=hidden. All records applied=0. Inspect target maps
and top ranges against expected camera geometry. Compare estimated
avoidable work to total audit time, not hit rate alone. Audit cost
may exceed recovered work; no speedup promised.

O.4 on-device overlay and O.6 actual rejection are gated on this
evidence. Before enabling any rejection: establish GXM winding,
shader/texture opacity and priority/depth semantics, clipping and
subpixel coverage/depth precision; validate against unchanged
image and preserved blend/mesh/VDP1 order. Later opaque geometry
does not automatically make earlier geometry safe to remove:
interleaved translucent draws can depend on its depth. Initial
active path should use only order-safe proven occluders and retain
uncertain geometry; do not reuse diagnostic mask as production
visibility. O.7 model-level early bounds, O.8 tuning/acceptance
and P1.4B.4D–F remain pending. No scene-specific object IDs or
special-case tents/NPCs, no game/task edits or resolution change.

### P1.4B.4O.1–5 hardware receipt — 9647125

Log lagi(20261218-011848).log confirms audit=1 applied=0,
Build A arithmetic switches, previous preparation configuration.
66 publications / 132 independent winding evaluations reconciled;
no exhausted samples. Video retains visual behavior in sampled
views; overlapping Caravan views remain ~20 FPS, sky/flames and
Camp controls ~30. No active occlusion validation performed.

Previous review of 39 Caravan-sized publications:
negative/positive winding averages 30/109 candidate quads,
25/91 dynamic quads; reduction of frustum survivors 3.75/13.50%,
primary requests 3.79/13.68%, primary misses 3.70/13.32%,
full planned runs 3.65/14.20%. Winding hypotheses are not
interchangeable or additive. Positive-winding publication 2040:
314/857 potentially hidden, 297 dynamic, 1256/3420 requests,
453 primary misses, 259/635 full planned runs. Publication 2760:
216/1161, 167 dynamic, 864/4592 requests, 280 misses, 163/847 runs.
Publication 6240: 298/1131, 285 dynamic, 1192/4480 requests,
474 misses, 237/844 runs. Final opaque estimates, not certified
order-safe savings. Nine lower-workload Caravan samples had no
candidate rejection in either winding hypothesis.

Original dual-grid diagnostic CPU cost: median all 6.36 ms,
median Caravan 12.07 ms, mean high-workload Caravan 14.16 ms
(build 6.59 ms / query 7.57 ms), max 15.82 ms. This is too
expensive to enable per frame. Target <=1.5 ms moving-camera
and <=0.5 ms stationary is a design goal, not yet achieved.
Do not confuse audit sampling with per-frame optimization.

### P1.4B.4O.5A–F — optimized sampled diagnostic

5c37685: block classification, 8x8 regions bounded to each
projected occluder rectangle. Use extrema of the same original
expanded-cell signed edge expression over cell origins to
accept a full block or reject an empty block. Numerical slack
1e-3 in edge units; ambiguous blocks execute original per-cell
test. Depth values and hierarchy unchanged. Budget counts block
tests plus ambiguous cell tests (not identical to reference
cell-count semantics). Retain depth/hierarchy only with complete
raster build, reset query budget separately. sameCoverage
compares all depth and tile entries, not just coverage counts.
This is block classification instead of incremental edge stepping.

e846bc7: LAGI_NATIVE_OCCLUSION_FAST_AUDIT default OFF, requires
audit ON. LAGI_NATIVE_OCCLUSION_WINDING cache string 0 (both,
default), -1 or 1. A selected winding is still a hypothesis,
not a certificate. Both original reference and optimized audit
available. No activation flag or production visibility change.

dab3daa: store the four exact existing float clip-coordinate
vectors only during sampled Gouraud preparation. Existing clip
test and renderer remain unchanged. No repeated capture on
unsampled frames.

30aadf4: fast audit target estimates interpolate the stored
homogeneous clip values with the existing midpoint operation
order and one FP32 reciprocal per point. Reference nine-vertex
world midpoint projection remains for all occluders and as a
fallback for uncertain near/far or nonfinite target projection.
Clip-space interpolation of rounded floats is not bit-identical
to projection of rounded world-space midpoint vertices.
The 0.25-cell / 1e-4 depth guards do not constitute GPU proof.
This is an estimation candidate only, not production culling.
No approximation admitted into rendered positions or lighting.
Retained coverage key compares complete bit representations of
all 16 WVP floats, scene mode, viewport dimensions, static prefix,
every admitted static polygon slot and its 12 world XYZ floats.
Classification recomputed at every sample. Exact membership
and geometry match required; opaque coverage depends on admitted
geometry rather than light color. Any changed key rebuilds.
No pointer or hash-only identity, no temporal reprojection.
Do not retain incomplete raster build. On cache hit restart
query budget, preserve raster counters and depth/hierarchy.

Submission-range bounding query: aggregate all eligible valid
projected targets, enclosing rectangle and minimum depth; at
least four targets, fallback to per-quad queries if it fails.
This tests submission ranges, not complete skeletal actors,
does not avoid target projection or world transforms yet.
No active rejection even if every eligible target in a range
would be occluded. rangeTests/rangeHits/rangeQuads counts sum
over enabled winding hypotheses; referenceTargets counts
fallback projection attempts, not necessarily successes.

8605c42: on every eighth fast sample, recompute independent
original scalar rasterization and original nine-world-vertex
target projection for the same publication and winding.
NativeOcclusionReference reports full coverage equality,
fastOnly/referenceOnly decision differences, budgets and
referenceUs separately from fast totalUs. Discard exhausted
comparisons. Agreement with CPU reference is not GXM proof.
NativeOcclusionRasterState records requested base cull/depth/
viewport/subdivision state at draw submission (not readback or
a GPU coverage test). GXM winding/depth/subpixel equivalence
remains uncertified; both hypotheses retained by default.
Ordered material runs still have individual depth/write/cull
rules. No assumption that logged base state is every run state.

0d528d7: isolated host tests passed with exact committed grid
blob 7ac1ed1fb3e7a4c1237cb1f2f2528d11b74d5b39, test blob
aaca24eb97196d818062137ed4e39f03158e8721 and unchanged topology.
g++ C++17 -O2 -fno-fast-math -ffp-contract=off
-Wall -Wextra -Werror; separate ASan/UBSan run passed.
512 deterministic randomized scenes, 2048 rotated/overlapping
occluders, both windings, 6144 target queries. Exact depth and
hierarchy equality against scalar grid, query decisions equal,
restartQueries retains coverage. Original gap/depth/invalid/
budget tests remain. No full VitaSDK compile, ARM execution,
integration test, GPU raster equivalence, actual performance
measurement or active culling acceptance performed.

### O.5A–F hardware gate

From previous 9647125 existing build cache keep model work
and occlusion audit ON, FULL, clocks 500/222/222, Build A
arithmetic, previous preparation switches and traces OFF.
Set LAGI_NATIVE_OCCLUSION_FAST_AUDIT=ON and
LAGI_NATIVE_OCCLUSION_WINDING=0. Keep both winding hypotheses
for same-publication validation. Expected:
[NativeOcclusionCandidate] audit=1 applied=0 grid=120x68
[NativeOcclusionFastCandidate] fast=1 winding=0 certified=0
[NativeLightingCandidates] modelWork=1 exactQuotient=0 neonRotate=0 neonShadeGrid=0

Capture both slow overlapping Caravan angles with stationary
20–30s holds, then slow rotation/walking, NPC offscreen and
sky flame control, day/night Camp and transition. Verify no
visual changes. Sample timing excludes additional reference
run, logging, post-draw attribution and clip capture (capture
included in gourPrep); do not report fast totalUs as entire
frame cost. Compare cacheHit=0 rebuilds and cacheHit=1 holds
separately; use NativeOcclusionFastPerf, NativeOcclusionAudit,
NativeOcclusionReference, NativeOcclusionRasterState, prior
coverage/work/range diagnostics. Check all original accounting,
applied=0, coverageEqual=1 and fastOnly=referenceOnly=0 for
unexhausted same-frame reference records; inspect differences
rather than discard them. Reference cadence 1 in 8 successful
fast samples; repeat holds long enough to collect comparisons.
A stationary gameplay camera may still change WVP bit patterns;
do not assume retention is successful without cacheHit evidence.
Single-hypothesis builds -1 or 1 may measure cost later but must
not imply certified winding. Do not select only the larger
candidate count as the actual front-facing convention.

O.5A actual device raster convention probe remains pending.
O.5B target preparation implemented as diagnostic candidate;
O.5C block raster implemented; O.5D exact sampled retention
implemented; O.5E submission-level aggregate query implemented;
O.5F comparative instrumentation/host grid validation complete,
hardware cost pending. Need device-backed winding/depth/
coverage and VDP1 order safety before O.6. No on-screen overlay,
earlier actor transform rejection, NEON tuning or active
occlusion culling implemented at this gate.
