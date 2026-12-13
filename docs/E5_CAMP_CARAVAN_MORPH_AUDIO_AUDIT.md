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
