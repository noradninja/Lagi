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
