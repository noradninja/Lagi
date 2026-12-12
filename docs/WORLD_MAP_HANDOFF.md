# Native WORLD map bring-up

**Current context (20 November 2026):** This is our detailed world-map implementation history. The active development route now reaches Garil encounters, although not every story and field-return sequence is accepted. The current boundary is summarized in [status](STATUS.md).

## Active completion goal — 2026-11-03

Finish native WORLD entry, navigation, confirmation, travel and exit/re-entry so
normal progression can reach Garil Desert. Work stays on
`feature/light-state-index` in small atomic commits. Preserve native story gates,
destination records, task/resource ownership and GXM presentation; do not force
an unlocked destination or substitute a field viewer. Trace the actual destination
status/COMMON/overlay chain before declaring the Garil route connected.

Implementation and acceptance gates:

1. Recover WORLD's missing environment motion and its live native state, keeping
   normal-background origins separate from rotation-coefficient wave modulation.
   Replace the documented interim arrival phase and fixed-row name behavior
   with their original producers rather than treating the experimental path as final.
2. Check entry from both Map and E014, selection/locked destinations, confirmation,
   native arrival/fades, cancellation where authored, teardown and re-entry. Ask for
   hardware testing when this forms a coherent visual/behavioral milestone.
3. Follow the original unlocked progression into the next fields toward Garil:
   verify destination dispatch, required overlay services/assets, player control,
   and the return route to WORLD. Keep unsupported downstream services explicit.
4. Validate the complete route on Vita, including repeated WORLD visits, resources,
   save/load as applicable, and render timing. Target 22 ms with a 33 ms deadline;
   host fixtures/builds alone cannot close this acceptance gate.

Baseline audit: the existing production display/motion and model fixtures pass
against the original Disc 1 image. The boundary fixture now covers all four
destination types, disabled status, story rejection, arrival readiness, fade wait,
existing pending-status protection and startup/resource cleanup. Native camera,
arrival and rendering services remain mocked there: this is regression coverage,
not proof of complete arrival semantics or rendered output. No new hardware
test or VPK is claimed by this test-only checkpoint.

## Resume here

### User acceptance and Camp-first priority - 2026-11-05

User confirms WORLD transition is finished and Camp now loads correctly after
the latest52f9ebf branch checkpoint. Prioritize Camp functionality, starting with
the dragon's native recovery animation/effect and the script-controlled release
of Edge. See CAMP_CALLBACK_AUDIT.md's new current-priority section for the
Saturn reference and concrete unimplemented060557BC/lighting/effect chain.
Do not keep requesting the obsolete startup-crash reproduction as a gate to
this work. Missing rider gun (flight/combat) and unselectable return-area bird
are separately tracked; neither has a verified new fix at this checkpoint.

### Camp interactive actor and remaining callback gap - 2026-11-05

Recovered definition0607B5BC in `lagi_camp_interactive_actor.inc`, including
its deferred resource initialization, two models/collision scripts, seven model
variants, PCM start/stop lifecycle, palette sequences and draw/update/delete.
Native06057766 submits32 palette bytes to CRAM240, rotates the secondary model
by-5B05B and registers its collision body while the sequence remains active.
Zero/relative-loop/terminator records retain native pointer stepping.

The final two script targets06057B62/06057B76 now use this concrete task.
All55 inventoried native script targets have bindings. This does NOT finish
Camp: definition06080148 and its bit40 segmented-body child task are still
missing. Child factory0606ABE8 uses definition0607EB94, size34, with
init0606AA04/update0606AB88/draw0606ABD2. Shared NPC code has an unimplemented
branch there; recover it before calling the callback chain complete.

`tests/camp_interactive_actor_test.ps1 -Build <build> -DiscImage <Disc1.bin>`
checks original task/palette/state anchors, generated dispatch and the owned
production actor through resource waits, eight open/close cycles, variant wrap,
palette loops/termination, collision ownership, sound cleanup and teardown.
The fixture and Vita compile/link/SELF/VPK pass. Device Camp/save acceptance
is still open. Preserve original WORLD profile and matched package/symbols.

### Camp native Yes/No dialog - 2026-11-05

Restored town script opcode38 and its MAIN0601C6CA dialog task. This is the
original horizontal Yes/No prompt using COMMON00210048, with native button
priority, Yes=1/No=0 results, animated cursor, existing box cleanup and owner
pointer lifecycle. The opcode waits for existing text to close and waits for
dialog state4 before continuing, without consuming a following script operand.
This connects the prompt needed by Camp interactions and the save route.

`tests/town_yes_no_test.ps1 -Build <build> -DiscImage <Disc1.bin>` validates
original instruction/task anchors and executes the generated opcode plus owned
production dialog. All 512 choice/input combinations, cursor timing, wait states
and cleanup pass. The full Vita compile/link/SELF/VPK passes with the preserved
WORLD profile. Camp device acceptance remains open. Two actor task definitions
and two native script targets remain pending in `CAMP_CALLBACK_AUDIT.md`.

### Camp interaction and shared NPC callbacks — 2026-11-05

Restored five audited native calls.06056408 starts feeding at substate12 and
returns the original register value11.0605641C waits for signed substate<12.
060564D6 and060564FE apply resource-B rewards2/1 once per native flags263:80
and262:01, preserving signed return values and all unrelated bits.06056526
sets substate7 only below9, then tail-calls the petting reward. These use the
registered concrete dragon task and the existing resource producer.

Original-disc instruction/literal/mask checks, generated binding checks,
production host fixtures across all signed substates and256 flag bytes,
repeat-call reward suppression, and Vita compile/link/SELF/VPK packaging pass.
Additional restored services cover Edge's two authored animation banks, NPC
look-at flags and completion tests, native random choice, and the direct camera
restore entry.606C95C is a JMP through literal606C9B4 to606AECC, so both addresses
now resolve to the existing camera-state producer.

NPC turning, saved-angle restoration, animation selection and scheduling reuse
the existing shared sNPC services from the pinned Azel source. Generated adapters
preserve Camp's signed byte animation/control arguments and native return
registers, including return2 for animation0 and159 for queued animation0.
Production fixtures exercise both animation sources, queue reset, mode0/1
turning, byte conversion, all256 flag bytes, signed return values and repeated
reward suppression. The build passes Vita compile/link/SELF/VPK packaging.

No new hardware acceptance is claimed.53 of55 audited native calls have dispatch
entries. The two remaining calls6057B62/6057B76 inspect/toggle the state of the
missing1B4 actor. Both missing NPC task implementations remain required, including
the17C common actor and its nested optional callbacks. Bound script services do
not create those receiver tasks. Complete these before the next Camp checkpoint.

Native VM opcode38 has now been identified as the Yes/No dialog, without script
operands. MAIN switch table600D054 maps it to600D660, which calls601C6CA using
COMMON task definition21006C (Update601C4F0, Draw601C5D8, Delete601C6B0).
The following08/0001 bytes are a separate equality test, not operands of38.
Its runtime port remains pending; the provisional audit decoder is corrected.

### Sky accepted, Camp registration and callback audit — 2026-11-05

User confirms WORLD sky mapping fixed on c19bf15. Camp still crashes before
visible fade-in. New dump1793896687 and its log match the archived c19bf15
executables exactly. Main PC8113933E, RX base81059000, resolves to
ELF810E033E, scriptFunction_6056484+36. The corrected task lookup still returns
null. This supersedes an assumption that the earlier pointer-slot correction
alone would make the dragon available.

Original Camp Init06055492 is MOV.L @(20,R13),R1, then SHLL2 and indexed task
store. All authored dragon records use long index9 at+20; recovery script
060580AC requests9. Upstream Init read only U16 at+20, yielding0 and overwriting
Edge's task slot. Generated Camp Init now reads S32. Its heading helper now uses
the typed Edge position instead of raw Saturn offsetE8 into the host object.
The production fixture registers each nonzero slot, preserves Edge, and then
executes actual recovery and heading consumers.

Connected native recovery completion060564B4 with its signed substate<10
predicate. Connected the authored save-station script06060423's MAIN06026DA4
call to the existing save menu with the current town status and zero return
indices. Connected shared automatic walking and cutscene create/complete/delete
callbacks through existing services. The ninth authored setup is now parsed,
matching script calls to initNPC(8). Tests pin original instructions, record
width/index, save callsite and generated bindings. Host fixtures and Vita
compile/link/SELF/VPK packaging pass for these changes.

The user explicitly requests ALL required Camp callbacks. The broader audit is
still in progress. See CAMP_CALLBACK_AUDIT.md for the native call inventory and
remaining NPC task dispatch gaps. Do not claim Camp is ready based on the
registry fix or save-menu binding. Complete that audit before requesting the
next device checkpoint. Camp display, controls, save write/load, exit and
re-entry still require device acceptance.

### Work-machine sky stretch and matching Camp crash — 2026-11-05

User tested source8632722 with the documented full-resolution profile. WORLD's
VDP2 sky is vertically stretched/mapped incorrectly. Cainus selection and skipped
cinematics reach Camp status55, play CAMPBGM and crash before visible fade-in.
New evidence is D:/data/lagi/lagi.log and
psp2core-1793895292-0x0005e53643-eboot.bin.psp2dmp, with preserved copies of
the tested lagi.velf AND unstripped lagi. The tested executable SHA256 is
BFCC17D56E2D067D3946FAC6AB41613D2068E911A3D59C35788FDE1A33F71A77.

This dump's lagi RX segment starts8105C000 and has size190500, matching the
supplied VELF. Main thread PC8113C336 resolves to ELF810E0336,
scriptFunction_6056484+36. STRB.W IP,[LR,#25] writes10 through LR=0 to
fault address25. The stack return resolves to callNativeWithArguments.
The logged fade has begun internally, but is still nearly black at the crash.

Camp's dragon Init registers the real sTownDragon in NPCProxy.workArea.
NPCProxy.pNPC is a separate host pointer for sNPC objects. All seven Camp dragon
script functions incorrectly used getNpcDataByIndex, which reads pNPC. Generated
adapters now use the typed task lookup and cast to sTownDragon. The existing
getNpcDataByIndexAsTask service now returns the registered workArea for numbered
slots, retaining the current script owner for index-1. HP/BP recovery and native
substate10 remain intact. This corrects the null receiver demonstrated by the
dump; later Camp execution still requires device testing.

WORLD's shared translated VDP2 reset initializes X coordinate increment to10000
but leaves Y zero. The NBG0 shader/row preparation consumes Y as a multiplier,
so every scanline samples the same source row. WORLD now explicitly initializes
both NBG0 increments to10000 before drawing. This targets the demonstrated
mapping defect; remaining rotation-background mapping needs visual acceptance.
Renderer profile, sprite composition and RBG fast paths stay enabled.

Validation passed Vita compile/link/SELF/VPK packaging, the production WORLD
boundary fixture including nonzero X/Y zoom, and the new Camp production-body
fixture over all16 slots, null/distinct sNPC pointers, all HP/BP recovery cases
and script owner-1. Original-disc checks pin Camp's native recovery task lookup
and substate store. Run tests/camp_task_lookup_test.ps1 with -Build and -DiscImage.

The current log confirms eight active cached RBG pages and no serialized GPU
timing. WORLD render samples are still approximately36–38ms, above the33ms
deadline. Neither visual acceptance nor playable Camp is claimed. Next capture
should check WORLD sky/selection first, then the same skipped-Cainus Camp route,
with the new package and matching symbols preserved before deployment.

### Clean work-machine visual test package — 2026-11-05

Built source1544a059cc600ce579c22cd1e50b10fa04eaddca in a fresh isolated
checkout with pinned Azel c52329fb257561abff05531a8335e34137d67098 and the exact
WORLD_MAP_WORK_BUILD.md profile. The work-machine SDK paths are C:/Dev/VitaSDK
and C:/Dev/sdk/host_tools/bin/psp2cgc.exe. Recursive dependencies initialized;
Windows required repository-local core.longpaths=true for the Azel checkout.
The previous local shader experiment was excluded by using this clean checkout.

Delivered in the work chat's outputs directory:

- Lagi-WORLD-1544a05.vpk, 28812853 bytes, SHA256
  064E3DD62EC2454A1AE023F4BEA16778B6C7B92E86418DE8FFC7A39BD9CC031D.
- Lagi-WORLD-1544a05-symbols.zip contains the matching unstripped lagi,
  lagi.velf, build-manifest.json with binary hashes, CMakeCache.txt and build log.
  Keep this archive with the deployed VPK. Binary packages are not in Git.

All documented cache values were checked. Clean Vita compilation, linking,
Sony ELF/SELF conversion and VPK packaging passed. Package eboot.bin matches
the built SELF by SHA256; the retained lagi has its symbol/string tables.
The enabled A5 build contract includes28 modules. Original-disc WORLD environment
and Garil route evidence checks pass. These are build/source checks; WORLD
visual acceptance is pending.

Next test is WORLD visuals first. Enter from Map, move selection through the
available destinations, and record destination models/silhouettes/placement,
terrain and camera alignment, labels/panel edges, marker/trails and cloud/UI
composition. Include a selection close-up where reachable. Check post-E014 entry
in the same package when available. Save the video and ux0:data/lagi/lagi.log,
with the tested package hash. Report remaining visible defects before further
camp/Garil progression changes. A crash requires its dump and this archive.

### Visual acceptance first — 2026-11-05

The user explicitly prioritizes correcting WORLD's visual issues before further
camp/Garil progression work. The next hardware checkpoint should focus on WORLD
entry and navigation, destination silhouettes and placement, terrain/camera
alignment, destination labels and panel edges, marker/trails, cloud palette and
sprite/background/UI composition. Check selection and close-up transitions for
visual regressions. Preserve the current full-resolution renderer profile and
matching package/symbol archive from WORLD_MAP_WORK_BUILD.md.

The restored destination child and latest indexed background cache still need
visual acceptance on Vita. Existing host fixtures and successful packaging do
not establish corrected rendered output. Use a capture and matching log from
the current revision to identify remaining defects before changing rendering.
Camp crash diagnosis and Garil control/return acceptance follow this visual gate.

### Work-machine sync / crash evidence update — 2026-11-05

Use [WORLD_MAP_WORK_BUILD.md](WORLD_MAP_WORK_BUILD.md) for exact safe pull,
fresh-directory configure/build arguments, the complete comparison cache values,
and per-revision package/ELF/unstripped-executable preservation. Do not build an
older default cache or disable native sprite composition/RBG fast paths. Normal
captures keep serialized GPU timing OFF. Current comparison profile is FULLRES
ON; historical low-resolution town instructions are not this build baseline.

Camp dump1793844053 has now been received and parsed. The supplied velf path
was overwritten by later builds (now093f257); its executable segment size differs
from the dump's module. The user has no saved earlier ELF. Do not trust symbol
or unwind attribution made with that mismatched file; camp root cause remains
unproven. Preserve both lagi and lagi.velf with the next deployed package.
This supersedes older notes saying the dump has not arrived.

### Combined regression / stable hardware checkpoint — 2026-11-04

Runtime checkpoint093f25771ea68e45f4a045802258a7dbeaf4d477 is packaged as
build/world-garil/Lagi-world-093f257.vpk with matching
lagi-world-093f257.velf. VPK SHA256:
D68C9C3F06A64F5CC3D9EFE212759EB31ECD32BD28786D0DB66CC6A17980475C.
Do not overwrite that ELF/package while requesting a capture of it.

Combined current-tree regression run passed19 script entrypoints: WORLD
display, arrival, environment, destination drawing, Garil route, ground, label,
model, sprite text, terrain assets, Garil choices/native actions, field route,
Garil vibration, bird gates, movie/module exits, WORLD boundary, A5 build
contract and task heap/disposal. These include production-body fixtures and
original-disc bindings but mock many native services; they are not hardware
acceptance, a CPU/GPU budget result or an entire game progression test.

| Goal requirement | Current evidence | Acceptance still required |
|---|---|---|
| WORLD entry/navigation | Original tables, production states and prior camera/name/terrain acceptance | Current build after restored destination child |
| Confirmation/travel | Four type paths, story/preparation/fade guards and native dispatch fixtures | Normal unlocked selection into Garil with control |
| Return/re-entry | Native55/56->4F cases, packed-route conversion and typed disposal tests | Exit and revisit WORLD on device |
| Destination appearance | Original resource slots, source-order/type/progress fixtures | Silhouettes, placement and sprite/UI layering |
| Accuracy/performance | Cloud blend previously accepted; exact indexed cache candidate built | Current same-route capture, <=33ms deadline; no serialized GPU timing claim |
| Camp/progression |54->55 startup reaches native actor submissions | Crash dump with matching tested ELF, then playable camp/progression |

Specific crash dump1793844053 was still absent from Downloads at this audit.
Downloads/lagi.log had timestamp2026-11-04 15:20, not new evidence for this
checkpoint; it was not reanalyzed as a fresh run. The pending request remains
one coherent gameplay capture/log, including WORLD destination selection and
a return visit where possible, plus the matching camp crash dump/ELF. Rendering
and performance changes are frozen while this checkpoint is being tested.
The goal is NOT achieved; do not turn host passes into live-route acceptance.

### Native camp/Garil module exit to WORLD — 2026-11-04

Completed the module-manager half of the return audit. Original MAIN switch
slots55 and56 BOTH resolve to060283F0, MOV#4F,R4 followed by native
setNextGameStatus06027110. The upstream translated switch lacks these cases
and would reach its default assertion when either module finishes. Added
both cases to the existing generated exit adapter. No story bits change;
an already pending authored destination remains protected by setNextGameStatus.

Original-disc switch-target/instruction/service checks and production exit
fixture cover512 camp/Garil state patterns, empty/pending destination cases,
unchanged story bytes, and the earlier Cainus movie/actual Garil-unlock path.
This closes a specific missing normal module-exit case, not the entire route.
Live field shutdown, camp startup crash, Garil gameplay and repeated WORLD
re-entry still require hardware evidence. Do not identify the camp startup
crash as this assertion without the matching dump/instruction evidence.

### Native shared field-to-WORLD index conversion — 2026-11-04

Original MAIN06011EEC..06011F26 first guards same-field transitions, selects
statuses56/63/6D for fields3/6/17, then ADD#B0 (-50 hexadecimal) before writing
six bits at87 through060132C8. Upstream field.cpp omitted that subtraction
and wrote decimal86/99/109 directly; the packed writer masks them to6bits,
producing22/35/45 instead of the native WORLD indices6/19/29.

Generated-source adaptation restores the missing subtraction in exactly those
three native cases. Same-field/other-field cases still do not mutate the saved
route. This is not a forced unlock, map selection override or field dispatch
replacement. The ordinary field loader already stores status-50 separately;
this correction covers the shared cross-field transition helper too.

Original MAIN branch/immediate/writer bindings and generated production helper
pass6144 combinations of current/target/pattern, including unrelated packed
bit preservation. Existing shared exit-fade/teardown fixture passes. This proves
the route arithmetic, not live Garil exit or WORLD re-entry. The return callback
dispatchTutorialMultiChoiceSub2 reaches native field shutdown state7; downstream
device acceptance remains open. No visual/performance change is intended.

### Garil exit-trigger typed child writes — 2026-11-04

Independent downstream audit found a definite host-layout bug in native A5
exit-trigger mode1. Upstream writes *(s32*)((u8*)child+0x10); a C++ task has
base/vtable/callback storage and is not a packed Saturn work area. Original
FLD_A5 instructions06056714/0605672E write child+10, while060561B6 reads
current intensity at+C and06056202..04 latches stored+10 into current+C only
at the four-phase wrap. The translated member for native+10 is named
m14_storedIntensity (its name is misleading), NOT m10_intensity.

The generated-source adapter replaces exactly both parent writes with typed
m14_storedIntensity assignments; no extern/Azel edit, vibration shortcut,
immediate latch, field routing, flag, shader or rendering change. The existing
native child supplies positive/negative/half-positive/half-negative impulses.
Original-disc instruction/literal checks plus the generated parent assignments
and actual child Update body pass a host fixture checking delayed start/stop
and unchanged host task metadata. This removes a concrete corruption hazard
on Garil's authored exit sequence; it is NOT evidence for the separate camp
startup crash or proof that field exit/WORLD re-entry works on Vita.

### WORLD concrete work-area disposal — 2026-11-04

Lifecycle audit found src/integration/lagi_task_vita.cpp only deleted the
s_task record after Delete callbacks and native heap cleanup. Azel s_workArea
has no virtual destructor, so deleting its base is not a safe fix; WORLD's
program vector, marker model vectors and embedded C++ state otherwise survive
every visit. Added an opt-in typed host disposer registry to the existing
retirement point. Only lagiLoadNativeWorldBoundary registers its concrete
LagiWorldBoundary deletion. No other task type is newly destroyed.

Native order remains child callbacks, parent callback, next retirement pass,
child heap drain/disposal, parent heap drain/disposal, task-record deletion.
The registry entry is erased before invoking the concrete disposer. WORLD's
explicit destination-model/bundle/VDP1 cleanup is unchanged; its remaining
embedded vectors/string are now destroyed after their child users retire.
This is host allocation ownership, not a replacement native task scheduler.

Production scheduler/heap fixture passes256 registered parent/child lifecycles
with child-first, exactly-once concrete destruction and no retained entries,
plus256 unchanged legacy encounter lifecycles. WORLD boundary fixtures exercise
actual registered typed deletion for loaded/missing assets. Host checks do not
prove Vita re-entry or explain the separate unresolved camp crash. No rendering
or performance logic is changed; next hardware route should include a return
to WORLD rather than requesting an additional standalone capture.

### Native destination-model child restored — 2026-11-04

Recovered WORLD root060540CC -> child factory0605637C, definition06058CCC,
Init06055E08 and Draw06056288. This is a separate child from terrain06055924
and panel sprites0605738C. Its final dispatch06055F90 walks the CURRENT ordinary
or fleet destination table in source order and checks each signed story gate.

The WORLD owner now owns its typed destination state, parsed sprite frames and
model vectors; it releases these before native bundle/VDP1 teardown. The draw
pass is after ground and before arrival, through native addObjectToDrawList,
hierarchy/pose drawing and the existing MAIN0602E5CC sprite bridge. All four
types are restored:0/1 use hierarchy01E8, pose05C4, color animation05CC and
per-record selection progress clamped0..12;2 uses model slot03CC;3 uses native
offset06058CAC, sprite scale00020000, sorting-only biasFFFFD000, and hierarchy
01E4/pose05C0. Sprite animation advances once per pass, not per destination.
Locked records neither draw nor advance progress. The original auxiliary
hierarchy passes and their startup story predicates are retained. The retail
camera enables pass10; debug keyboard preview controls are not Vita inputs.
No replacement geometry, forced gates, renderer material guesses or fallback
path was added. Other original flag40 refresh producers remain to be traced;
this change does not claim every later-game event producer is connected.

Original-disc task/service/instruction/MCB-slot evidence and production-source
host fixtures pass. Fixtures cover resources, all four draw paths, order,
selected/locked progress, sprite offset/scale/sort bias, auxiliary story flags,
invalid count and owner teardown. WORLD boundary startup/travel/fade tests pass,
and Vita compile/link/SELF/VPK packaging passed. These tests mock native draw
services: actual destination silhouettes, placement, sprite layers and cost
still need hardware acceptance. Camp crash and Garil live travel remain open.

### Native WORLD cloud palette update — 2026-11-04

Restored WORLD060569E2..06056A98 in the environment owner. Native signed
level+68 initializes to-1, rises to32, and applies factor(level>>1)+16 to
16 RGB555 colors from0605911C. Channels divide by32 with truncation, bit15
is set, and32 big-endian bytes upload through asyncDmaCopy to CRAM0. Unchanged
endpoints do no color reads or upload. Native flag+6D bit0 reverses the ramp;
the helper preserves that contract, but does not invent a camera/action flag
producer. Current ordinary environment starts with flags0 as before. Other
environment flag producers, destination tasks and live route acceptance remain
open. This is not a change to the accepted cloud blending/compositor.

Original-disc instruction/literal evidence and production host arithmetic pass,
including both ramp directions/endpoints and all65536 source words at33 levels
(2162688 combinations). Vita compile/link/SELF/VPK packaging passed;
visual entry-ramp acceptance remains hardware-only. Normal steady-state palette
is unchanged from the authored source after level32. No speedup claim is made.

### Cainus arrival-to-Garil unlock audit — 2026-11-04

The original WORLD entry6 gate006C is precisely bit13*8+4, already set by
the restored status54 handler (MAIN06027C92..06027C9A, mask08). Therefore
normal Cainus arrival opens Garil before camp gameplay; do not invent a camp
completion unlock or force availability. The movie-exit fixture now pins the
WORLD gate against this mutation and executes the production handler with the
gate initially clear for256 surrounding byte patterns, checking all unrelated
bytes. This proves the adapter's unlock connection, not successful camp startup
or live Garil travel. Both still require device evidence.

### Original bird gate correction — 2026-11-04

The suspected missing unlock is a translated gate error, not evidence that
WORLD should force a new flag. Original FLD_A3 initializers0605B1B4 and0605B504
load byte0604A402 through literals0605B32C/0605B680 and mask06042F1A through
0605B330/0605B684. MAIN's mask byte is02, i.e. MSB-first bit0A*8+6, NOT the
upstream C++ bit0A*8+1/mask40. Both TST/BFS sequences disable the target only
when02 is absent. Captain progression already sets bit0A*8+6.

The generated-source adapter corrects exactly these two checks, preserving
extern/Azel, callback/state behavior, and all story bytes. No unlock is forced.
tests/a3_bird_gate_test.ps1 pins both original literal/instruction sequences,
the mask byte, both generated guards and all256 input-byte states. Host evidence
passes; native bird highlighting/nest travel and D Unit01 still require hardware.
The separate nest-exit gate is unchanged. Camp crash still needs its matching
dump and unstripped ELF; this correction does not claim to fix that crash.

### 21-00 hardware: clouds accepted; camp startup crash — 2026-11-04

User confirms cloud blending fixed. New capture/log:
D:/Users/Noradninja/Videos/Lagi/2026-11-04 21-00-06 - Lagi - Lagi/.
The Cainus route now dispatches54, plays EVT016_1.CPK, exits54, loads
TWN_CAMP.PRG, starts music64/CAMPBGM and reaches status55/mode2. Native actor
draws/submissions and model texture uploads occur before the log stops. This
proves the movie-to-camp handoff is connected, NOT that camp is playable.
The log alone cannot identify the faulting instruction or distinguish a
renderer/CPU/resource failure at that point. Do not patch a guessed cause.

Video error screen says Saved Core File Succeeded, naming
ux0:data/psp2core-1793844053-0x0019d82f9b-eboot.bin.psp2dmp. It was not in the
capture directory or Downloads when checked. Asked for that file, if present,
and the matching unstripped lagi.velf. Do not substitute a later ELF for the
tested binary. There is no verified complete dump/symbolized fault yet.

This log still reports specialized8bit16 and reason1 format rejection on
WORLD's four-bit RBG path. It does not establish a hardware result for the
new098e06d four-bit/eight-page optimization. Performance remains open.

Additional report: on returning to the first flight area, the bird cannot be
highlighted for Conana's Nest/D Unit01. Upstream o_fld_a3_1.cpp creates the
bird LCS target and disables it when getBit(0xA*8+1), index0x51/byte0A mask40,
is unset. The separate nest-exit target checks0x91*8+4 plus its position zone.
The correct story-flag producer and runtime LCS state are not yet verified;
do not force either flag or conflate the exit-zone gate with bird targeting.

### Exact 4-bit RBG decoded-page performance path — 2026-11-04

Continue from hardware checkpointeeccc31 without folding new timing claims
into that package. WORLD's CHSZ16/CHCN0 format previously rejected the decoded
page cache and ran the raw per-fragment name/character/palette decoder. Its
authored plane list593D0 also contains EIGHT distinct pages, exceeding the old
four-page capacity even after adding4-bit format eligibility.

The shared resource decoder now handles4-bit and8-bit one-word flip-enabled
pages, including exact nibble selection, supplementary palette bits, transparent
dot0/TPON, RAMCTL access, dependency tracking and format-only invalidation.
The bounded atlas becomes1024x2048/eight slots (8MiB instead of4MiB); per-plane
slot packing uses three bits. Larger layouts or allocation failure retain the
complete raw route, never discard pages. WORLD's real eight-page list is pinned
in the disc evidence test and exercised by the production cache-service fixture.

Normal cached GPU sampling retains live coefficients, transform, windows,
priorities, and CRAM/CAOS. Decoded pages store palette indices, so cloud palette
animation does not rebuild/upload megabytes. OVPNR remains a live raw character
sample with the same exact4-/8-bit format rules. No scene-specific placement,
cloud approximation, extra native background layer or debug mode is introduced.

Host native-oracle tests cover33554432 four-bit page samples (all flip/palette
combinations across selectedSCN/CAOS states), every four-bit OVPNR word, existing
8-bit parity, all4096 packed page-slot values and transparency/invalidation.
Compiler reflection, renderer-source binding, page-service capacity/allocation
fallback, frontend and generic/byte/page/row switching fixtures pass. Vita
compile/link and SELF/VPK packaging pass. Hardware
output and speedup remain unproven until a capture of this final tree; do not
claim that this alone meets33ms. Missing destination meshes, native palette
motion and remaining WORLD/Garil lifecycle work remain active.

### Native Cainus movie-to-camp exit connected — 2026-11-04

The ordinary WORLD record4 requests status54; COMMON maps it to movie entry4.
Original MAIN switch slot54 (27AAC+(54-1)*2) resolves to27C7A: story byte4 OR1,
byte13 ANDDF then OR08 and OR10, then setNextGameStatus55. COMMON55 maps to
mode2/town pair1, whose overlay name resolves toTWN_CAMP.PRG (entry1).
The generated module-manager switch lacked54 and fell through its incomplete
default; no pending status then selects status0/movie0. This explains the
reported movie replay/skip loop, rather than a WORLD destination-name error.

Added only the recovered54 handler, preserving MSB-first native story-bit
services and pending-status protection. It is materialized into the generated
Vita copy; extern/Azel stays unchanged. Fixture checks the original jump slot,
instruction stores/branches, actual bit-mask bytes, COMMON status/pair/name,
and production adapter mutations over256 initial values plus pending-request
and unrelated-state guards. Runtime movie completion and skipping share this
exit path. Camp loading/playability and subsequent WORLD/Garil progression
still need device validation; this does not claim the whole route is complete.

### User acceptance and left-edge WORLD control — 2026-11-04

17-48 user confirms camera, names, terrain and selector meshes. Keep these
accepted producers intact. FPS remains part of the active objective (not
deferred cleanup), along with cloud/sky/UI correction and destination meshes.
Village of Canus selection reaches the expected cinematics, but completion
OR skipping loops to the intro instead of camp. Trace the cinematic's native
exit/status and camp dispatch; do not substitute a forced destination.

User additionally requests the upper-left WORLD control aligned to screen
left like the radar. Native panel0 explicitly tags its emitted command and
authored left origin. Per-frame capture preserves/clears this ownership and
Neptune translates that rectangle to NDC left=-1. Size, aspect, Y, native
animation, story gates, texels and the other panel/radar are unchanged; this
is a requested presentation adjustment, not a source gameplay change.
Host panel tests check producer tagging plus edge/width invariants. Device
edge placement awaits the next combined hardware capture.

### 17-48 hardware result and missing native color initializer — 2026-11-04

User accepts camera, names, terrain and player-selector meshes. Do not retune
those. Clouds blend incorrectly, sky mapping/UI layering need correction,
and destination meshes remain missing. Log has active type0 RBG resolve,
CCCTL0010/SPCTL0020/CCRR0000, 777 polygons; 12 WORLD samples give upper-middle
render45817us, CPU9491us, finish34396us. These are ordinary non-serialized
samples, not isolated GPU pass timings. No performance acceptance.

Tracing the original initializer beyond the previously ported end discovers
the missing 0605681C..568BC block. Descriptor59440 is sprite CCEN=1 (MAIN
344C0 -> 3461E sets CCCTL40), then WORLD selects additive CCCTL100, sprite
type3/priority-equals3, CCRSA180D, CCRSB/C/D0, CCRR16. Thus the expected final
state is CCCTL0150/SPCTL1323 after reinit, not the incomplete type0 state seen
on hardware. PRISA is also corrected from0404 to native0604. This supersedes
earlier descriptions treating observed type0/ratio state as native intent.

The three-source shader now supports native additive AND ratio calculation
for the winning RBG0 or eligible VDP1 source, always against the next raw
source, with native equal-priority ties and completed-image UI masking.
Existing flight shader remains separate. Production Cg host coverage expands
to524288 cases; native register writes and actual source literals are pinned.

Sky threshold is236 at06056EB2, not196. The previous evidence fixture checked
C4 at06056EAE, a camera-field offset, rather than resolving the load at56E9E.
That fixture could pass while proving the wrong literal. Fixed the producer,
oracle and PC-relative load binding. This is a specific NBG0 horizon correction,
not a claim that all sky mapping is accepted. Palette-motion recovery and
missing destination-model producers remain open. Hardware for the final
corrected tree is still required;17-48 cannot validate these later changes.

### WORLD native-priority cloud resolve connected — 2026-11-04

The completed-VDP1 compositor now also accepts the register-defined type0
state with RBG0 ratio calculation (CCCTL0010), opaque NBG0, and optional
NBG3 strictly above both backgrounds. It compares VDP1/RBG0/NBG0 per pixel,
uses the next RAW visible source under RBG0, applies native CCRR with RGB555
integer weighting/quantization, and falls through holes to native BACK.
Equal priorities follow VDP1 > RBG0 > NBG0, corroborated by the local Yabause
Titan priority sorter. RBG0 priority3/5 comes from live PRIR, not a WORLD rule.
No authored placement, cloud suppression, geometry or camera hack is added.

The existing resolved NBG0 texture supplies the third sampler source; no new
surface or raw-VRAM pixel loop is added. Both backgrounds are omitted from
the VDP1 target and composed once. Foreground VDP1 commands join the completed
image before resolve; NBG3 follows with the existing completed-image priority
mask (native bank2 priority7 wins its tie against NBG3 priority7). WORLD uses a separate
fragment program so the accepted type3 flight shader gains no branches or
samplers. Special-function NBG0/RBG0 priority/color modes, other layer sets,
sprite windows, extended/destination-alpha calculation and non-top NBG3 are
rejected rather than silently approximated. SFPRMD/SFCCMD are frame captured
for that support predicate, with bounded activation logging.

Type0 metadata is now used by native indexed-texture decoding. A change
between type0 and the existing type3 encoding invalidates model and UI cached
payloads on the render thread, even without a VRAM/CRAM write. Register-only
priority/ratio changes do not force texture decoding. In-game resolved NBG0
sampling is point-filtered, matching the existing RBG0 background policy.

The host fixture includes the production Cg shader with only semantic labels
removed, checks 131072 priority/presence/ratio cases against an independent
top/second-source sort and RGB555 oracle, checks rejection states, compiles
with psp2cgc and verifies all sampler/uniform bindings. Existing type3 lookup,
sprite selection and UI priority tests pass. Vita compile/link/SELF/VPK passed;
device cloud pixels/order, corrected camera and WORLD performance are NOT yet
accepted. One combined hardware checkpoint should cover WORLD entry/rotation,
clouds both in front/behind the terrain, flight water/cinematic regression,
selection/return, and the ordinary non-serialized timing log. Missing location
model producers and WORLD graphics cost remain separate open items.

### Type-0 selector contract covered — 2026-11-04

Added a separate type-0 indexed-pixel metadata encoder (priority bits14..15,
ratio bits11..13), and taught the register lookup to retain all eight CCRS
selectors for type0. Exhaustive word coverage checks selector round-trips and
lookup results; existing type3 lookup parity remains unchanged. The type3
fixture now explicitly sets SPCTL's type bits instead of accidentally using0.
The local Yabause Vdp1GetSpritePixelInfo definition corroborates this layout;
Azel renderer.cpp's simplified priority helper does not implement it correctly.

This is NOT wired to texture production yet: changing cached metadata without
a matching WORLD compositor/cache-format boundary would regress rendering.
No new hardware acceptance or cloud-ordering fix is claimed. Next: resolve
NBG0/RBG0/completed VDP1 top and second sources using native priorities/CCRR,
then switch type0 production with texture-cache invalidation. Missing location
model producers and the measured WORLD graphics cost remain open.

### WORLD cloud composition state gap — 2026-11-04

WORLD uses sprite type 0, CCCTL0010 (RBG0 calculation, not sprite calculation),
NBG0 underneath, and RBG0 priority3/5 relative to VDP1 priority4. The current
type-3 compositor's support predicate rejects this state; its alternative
background-before-world route cannot implement the priority5 cloud foreground.
Enabling type3 blindly or merely moving clouds last would be incorrect: native
RBG0 calculation also needs the next eligible source and its CCRR ratio.

CCRR was entirely absent from Lagi's published composition state. It is now
captured as rbgRatio from the same live register snapshot as CCCTL/PRIR/CCRS,
copied through the existing frame publication, and included in the bounded
transition log. Tests cover all 65536 register words / low-five-bit ratios and
the production capture/publication wiring. This is prerequisite data capture,
NOT an enabled new compositor or a cloud-ordering fix. Type0 selector metadata,
NBG0/RBG0/VDP1 top/second-source resolution and RGB555 blend parity remain open.
Keep this work separate from the accepted flight/water type3 compositor.

### Native WORLD camera pitch arithmetic corrected — 2026-11-04

The 16-03-03 capture confirms visible ground but excessive camera steepness,
clouds composed behind the world, absent location structures and WORLD render
samples around 38..39 ms. The four base-list entries resolve to four models /
514 quads in the original bundle; the device's total rises from 263 to 777,
confirming this producer is live. Original-asset hierarchy/pose/vertex/quad
validation is now covered, separately from VDP2 background-cell tests.

Original camera 06054AE0/EC loads MAIN 0603564E, NOT ordinary multiply
06035644. 3564E produces low32((signed64(a)*b)>>12), using MACH<<20 OR
MACL>>12. The adapter mistakenly used MTH_Mul's >>16 before native SHLL4,
sqrt_F and SHAR4. For in-range vectors this shrinks horizontal length by four
and gives an excessively steep pitch. Restored the native >>12 squares,
wrapping 32-bit addition/shift and existing square-root/angle services.

Fixtures now check the original callee/shift instructions and actual atan2
arguments for axis-aligned and signed 3/4/5 horizontal triangles. The previous
fixture mocked atan2 and did not assert its pitch arguments, so it missed this.
Do not claim earlier broad camera parity tests proved the pitch correct.
This changes no authored camera target/offset, FOV, mesh, cloud ordering or
location visibility gate. Camera pixels and performance require hardware;
cloud composition and missing location producers remain separate work.

### Native story-panel sprite producer connected — 2026-11-04

WORLD 0605738C..574E2 now emits its two normal-sprite panels through native
VDP1 commands using the copied WORLDMAP allocation's texture base, authored
source-offset/size/placement tables at 06059BE8/F0/F4, color banks 2200/2300,
CTRL1000, PMOD00A0 and native depth0199. Story-dependent eligibility remains
the recovered 06055772 selector. Ordinary/fleet state drives the original
0..96 two-pixel slide; selected frame state follows native 1..10 wrap behavior.
Map-table re-entry resets the panel state alongside destination-message state.

Production host tests cover both descriptors, actual packet counters/depth,
bundle-relative sources, both slide axes, selected-frame wrap and story hiding.
Boundary fixtures pass. No new render modes, generated artwork, generic plaque
or replacement font was introduced. Camera action-selection triggers remain
unconnected, so panels are submitted in their ordinary unselected state until
that producer is ported. This is separate from ground mesh acceptance and does
not prove these are the particular missing name plaques in the Saturn capture.

### Native ground-task back screen — 2026-11-04

Recovered the remaining initialization side effect at 06055740..55770:
write color B1F3 to VDP2 VRAM 7FFFE, then preserve BKTA upper bits and set
its low address field to 3FFFF. The boundary now runs this initializer after
environment graphics setup, matching native environment/ground task order.
MapGround selection/frame reset to -1/0. This replaces the earlier adapter's
retained black back-screen word; it is not another terrain visibility override.

Original store/mask/literal evidence and host tests pin the VRAM word, exact
BKTA address, preserved upper mode bits and state reset. Boundary fixtures
still pass. It does not connect shortcut controls or establish hardware mesh
visibility; the base-mesh device checkpoint remains outstanding.

### Native optional map pose sequence consumer — 2026-11-04

The remaining 06055972..C0 consumer is connected behind MapGround's native
selected=-1/frame=0 initial state. For an active selection, the retail
060558F6 selector uses the recovered 06055772 story priority, reads the
descriptor/pose tables from 06058B24, selects the sequence byte, and submits
the corresponding signed hierarchy/pose pair after native +5000 Y translation.
One sequence entry advances per Draw; its last frame holds, not loops.
The debug-only pad-mode-7 keyboard preview in 06055834 is not introduced.

The WORLD camera action producer has not yet been connected to selected;
ordinary startup therefore remains the base-list-only checkpoint. Do not
claim optional animations or shortcut travel are live from this consumer.
Tests cover base+optional source order, nonmonotonic pose sequence, final hold,
default inactivity, matrix balance and original consumer instructions. Native
hierarchy renderer is mocked in the host fixture; hardware remains necessary.

### Missing WORLD base meshes connected — 2026-11-04

The 15-48-46 hardware result confirms correct destination glyphs and visible
VDP2 clouds with RAMCTL=13B4, but only dragon/shadow/indicator wires. Native
root 060540BE..C8 also creates a copied-bundle task via 060559D0, Draw
06055924. That mesh producer was absent from Lagi's live boundary.

The base part now traverses WORLD 0605881C's pointer/count record in source
order, reads signed hierarchy/pose slot pairs, and invokes the existing native
LCSItemBox_DrawType0Sub0 hierarchy service (MAIN 060211D2). This service's name
does not make it item-specific: it resolves the original bundle hierarchy and
static bone pose, recursively transforms nodes and calls addObjectToDrawList.
Submissions run in the existing live view-relative scope between the indicator
and arrival dragon. The task's authored initial translation and rotations are
zero; the base path inherits the camera and preserves the matrix stack.

This is the actual static-list producer, not a reconstructed map mesh or a
VDP2 replacement. The optional animated hierarchy branch 06055972..C0 and its
selection/control producer remain open; do not claim the whole task complete.
Original instruction/literal tests, production list-order/ownership fixture
and WORLD boundary fixture pass. Hardware visibility/performance remain pending.

Correction to earlier terrain terminology: the bank and generic-cell fixtures
validate VDP2 background resources (now visibly clouds), NOT the missing
hierarchical ground meshes. Their passing results never proved mesh presence.
Keep that distinction when interpreting earlier diagnostic entries below.

### Generic 4bpp shader cell parity — 2026-11-04

The terrain asset fixture now extracts and host-compiles the production
selectRbg0Plane, rbgBankReadable and generic sampleRbg0Cell functions from
vdp2_rbg0_f.cg. Against original WORLD plane/name/character/palette data,
260864 texels (every texel of all 1019 distinct patterns) match independent
integer 4bpp cell addressing, X/Y flips, transparent zero and palette words.
No production shader change is justified by this comparison.

Scope: host adapters supply raw byte/BE16 reads and compare color words before
RGB channel conversion. This does not execute SGX normalized texture reads,
rotation/coefficient projection, windows, blending or framebuffer composition.
The earlier general statement that 4bpp parity was entirely untested is thus
superseded only for the cell-addressing/selection portion. Missing live terrain
remains unaccepted pending the corrected bank setup's device result.

### Original-disc terrain asset validation — 2026-11-04

world_map_terrain_assets_test reads WORLD.PRG, FRS_WLD.SCB and FRS_WLD.PNB
directly through the MODE1/2352 ISO directory. It stages the same character,
pattern-name and four palette ranges as the adapter, then follows all sixteen
authored plane addresses with WORLD's 16x16, 4bpp, one-word/CNSM0/SCN8 format.
The supplied Disc 1 contains 1019 distinct patterns and 177735 nonzero texels
whose authored palette colors are nonblack. Production bank permissions reject
all 1019 character patterns under 1380 and permit all under 13B4. All referenced
name/character spans are within the loaded assets. No game bytes are retained
as test artifacts, modified, generated or committed.

This establishes populated, in-range map assets and the captured bank-denial
mechanism. It does NOT validate live palette DMA completion, coefficient
projection, windows, camera, 4bpp fragment-shader parity or final GPU pixels.
Decoded-page acceleration is 8bpp-specific; WORLD's 4bpp terrain must continue
through the generic native-format shader rather than being forced into that
cache. Device validation of the corrected bank setup remains necessary.

### Missing terrain priority / bank denial regression — 2026-11-04

Missing WORLD terrain remains the primary visual blocker; do not divert the
next live change into panels. The unfinished panel integration was removed,
leaving only the previously committed selector helper. No user files removed.

The captured 1380 setting permits the WORLD name plane at 60000 (role 2)
but denies character data at 40000 (role 3) AND coefficients at 20000 (role 1).
Authored 13B4 permits all three. rbg_bank_access_test now explicitly pins this
WORLD distinction, including an unchanged-VRAM register-only transition to
1380 producing an empty decoded page and restoration to 13B4 rebuilding pixels.
This is direct evidence for a terrain-data rejection mechanism, not a complete
hardware fix claim. Neptune's bank checks must remain intact; do not force
bank access or add replacement terrain geometry to hide bad native setup.

### Hardware checkpoint 15-30-57 — 2026-11-04

Capture/log at Videos/Lagi/2026-11-04 15-30-57 - Lagi - Lagi confirms
the performance restoration: decodedPages=1, coefficientRows=1, compositor=1,
RBG0PageCache active=1 and RBG0CoefficientRows active=1 reason=0. Serialized
GPU timing remains off. Across 61 completed windows / 7320 frames, 419 exceed
30 ms and 51 exceed 33333 us; 306 presentation intervals exceed two vblanks.
RBG-enabled sampled median render is 26121.5 us, final completion wait
14361 us. Prior capture sampled median was 30619.5 / 20966.5 us respectively;
different routes/workloads preclude controlled per-pass attribution. This is
substantial recovery, not proof of an all-frame 33 ms ceiling. Cold page fills,
scene transitions and menus must remain separated from steady rendering.

Event logs complete confirmation/preparation/arrival/dispatch for selection 3
(status53) and selection 1 (status51). Video shows return to the canyon field
and entry into the excavation town. Neither proves the Garil route.

Crucially WORLD still logs RAMCTL=1380 in this capture. Therefore it does not
exercise the 9471ebf B4 bank-role correction. The mixed-name visual symptom
also remains, but do not attribute it to a failed e50cb44 fix without matching
the installed package identity. Newer visual corrections remain unaccepted.
Do not introduce another camera/background workaround from this older visual
baseline. The current packaged runtime includes the separate UI-write and
bank-role corrections; the latest source-only panel selector changes no pixels.

### Camera / missing UI source audit — 2026-11-04

Do not compensate the apparent shadow-focused view by aiming selection camera
state 1 at arrivalPosition: the native display producer targets the destination
marker, while arrival Init places the dragon A000 above that destination.
WORLD 060556DA checks camera Y at display+B0 against 64000, then passes the
arrival child's +8 position, +14 rotation, resident dragon model/shadow indices
and zero shadow height to MAIN 06009BB6. The current arrival adapter uses that
same contract. The shared native service draws both flattened shadow and body;
no evidence found here supports suppressing the shadow or offsetting the camera.
Remaining camera acceptance must compare the restored terrain and native
camera/view bridge, not assume the target should be the airborne dragon.

A distinct unported UI producer exists at WORLD 0605738C..060574E2.
It draws two animated normal sprites (CTRL=1000, PMOD=00A0), with color banks
2200 + panel*100, source-offset arrays at 06059BE8, sizes at 06059BF0 and
placement records at 06059BF4. Its animation/visibility decision calls
06055772. Follow-up resolved 0604A3F8 as mainGameState.bitField and
06042F14 as bitMasks (80,40,20,10,08,04,02,01), not input/configuration.
These are story-dependent panels, not proof of a destination-name background.
The exact priority selector is staged in world_map_panels.h, with all 1024
relevant story-bit combinations tested for both panels. It is not live yet;
resource ownership, animation control writes and draw scheduling remain open.
Native placement slides by two pixels, bounded 0..96; selected animation
increments by its signed direction and uses frames 1..10. Packet depth uses
0199 times oneOverFarClip. Recover the native owning task's initializer,
resource base, control fields and scheduling before enabling this routine;
do not synthesize a generic plaque behind the already-ported glyph task.

### WORLD rotation VRAM bank roles — 2026-11-04

Original WORLD 060566B8 loads the word at 0605677A (00B4), masks the
pending RAMCTL with FF00 and ORs B4 before storing it at 060566C4.
The adapter incorrectly used 80, conflating this bank-role write with the
separate 0080 argument to setupVdp2Table at 060566E8. Restored B4 while
preserving RAMCTL's high byte. This is an authored setup correction, not a
renderer bypass or a forced visible background. The evidence fixture now
checks the instruction, literal, store and production assignment together.
The separate coefficient-table argument remains 80. Black-map resolution,
clouds, camera targeting and final pixels still require hardware validation.

### Live UI texture writes — 2026-11-04

Tracing overlapping WORLD names found a shared renderer cache defect: native
sprite text correctly reuses VDP1 glyph storage at 7B600, but UI descriptor-cache
hits ignored published pixel writes. Only the 3D texture cache consumed those
dependency notifications. Consequently a new destination could show letters
decoded for a previous name despite correct native string/child selection.

UI entries now retain a dirty flag for overlapping image/LUT writes or dependent
CRAM writes. The next draw decodes current bytes into the existing GPU storage;
only successful refresh clears the flag. Unaffected descriptors remain cached.
Invalidation stays on the render thread and uses existing bounded write-block
snapshots; no per-frame glyph hashing, new allocations per rewrite, string
replacement or WORLD-specific renderer exception is introduced. The existing
palette-refresh profiling count includes these content refreshes as well.

Dependency fixtures cover WORLD's reused glyph range, unaffected addresses,
native color-bank masking, unrelated palette writes and missing-range fallback.
This does not resolve absent plaques, black WORLD environment or camera targeting;
their causes remain separate. Device pixels remain an acceptance gate.

### Restore background optimization profile — 2026-11-04

The 13-57-01 hardware capture confirms restored water but sustained deadline
misses: 2918/4800 completed renderer-window frames exceed 30 ms and 1780/4800
presentation intervals exceed two vblanks. RBG-enabled ScenePerf samples have
median render 30619.5 us, CPU preparation 7708 us and final graphics completion
wait 20966.5 us. These are sampled overlapping stages, not isolated GPU passes.
WORLD also slows with sprite composition inactive; do not blame water alone.

The explicit world_garil profile now enables LAGI_RBG_DECODED_PAGES and
LAGI_RBG_COEFFICIENT_ROWS, matching the previously exercised background paths.
Water composition remains ON, serialized GPU timing and motion tracing OFF.
Unsupported layouts and precision-ambiguous coefficient tables retain their
existing raw native decoding path. No shader, visibility, native ownership,
camera, label or story-state changes are part of this checkpoint.

Production page-service and exhaustive/native-oracle coefficient-row fixtures
pass. Hardware performance and pixels require a fresh capture of this profile;
look for decodedPages=1, coefficientRows=1 and the coefficient activation/fallback
marker. Keep cold page fills separate from warm throughput. WORLD's black
environment, apparent shadow-focused camera, overlapping name glyphs and absent
plaques remain open; previous-area dispatches 0 and 3 were observed, not Garil.

### Garil dragon hide/show actions — 2026-11-04

A5-owned `0607C82A` and `0607C86C` now set/clear the native combined
`m249_noCollisionAndHideDragon` byte for the normal null-light-wing path.
Original instructions then call MAIN `0600AE5A/0600AE4C` to disable/restore
the light-wing child's Draw callback; those services are no-ops for null.
Because that effect's factory is still unported, a non-null child declines the
binding before the flag changes. No light-wing update is silently skipped,
and no renderer-owned visibility override is introduced.

Eight authored opcode-14 sites are checked against the original instructions
and callback literals. Production fixtures verify exact byte values, foreign
owner isolation, unchanged unrelated state and no partial mutation for a live
unsupported effect. Vita compile/link and SELF/VPK packaging pass. Device
visibility, collision and Garil progression remain unverified.

Nine native addresses / 27 sites in the structural inventory now have owned
bindings for the supported early-game configuration. Further inspection also
corrects the remaining callee's description: `06054DCC` tail-calls `060703E4`
with arguments (10hex,90hex), which schedules **battle loading**, not an
ordinary field script. Its task table at `0609F308` contains native battle
loading Init/Draw/Delete callbacks; its delayed task waits for field status
bits to clear. Do not bind it to `startFieldScript` or assume the tutorial
battle shortcut has identical ownership/asset semantics. That battle path,
live light-wing effects, hardware WORLD travel/performance and Garil
entry/control/return remain open.

### Garil choice opcode / radar-data classification — 2026-11-04

Corrected the earlier structural-audit diagnosis: table entries 16/17/18hex
(`06061897`, `060618C5`, `0606190D`) are radar encounter lists, not executable
script roots. Original subfields pass those selectors to `0607A9A0`, which
calls `06070D94` to consume marker 7F and aligned 20-byte records until END.
The audit now traverses those three roots as metadata (2/3/3 records), never
as VM instructions. No runtime skip-7F workaround was added.

The fourth path genuinely uses missing VM opcode 30 at `060619CC`.
Original dispatch table entry `06070652` targets `06070B4C`: it creates the
existing MAIN `0601CB4E` dialog with the signed count unchanged (opcode 31
negates it). A zero count continues immediately; a live dialog yields at the
opcode until status 4; completion advances past the count and, only for a
positive count, the aligned choice-pointer array. The output result is kept.
This action is now connected at the shared VM boundary for the A5 owner only,
using the native dialog task, not a replacement prompt or new menu mode.
Foreign-overlay opcode 30 remains explicitly unsupported.

Original opcode/metadata instructions and production fixtures cover sign,
all operand alignments, zero/positive/negative counts, native factory binding,
busy/completed phases, failed creation retry and owner isolation. Native dialog
input/drawing is mocked there. Vita compile/link and SELF/VPK packaging pass.
The corrected structural inventory has 39 table entries (36 executable roots,
three metadata roots), 1457 visited VM positions, 28 native-call sites at ten
addresses, and zero undecoded structural paths. This supersedes earlier notes
claiming four unsupported opcode paths; it is not VM execution, a proof that
all callees work, or hardware acceptance.

Seven known native addresses / 19 sites have owned bindings for the early-game
configuration. Scheduling `06054DCC` and hide/light-wing `0607C82A/86C` still
need recovery. Non-null light-wing placement remains unsupported. Actual WORLD
travel, Garil entry/control/return and frame-time acceptance remain open.

### Garil authored placement / direct camera reset — 2026-11-04

A5-owned `0605C020/54` actions now read their original position/rotation
literals from FLD_A5.PRG and port `0607C584`'s state changes: dragon position
and angles, rider rotation vector at +18 when present, native rotation-matrix
producer and the active camera's yaw. Then `06069AE8` resets follow-camera
slot zero, which is not necessarily the active slot. The existing native
altitude/config producer is exposed through a guarded generated-source wrapper;
the reset copies its distance, normalizes and bounds pitch, and computes the
fixed-point camera offset/position. It does not run the ordinary spring update,
clear impulses, blend a camera or substitute a guessed view.

MAIN `0600AE68` also invalidates a live light-wing task during placement.
That factory is still unported. A non-null light-wing task therefore declines
the binding **before any state mutation**, rather than silently skipping its
required effect; this path is not claimed supported. The normal early-game
null-light-wing path is implemented. No animation-table rebinding or upstream
edits are made.

Original instruction/literal checks and production fixtures cover both authored
locations, null/foreign owner guards, unsupported-effect isolation, rider vector
bounds, matrix/camera order, distinct active/slot-zero cameras, pitch clamps,
distance and preservation of nonzero springs/impulses. Native altitude/trig
services are mocked. Vita compile/link and SELF/VPK packaging pass. This is not
on-device camera or Garil entry acceptance.

This supersedes the placement-pending note below for the early-game path.
Seven native addresses / 19 sites in the partial structural audit now have
owned bindings. Scheduling, hide/light-wing support, undecoded script paths,
WORLD hardware acceptance, and actual Garil entry/control/return remain open.

### Garil native cutscene-state actions — 2026-11-04

The zero-argument shared VM boundary now resolves three additional actions
only for the actual A5 file owner: `060728E0` clears script +5C, `060728F8`
sets it to 1, and `060728A4` completes the active cutscene only when the field
and child exist and +5C is zero. All eleven recovered sites use ordinary
opcode 14. Foreign files, unsupported addresses and the shared animation-data
binding are unchanged.

Completion follows original `06071A36`: mark the child finished, clear the
script child and +5C, then preserve camera tracking when +78 is nonzero;
otherwise choose the native restore/no-restore camera service from child flag
2. The native first flags word belongs to distinct translated C++ task types.
The adapter uses the actual `s_cutsceneTask`, `s_cutsceneTask2` or
`s_cutsceneTask3` type, not the upstream unconditional task-2 cast. An unknown
child type leaves state untouched and declines the binding rather than
reporting successful completion.

Original instruction checks and production fixtures cover both state writes,
guarded completion, typed retirement, tracking preservation, both restore
branches, foreign dispatch and unknown-child isolation. Native camera/fade
services are mocked in these fixtures. Vita compile/link and SELF/VPK pass;
live A5 cutscene behavior is not hardware-accepted.

This supersedes the pending list below for these three addresses. Five of the
ten addresses in the partial structural inventory now have A5-owned bindings
(17 of 28 sites); four undecoded paths still make that inventory incomplete.
Placement actions `0605C020/54` were inspected but deliberately not bound:
their native placement/rotation helper also updates rider state, the light-wing
task and the direct camera reset. Existing translated helper stubs are not
proof of those semantics. Scheduling, hide/light-wing, placement/camera and
undecoded script paths still require recovery, followed by actual Garil
entry/control/return testing.

### Owned Garil script fade actions — 2026-11-04

The shared field VM previously dispatched all A5 native calls through the
inherited A3 owner. The generated one-argument boundary now first resolves the
two recovered A5 fade actions only when the target's actual file owner is
`gFLD_A5`: out `0606FA5C`, in `0606FAB4`. Foreign files, unrelated addresses
and the zero-argument dispatcher are unchanged. No speculative global overlay
or dragon-animation table rebinding is performed, and `extern/Azel` is intact.

Both native functions compare sign-extended fade bytes, set both CLOFSL buffers
to 0010 when that guard passes, and operate on both fade channels with the
low-32-bit doubled authored duration. Fade out starts at each channel's own
current converted color; fade in starts black and targets signed native +48.
The six recovered call sites are ordinary opcode-14 actions, not polling calls.
Production fixtures cover ownership isolation, both channels/order/colors,
signed-byte boundary cases and duration wrapping. Original A5 instructions and
all six sites are checked read-only. Vita compile/link and SELF/VPK pass.

`tools/audit_garil_scripts.ps1 -DiscImage <Disc1.bin>` structurally traverses
the original 39-entry A5 table with explicit operands, branches, call
continuations and bounds. It is an audit tool, not a scanner in the runtime or
a replacement interpreter. The current traversal visits 1457 instructions,
finds 28 native-call sites at ten addresses, and stops four paths it cannot
decode: entries `06061897`, `060618C5`, `0606190D` begin with 7F; `060619CC`
uses opcode 30. Therefore this is an incomplete inventory, not a claim that
these are every possible A5 native call or that those entrypoints can safely
be skipped.

Other recovered callees still requiring bindings/recovery are `06054DCC`
(native scheduling through `060703E4`), `0605C020/54` (authored dragon position
and camera reset), `060728A4` (guarded cutscene completion), `060728E0/F8`
(script +5C state), and `0607C82A/86C` (dragon hide/collision plus light-wing
Draw callback control). Do not redirect them to Canyon addresses by numerical
similarity or treat unimplemented native services as successful. Garil control,
return/re-entry and all on-device WORLD acceptance remain outstanding.

### WORLD confirmation evidence / Garil entry audit — 2026-11-04

Locked WORLD confirmation now plays native sound 5 (`06058044..48`) instead
of silently ignoring the press. The same original availability guard remains
authoritative. Event-only `[WorldMapTravel]` lines record the pressed selection,
status/type/story gate, unlocked/readiness result, preparation completion and
arrival start before the existing final dispatch event. They do not traverse
additional geometry, run per frame, alter story state or add controls. This
allows one next capture to distinguish rejection, failed preparation, arrival
and final module handoff rather than assuming every stationary selection is
a renderer problem.

Garil data audit also confirms original Disc 1 FLD_A5.PRG at LBA244678,
316576 bytes. Entry `060540AC` supplies its own script table `0609D4A8`;
subfield-0 script 19hex points to `06061955`, a duration-60 location-name
display (opcode 27, string `060655C9`) followed by END. The route fixture now
checks that evidence in addition to WORLD/COMMON routing. It does not execute
A5 or establish playable entry. The compiled A5 backend still has unimplemented
services, and its `gCurrentFieldOverlay = gFLD_A3` / shared animation-table
bindings require recovery rather than a speculative pointer swap. Do not
report the linked backend as complete Garil gameplay.

Boundary tests cover locked sound and unchanged preparation/fade guards;
native instruction and Garil-entry data checks pass. Device acceptance remains
outstanding for the complete accumulated WORLD checkpoint.
Vita executable compile/link and SELF/VPK packaging pass; the travel events
are intended for that next device capture, not claimed device evidence.

### Native WORLD shoulder-button orbit — 2026-11-04

Camera Update `06057DFA..06057E1A` reads the new-button word before camera
state dispatch. Mask 8000 increments display +20C; mask 0800 decrements it.
These are separate signed-byte stores, not held-button motion or a reset on
release. The boundary omitted both operations, leaving the orbit controller
permanently at zero. It now forwards the native button word every update.
The existing display states retain their original -3..3 clamp, 3A41 velocity
acceleration, and 369D0 control gain; entry/return states still reset orbit.
No new mapping, camera formula, or debug control is introduced.

Original-disc checks cover both masks, byte stores and increment/decrement
instructions. Production fixtures cover release, both presses, unrelated
buttons, signed-byte wrapping, and positive/negative clamp/acceleration.
Host checks do not prove native camera feel on hardware.
Display/motion and boundary fixtures pass; Vita executable compile/link and
SELF/VPK packaging pass. This build includes the preceding water-composition,
angle-unit and message-controller corrections, all awaiting device acceptance.

### Native WORLD destination-message cutover — 2026-11-04

The live boundary now uses the previously recovered projection and VDP1
sprite-text services through WORLD's seven-state message controller
(`06057708`), replacing `DestinationName` / `UpdateDestinationName` and the
fixed-row destination fallback completely. The native text window is set once
after loading WORLDMAP.FNT. Location changes retire the old child, clear the
ordinary notice area, retain the selected record's anchor and create its text
child. The original 0085 story condition selects the Stronghold/Camp name;
locked destinations retain the native notice text. No story gate is changed.

The live camera is applied before projecting the anchor. Confirmation captures
that placement and runs `060575D0`'s fixed-point factor/centering calculation
against the original WORLD vector `06059C14` (0,80), preserving raw depth 0333.
Message requests use the original active/queued-mode rule. Map-table re-entry
resets mode 3 directly like the native camera initialization. Owned children are
retired on label replacement; normal parent teardown uses the native task
walker's recursive child deletion rather than dereferencing a retired child.

Original-disc instruction/target checks, 660 label bounds cases, production
message-state fixtures and the boundary camera-before-message binding pass.
Vita compile/link and SELF/VPK packaging pass. Native services remain mocked in
host fixtures: live text pixels, placement, confirmation and repeated re-entry
still need hardware acceptance. This supersedes earlier notes saying the
sprite-text and projection services are not connected; WORLD completion and
Garil progression are still unproven.

### WORLD matrix angle-unit correction — 2026-11-04

Original MAIN `06035E68` begins `SHLR16 R4`, then masks the 12-bit trigonometric
index. Its current-matrix wrapper `06035E64` falls through to that instruction.
WORLD orbit (`060549F0`), arrival displacement (`06055554`), and marker/trail
draw (`06055238`) reference these shifted-angle services. The adapter instead
called integer-angle `rotateMatrixY` / `rotateCurrentMatrixY` with the full
16.16 value. That discarded the meaningful heading bits and used fractional
bits as an angle, affecting orbit, travel displacement, and marker/trail spin.

All four sites now call Azel's existing shifted-angle wrappers. No camera
formula, winding, renderer, destination gate, or speed has been changed.
The production fixtures previously ignored matrix rotation; they now exercise
nonzero quarter-turn orbit and positive/negative arrival displacement, and
check marker/trail shifted-service binding. Original-disc assertions verify
the service instructions and WORLD call-table literals. Those fixtures pass;
hardware camera/animation/travel acceptance is still outstanding.
Vita compile/link and SELF/VPK packaging also pass with the corrected water
composition profile. This is a coherent hardware checkpoint, not proof that
WORLD navigation or the Garil transition is complete.

### Water-only capture / build profile correction — 2026-11-04

The replacement 30.297-second capture is water-only, not a boss/WORLD test.
Its sampled FPS remains 30. Deep Gulch records `CCCTL=0043 SPCTL=1323
BGON=001A`, matching the accepted water composition state. However, the new
`build/world-garil` cache had `LAGI_VDP2_SPRITE_COMPOSITE=OFF`, whereas the
accepted water log records `[VDP2SpriteComposite] active=1`. The earlier WORLD
build instructions omitted this option. This is a concrete configuration
regression, not evidence requiring new water geometry or guessed blending.

Apply the explicit profile when configuring this device-test build:

```powershell
$env:VITASDK='E:\dev\VitaSDK'
$env:PSP2CGC='E:\PSVITA\sdk\host_tools\bin\psp2cgc.exe'
cmake -S . -B build/world-garil -G Ninja -C cmake/world_garil_profile.cmake
cmake --build build/world-garil --parallel 8
```

The profile repairs the compositor setting even in an existing cache, enables
the native WORLD/battle route, and disables serialized GPU timing/motion tracing.
It deliberately does not change the experimental bridge/page/coefficient options.
Startup now reports `spriteComposite` and `decodedPages` alongside the existing
build settings. Water restoration still requires hardware confirmation; this
capture does not answer the boss-cloud or WORLD failures below.

Validation: configuration and generated compiler definitions both select
`LAGI_VDP2_SPRITE_COMPOSITE=1`; the Vita executable links and SELF/VPK packaging
passes. No post-correction hardware result is claimed.

### Hardware regression report / fade-group correction — 2026-11-04

Hardware acceptance **failed**: user reports missing canyon water, cinematic
cloud slowdown, black WORLD environment, wrong camera/indicator behavior,
missing WORLD clouds and no destination transition. Do not treat the earlier
host fixtures/link results as acceptance of any of these behaviors. Label
controller work is deferred while these failures are investigated.

The available `lagi_InGame.log` proves WORLD reaches mode 6, submits 63 native
models / 263 polygons, and enables RBG0/NBG0. It also records `CLOFSL=0010`
while A fades to `(0,0,0)` and B remains `(-256,-256,-256)`. Thus the RBG0
terrain retains fully black offset B despite native submissions. The adapter
omitted WORLD camera state 1's original signed `4C <= 4D` test and clearing of
**both** CLOFSL buffers. The same operation belongs to negative-target return.
`BeginSelectionFadeIn` now restores that native operation at both entry sites;
it does not fabricate geometry, adjust the camera, or disable fade processing.

Original Disc 1 `06057ED0..EE4` anchors and host checks for both buffers and
signed-byte boundary cases pass; Vita executable compile/link passes. Visibility
is not yet hardware-verified, and this does not claim to fix the other failures.
WORLD samples in the available log take about 33–34 ms, with roughly 26–28 ms
in GXM wait and about 6 ms CPU preparation (`gpuSerialized=0`). This is not
evidence that clouds alone cause the cost.

Capture availability at inspection: the requested first Downloads `lagi.log`
is absent. The supplied `Lagi - Lagi.mp4` is 50.048 seconds and starts directly
in WORLD; its opening nine sampled seconds also remain in WORLD, not the
described canyon/cinematic/boss route. `Lagi - InGame.mp4` is 55.573 seconds,
showing flight/menu/WORLD. The 12.367-second Saturn reference shows terrain,
clouds, normal selection and travel. Obtain the intended first log/video before
claiming a canyon-water or boss-cinematic timing diagnosis. Do not repeatedly
request hardware runs for each narrow source correction.

### Native sprite-text consumer — 2026-11-03 (controller cutover still pending)

`lagi_world_map_sprite_text.cpp` ports MAIN `060263D4` creation and `06026316`
Draw as a parent-owned typed task. It uses the existing native text parser and
active font in offscreen row 32, reads cells at VDP2 `7000`/`7080`, strips the
original 12-bit character index, and copies each nonempty glyph's two 32-byte
tiles into WORLD's reserved VDP1 range `7B600..7BFFF`. Blank cells keep their
8-pixel advance without consuming character memory. It clears the scratch
row and restores the same six cursor/window fields saved by the original.
Vita texture invalidation occurs once for the written range, not each frame.

Draw follows the live parent-owned placement and writes original normal-sprite
attributes: CTRL `1000`, PMOD `0080`, COLR `27C0`, SIZE `0110` (8x16).
X adds the glyph advance; Y negates placement plus glyph Y. MAIN `06026382`
multiplies placement's third component by the native one-over-far-clip input
for the packet depth key: that component is **not font scale**. Both context
command and packet cursors/counters advance through the normal native path.

`world_map_sprite_text_test.ps1 -DiscImage <Disc1.bin>` checks original task
and draw/glyph instruction anchors, then the production task with mocked
native services: glyph order, blanks, bitmap bytes, cursor restoration,
palette/size, live placement/depth, full 40-cell range bounds and task release.
Tests pass, and the actual Vita executable compiles/links. Font decoding and
GPU appearance are not proven by those mocks.

This consumer is not live yet: the native WORLD message/confirmation controller
must create/delete these children, update their placement, and perform the
authored center interpolation before the fixed-row implementation is retired.
No new hardware run is needed solely for this inactive consumer checkpoint.

### Native label projection producer — 2026-11-03 (not a live text cutover)

`lagi_world_map_label.cpp` now ports WORLD `060574E4`'s projection through
the existing native current-matrix transform, fixed divider and three-factor
multiply services. The bounds helper subtracts the signed string half-width
and Y offset 3 with low-word wrapping, rejects coordinates outside +/-512
to native offscreen position `(0,-256)`, clamps X sequentially to -160 and
`160 - 2*halfWidth`, and clamps Y to -88..104. Original `MOV #A8` is signed
**-88**, not positive 168. The third task coordinate remains native `0333`;
do not reinterpret it as font scale without tracing its consumer.

Disc 1 instructions, projection-service literals and the label-task creation
literals are pinned in `world_map_label_test.ps1`. The production producer
passes native-service binding checks and 660 independent bounds comparisons;
Vita compile/link passes. This helper is deliberately **not live** yet.
WORLD's current fixed VDP2 row remains until the real consumer is ready.
The authored label creation calls MAIN `060263D4` with VDP1 character memory
`25C7B600`, not `createDisplayFormationNameText`'s VDP2 blue-box task. Port
that sprite-text task and its glyph/resource lifetime before cutting over;
do not substitute a moving VDP2 row or a generic UI font.

No new hardware test is needed for this producer-only checkpoint; the prior
arrival/transition hardware checkpoint is still outstanding. No performance
claim is made without a fresh device log.

### Native arrival dragon animation/draw — 2026-11-03

The WORLD-local arrival child now uses the resident native dragon, loading it
only if absent as the original root does. Init invokes the existing
`setupDragonForTown`, animation zero from that dragon's own offset table/bundle,
`setupModelAnimation`, and the native runtime-delta reset. Update preserves
the separate child curve-frame counter (COMMON `206AC4`, 20-byte dragon rows),
then calls `stepAnimation` and `updateAnimationMatrices` before yaw and motion.
The normal retail curve selector remains zero; no debug curve editor was added.

Draw uses `submitModelAndShadowModelToRendering` with the native main/shadow
indices, the live child position/rotation and shadow height zero. Original
WORLD `060556DA` suppresses it when the display camera Y is greater than
`64000`; the adapter retains that gate, including equality. It does not hide
the dragon simply because movement has not yet begun. No rider or replacement
static model is appended to the map mesh.

`world_map_arrival_test.ps1 -DiscImage <Disc1.bin>` pins original instructions
and service literals, then compiles the production adapter with mocked native
services to check selection, call order, curve cycling and drawing parameters.
The boundary test checks animation-before-heading-before-movement. Both pass;
the actual Vita `build/world-garil` executable target compiles and links.
These are not device animation/texture/performance acceptance.

This is a meaningful hardware checkpoint: build the configured experimental
WORLD profile, enter through Map (and E014 if available), inspect the moving
dragon/shadow, select an ordinarily unlocked destination and return to WORLD.
Try Garil only when the real story gate exposes it; do not edit unlock bits.
Capture the current build identity and `lagi.log`, including selected/status
dispatch and frame timing. Native label placement, fleet-preview control and
the complete Garil field route still remain open. The goal stays active.

### Arrival live-yaw correction — 2026-11-03

Arrival now owns its original rotation vector, initialized with yaw `238E38E`.
WORLD `060555D0` holds that heading inside distance `1000`; `060555E2` eases
it toward the desired yaw through Azel's existing `interpolateRotation`, using
gain `1999`, maximum `38E38E`, and minimum `12345`. This runs in the idle
arrival phase too. Active movement now rotates by the child's **live eased
yaw**, not the desired destination angle. This supersedes the direct-heading
integration in the earlier arrival checkpoint.

Original instructions/literals are pinned in the display evidence fixture.
Host checks verify initialization, hold threshold, exact native service inputs,
readiness gating and live-yaw movement wiring. The actual rotation service is
mocked in those host fixtures; Vita compile/link and hardware behavior are
separate checks. Native arrival animation and its model/shadow draw remain
under recovery, not replaced by a static display model.

### Ordinary/fleet map switching — 2026-11-03

The negative-status authored destination now follows native camera state FF:
clear selection text, confirmation sound, 30-update fade to zero, wait for the
fade to stop, then invoke WORLD `06057CE0` and return through display state 4.
It never prepares files or dispatches a negative game status. Confirmation and
navigation are suppressed while that fade is pending, and return restores the
normal fade/15-update input delay.

The original story gate is byte `1A` mask `02`. The switch toggles only the
authored ordinary/fleet mode bit (`1B:08`), switches the original destination
table/count, and preserves ordinary selection in packed `DE`. Leaving the
fleet table restores that selection and packed route `87`. Native marker
color flag `40` now also follows fleet mode on initial WORLD entry. No story
unlock is fabricated. The display fixture checks the real service in both
directions and the no-gate case; original Disc 1 instructions/table literals
are pinned alongside it. The boundary fixture covers the negative-status
fade wait, input suppression, re-entry delay, and absence of module dispatch.

Host fixtures pass. Hardware visual/behavioral acceptance remains pending;
fleet advance preview/dragon tasks, native labels, and the complete Garil
entry/return route are not claimed complete by this checkpoint.

### Native destination file preparation — 2026-11-03

WORLD confirmation now calls the recovered field/town preparation boundary
before starting arrival or its close-up delay. Native signed preload selectors,
COMMON field definitions (font then PRG), and town-pair/overlay records select
the filenames. Preparation changes no story flags, current field, subfield,
or overlay dispatch pointer. A failed preparation leaves selection active.

`lagi_world_map_travel.cpp` delegates those requests to the Vita file service.
Since the service is synchronous and programs have independent host ownership,
it retains the exact prepared bytes instead of overwriting the live WORLD
program at Saturn `06054000`. Normal `loadFile`/`sSaturnMemoryFile` consumers
take a matching disc/name entry once; preparation alone does not report a
completed destination copy. Failed transactions retain no partial files.
WORLD clears preparation on entry and cancellation/teardown, but transfers
ownership after issuing its native next-status request. A disc change
invalidates retained bytes. There is no per-frame read or background worker.

`world_map_travel_test.ps1` checks native filename selection/order and cache
ownership. `disc_file_preparation_test.ps1` compiles the actual file adapter
and checks font/program consumption, failure, release and completion semantics.
The boundary fixture covers preparation failure and handoff teardown for all
four destination types. These pass, and `build/world-garil` target `lagi`
compiles/links. No SELF/VPK or hardware acceptance is claimed. Native child
visual/animation, name placement, navigation/cancel variants and live Garil
entry/control/return remain open; the goal is not complete.

### Native Garil backend build checkpoint — 2026-11-03

The experimental WORLD/A3-execution configuration now restores the original
`overlayStart_FLD_A5` dispatcher and all 28 native A5 translation units. The
native shared `fieldModelRender.cpp` model/LCS context and
`fieldAnimRingSubTask.cpp` exit animation service are included as dependencies;
no replacement stubs or upstream edits were introduced.

The isolated `build/world-garil` Release executable target `lagi` compiled and
linked successfully. Its ELF contains the A5 entry point and both shared native
services. `tests/world_a5_build_contract_test.ps1` passes for WORLD enabled and
for each disabled WORLD/execution gate; disabled configurations select no A5
modules or dispatcher. The original-disc Garil route fixture also passes.

This supersedes the source-exclusion finding below, not the remaining travel
work. No SELF/VPK, deployment, or hardware acceptance is claimed. Native WORLD
destination preparation, label/child presentation, navigation/cancellation,
field entry/control and return/re-entry still require completion or validation.

### Garil route / downstream backend audit — 2026-11-03

Original Disc 1 WORLD ordinary entry 6 is **Garil Desert**: story gate `006C`,
status `0056`, preload selector 3, type 0. COMMON `212EAC + 56*2` gives mode 3 /
field 3; native field definition `208C58 + 3*20` names `FLD_A5.PRG` and
`FLD_A5.FNT`. Do not confuse the WORLD 0x24-byte record with the 20-byte field
definition or select another desert overlay by filename resemblance.

`tests/world_map_garil_route_test.ps1 -DiscImage <Disc1.bin>` verifies this
complete read-only data chain, including the label, original gate and both asset
names. It passes. It does not change flags, assert that the destination is unlocked,
or prove live travel/player control.

At this audit checkpoint the Vita source selection removed `overlayStart_FLD_A5` from the field
dispatcher and does not compile `field/field_a5` modules. Thus WORLD dispatch
alone cannot finish this goal. Restore the native A5 backend and its shared
dependencies behind the experimental build boundary; do not reroute status 56
to A3, alter story availability, or label an unsupported destination as playable.

WORLD record +4 is now named `preloadIndex`: the original camera passes a
positive signed value to MAIN `06011E0A` for type 0 or `06030100` for types
1/2/3. Original MAIN instructions resolve both file-service calls to
`060100F2` (not the neighboring `0601016C` wrapper). Field preparation uses
20-byte records at COMMON `208C58`, optionally preparing the font at +8 with
destination zero, then the PRG at +4 into Saturn `06054000`, relocation zero.
Town preparation first reads the signed overlay index from the two-byte pair
at COMMON `2166E4`, then resolves the PRG from 16-byte records at `2165D8`,
also targeting `06054000`. The route fixture checks these instructions and
PC-relative literals. The retained-byte Vita preparation service above now
handles the host resource lifetime; native asynchronous GFS scheduling is not
claimed. These preparation calls must not be replaced
by `loadTownPrg` or forced field/subfield state changes merely because an older
upstream comment called them overlay loaders.

### 2026-11-03 arrival-motion checkpoint

The interim middle-distance `map_approach_profile` is removed. Original WORLD
`06055464..66` overwrites the local source Y with target Y before distance
calculation, so its `CCC0`/`6660` thresholds measure horizontal X/Z distance.
Heading uses target-minus-position. `060554A8` adds the rotated displacement;
the old port inverted both heading and integration direction. The recovered
motion service runs the same horizontal/vertical update in every distance band,
including the frame that sets child +3D. Once complete, target height changes
from the authored Y + `A000` to the authored Y, allowing descent during fade.

Boundary Update now evaluates camera/display against the previous child state,
then advances arrival after display and environment. Completion is consumed by
the camera/fade path on the following update. Arrival continues during the fade
until dispatch instead of stopping when its completion flag is consumed.

Original-disc distance/heading/addition instructions are checked alongside the
existing callback evidence. Production display tests exercise horizontal-only
distance, heading arguments, middle/near motion and the completion threshold.
The boundary fixture checks display-before-arrival ordering, next-update fade
and continued child motion during fade. Native matrix/atan/sine services remain
mocked in the host fixtures; both actual Vita sources pass syntax checking.
No package or hardware validation is claimed. Keep fixed-row name placement,
native child visual/animation behavior, navigation/cancel and destination
preparation/dispatch under audit before calling WORLD complete.

### 2026-11-03 live environment checkpoint

The experimental WORLD boundary now owns the native initial environment state:
plane height `1FB33`, scale `5B333`, vertical offset `013B`, drift speeds -409/-81
and the recovered coefficient-wave parameters. Update advances the two native
drift accumulators. Draw uses an environment-only camera copy, applying the
original `32 / scale` offsets to X and Z and subtracting their drift. The two
PC-relative loads both resolve to WORLD `060571C0`; the nearby -90-degree
literal belongs to rotation setup, not Z translation. An exactly zero pitch
uses the original environment fallback `-B60B6`.

After the rotation pass, Draw computes projected ground from the live matrix
and pivot through the native divider, applies the 424-entry wave to the selected
coefficient buffer, and writes native NBG0 origins and priority bands. The normal
environment control byte at +69 starts zero; WORLD's camera-height comparison
therefore chooses RBG priority 3 or 5. Desktop debug-keyboard mutations are not
introduced as Vita controls. No presentation/view mode was added.

This replaces the former constant `-81` plane-height argument, which was actually
the environment's Z drift speed, not its authored plane height. The display/game
camera is never modified by these texture-origin calculations.

Disc instruction/literal checks, 5,832 arithmetic comparisons, wave checks and
production-boundary tests pass. The latter executes actual Draw with mocked
matrix/sine/native services, checks both coefficient buffers, scroll/priority
writes and camera isolation. Vita source syntax passes. These are not rendered
pixel or full-package verification. Rebuild the experimental WORLD package before
hardware testing; no VPK was produced by this checkpoint. Check map entry, moving
background/marker placement through selection, close-up, and re-entry. Keep the
matching log. The later arrival-motion checkpoint above supersedes the interim
middle phase; fixed-row name placement remains open.

The older helper-only notes below describe earlier checkpoints; their live-hookup
limitations are superseded only by the environment integration described here.

The experimental WORLD scene is on `feature/light-state-index`. Both the Map
menu and the post-E014 cutscene request status `0x4F`, which enters mode 6.
The branch includes the original Disc 1 destination tables and assets,
marker, trails, camera, input, background passes and travel dispatch. The
experimental build also links `TWN_CAMP.PRG` for status `0x52`. WORLD now
initializes its own VDP2 state, clipping window, and projection. Disc 1
entry code at `06054016..54` sets near and far clip to `0x800` and
`0x400000` in 16.16 units.

Build in a separate directory with VitaSDK and `psp2cgc` available:

```sh
git submodule update --init
cmake -S . -B build-world -G Ninja -DCMAKE_BUILD_TYPE=Release -DLAGI_FULLRES=ON -DLAGI_BATTLE_NATIVE_BUILD=ON -DLAGI_BATTLE_EXECUTE_A3=ON -DLAGI_WORLD_MAP_BRINGUP=ON
cmake --build build-world --parallel 8
```

On the work PC the SDK paths are `C:/Dev/VitaSDK` and
`C:/Dev/sdk/host_tools/bin/psp2cgc.exe`. Set `VITASDK` and `PSP2CGC` for
the home machine before configuring. The mode 6 option defaults off.
Use the original Disc 1 CUE/BIN on Vita. The work PC input was
`Downloads/AZEL_1.cue` and `Downloads/AZEL_1.bin`. No disc data is checked in.

The Vita build compiles and links. Host checks passed for startup ownership,
display, menu dispatch, tile decoding, and mocked travel handoff. The enabled
startup fixture also verifies priority and clip setup and checks that a missing
background leaves VDP2 VRAM untouched. Hardware
verification remains pending. Test entry from the menu and after E014
separately. Verify background, marker, directional selection and the destination
label, then confirm an unlocked destination and verify control in the next
scene. Save `ux0:data/lagi/lagi.log` after each run. Look for
`[WorldMapStartup]` with `displaySeeded=1 sceneEnabled=1`, then
`[WorldMapTravel]` with the selected entry and requested status.
Use `Lagi-WORLD-branch-shaders.vpk` for the WORLD test. It uses the branch
shader flags and excludes the local water shader precision experiment.
SHA-256: `E8596B82026486E727EA2ED1F7140F1F099E823E0962E0C1AB7C49DF3682DE2D`. The earlier Camp VPK includes that experiment.

The destination label currently uses a fixed text row. The middle arrival
phase uses an interim approach toward the authored landing point. Verify
background composition and native arrival timing on Vita before enabling
WORLD by default. The sections below preserve earlier recovery checkpoints
and their limitations at the time they were written.

## 2026-10-20 display-controller checkpoint

The typed display controller now recovers native Update 06054F9E and its
retail helpers: all seven states, six fixed-point easing profiles, accelerated
springs, initial target positioning, marker arrival/visibility, camera orbit
and close-up transitions, the 16-entry trail ring, RGB-table blending, native
camera angles, directional light and depth falloff. No floating-point lerp or
replacement renderer is used. Original-disc checks verify the easing tables;
production-code fixtures exercise all states, selection changes, exact arrival,
travel-camera dependency, RGB endpoints, bounded trails and native service
calls. A separate signed-branch differential checks 400,000 easing cases.
Fixtures mock camera/matrix services; they do not prove final rendered pixels.
Native trail rendering 06055128 is also recovered: it walks the ring backward,
wrapping at 16, and submits original MCB slot 03DC through Azel's draw service.
Its fixture verifies three-point wrap, matrix push/pop balance and invalid-state
guards. Both experimental-battle and non-battle Vita configurations build.

**Important correction to the upstream dependency names:** native root Init
060540EA calls WORLD-local 0605571A (literal at 06054190), creating a 0x40-byte
child. It does not call the title `initLoadSavegameScreen` that upstream has
substituted. Display helper 060545F4 copies that child's live +8/+C/+10
position, not the current selected destination or an embedded Saturn pointer.
The new controller takes that position explicitly and refuses state 3 before
the native child is ready. The child's +3D controls marker shrink; it is named
`arrivalBusy`, not assumed to be a title save-screen flag.

Environment 06056928 is likewise an initial callback: it runs 06056658, then
installs Update 06056AD4 and Draw 06056DDE and sets ready bit 4. The latter
consumes the display's live camera/rotation and generates two native rotation
passes. Merely replacing its initial stub with a permanent Update function
would be incorrect. These environment and local-child routines are the next
recovery work, not an instruction to enable the placeholder graph.

The controller and camera/light application service compile in the Vita
experimental build, but are not wired to mode 6. The live map remains unready
for hardware testing. No new testing build is recommended at this checkpoint.

## Model setup checkpoint

`lagi_world_map_model.cpp` now ports WORLD's model initializer (06054504)
and renderer (060551AC) into typed host state. It reads the original map
hierarchy slot 01EC, static pose 05C8 and color animation 05D0 from
WORLDMAP.MCB. Visibility bit 20, translation/yaw/three-column scale order,
pose control and the four native RGB triplets are retained. No game data is
committed. `tests/world_map_model_test.ps1` checks the original-disc call
table/resource offsets and runs the actual production initializer/draw code
against mocked services. The full-resolution experimental Vita VPK builds.

This service is **not connected to mode 6 yet**. Its scale starts at zero and
visibility starts clear, exactly as native Init requires; WORLD Update owns
revealing and positioning it. Calling Draw alone is not map functionality.
Do not send this checkpoint for hardware map testing as though it were ready.

Remaining native recovery gates, in dependency order:

1. Connect the recovered display controller only after its native children
   and environment are available. 06054308's debug keyboard editor is excluded.
2. Environment initial callback 06056928, setup 06056658, Update 06056AD4 and
   Draw 06056DDE; control Init/Draw 06055740/06055924.
3. Camera task writes currently replaced by `Unimplemented()`, name task,
   destination confirmation, WORLD-local child 0605571A and native travel dispatch.
4. Owned root/overlay lifetime and shared mode-6 scene/view/composition gate.
5. Build and fixture checks, then Vita entry/selection/cancel/travel testing.

The existing black holding boundary remains deliberate until these gates
are satisfied; no stub task graph, fabricated destination screen or premature
travel path has been enabled.

## Original handoff evidence

The previous interpretation of status 0x4F as return-to-title was wrong.
Original-disc evidence:

- MAIN 06027C72..74 requests 0x4F after E014, as reconstructed.
- COMMON 00212F4A contains mode 6/subindex 0 for that status.
- COMMON dispatch slot 6 at 00212FDC points to MAIN 06027878.
- MAIN 06027880 loads the filename through 06027900 -> 0604382C: WORLD.PRG.
- Slot 5 instead points to 0602785A, which loads CHANGE.PRG. It is not WORLD.

The generated module dispatch now binds mode 6 in the experimental battle build
to a service that loads the selected native WORLD.PRG and returns a real live
child task. It does not change the story's requested status, fall through to
status zero, or reuse the module manager as its own child. This stops the
unsupported-slot -> intro loop. Other builds retain their disabled boundary.

**Display, navigation and travel are not implemented by this commit.** The
boundary intentionally remains at the outgoing black screen while the game
loop remains alive. Its one-time `[WorldMapStartup]` log explicitly says
`display/travel unported ... not a playable map`. This is not a substitute map,
temporary menu or claimed completion of world-map bring-up.

Enabling upstream `worldmap.cpp` wholesale is unsafe: Display Init/Update/Draw,
Env Update and Dragon Init/Draw are stubs; camera logic reads their absent state.
Upstream Root Init incorrectly substitutes the title save/load initializer,
which resets the same map allocator, for WORLD-local 0605571A. Its
`loadWorldOverlay` also returns its parent as the active overlay.
Those need native ports before enabling the map's task graph. The next work is
to recover WORLD 06054504/06054F9E/060551AC display state/rendering and its camera,
environment, dragon and resident-save child services; then expose mode 6 through
the shared scene bridge and verify navigation/travel on hardware.

Direct-disc tests verify the mode/entry/filename chain; the production boundary
fixture checks child ownership, data lifetime, missing-file handling and unchanged
status. Both Vita configurations compile. Neither check proves on-device map
rendering or even acceptance of this runtime handoff.

## WORLD-local arrival child verification

Disc 1 WORLD.PRG at LBA 244259 matches the recovered root call and
display easing table. The child factory at 0605571A passes size 0x40 and
the callback table at 060587FC to 06009BB6. The table contains Init
0605532A, Update 0605568C, Draw 060556DA and a null Delete. The Init
stores 1 at child +3C before returning. This is a separate WORLD task
with its own callbacks, so the display controller must receive the live
child state rather than a title save-screen handle or a static map target.

The menu's world confirmation and the post-E014 sequence both request
status 0x4F. The current menu checks the mode 6 dispatch slot, consistent
with Disc 1 COMMON.DAT. A non-null slot alone is insufficient to advertise
a playable map while the mode 6 presentation gate is closed.

WORLD.PRG names its environment resources separately from the model
bundle: FNS_WLD.SCB/PNB at 06059410/0605941C and FRS_WLD.SCB/PNB at
06059428/06059434. The camera text path names WORLDMAP.FNT at 06059C04.

The environment setup at 0605668E..AC loads FNS_WLD.SCB at VRAM
0x10000, FNS_WLD.PNB at 0x1E000, FRS_WLD.SCB at 0x40000, and
FRS_WLD.PNB at 0x60000. It passes configuration tables 06059390,
0605933C and 060593C4 to MAIN services 060326DC, 06033C20 and
0603420C respectively. The plane table at 060593D0 holds sixteen
absolute VRAM addresses, all in 25E60000..25E63800. The file copies
alone do not establish the rotation parameters or select the layers.

WORLD Draw 06056DDE copies the display's camera position and rotation
into its environment work area before querying VDP1 clipping, local
coordinates and projection at MAIN 06030DD8, 06030DEE and 06030CF6.
It opens pass A through 06029028, calls WORLD 06056FA8 to build the
map-specific transform, then calls 0603254A with 6 and 0602905E to
commit. The following call at 06056E52 enters WORLD 06056D7C. The
battle rotation implementation shares the begin/commit services, but
its map transform cannot be substituted for 06056FA8.

Camera state 8 at 0605839A reads root +0x14, then tests the arrival
child's byte at +0x3D. Zero returns without starting the fade. The
nonzero path reads the selected destination's signed status at +2.
The display also consumes +0x3D for marker shrink, so the arrival
child must produce this flag and its live position together.

## Experimental Vita verification

The local device profile enables LAGI_WORLD_MAP_BRINGUP together with
LAGI_BATTLE_EXECUTE_A3. Test menu entry and the E014 handoff separately.
For each, record whether the map background and marker appear, whether
directional input changes the destination label, and which scene opens
after confirming an unlocked destination. Preserve ux0:data/lagi/lagi.log
for each run. WorldMapStartup reports whether resources initialized and
whether the scene path is enabled. WorldMapTravel records the selected
entry and status when the request reaches the module manager.

The current label uses a fixed text row. The arrival launch refreshes
distance after movement as an interim step, and the full native arrival
phase sequence and background composition still need device verification.

Disc 1 destination records 0..3 carry statuses 50 (Above Excavation
Site), 51 (Excavation Site), 52 (Camp), and 53 (Valley). COMMON routes
50/53 to field indices 1/2, which both use FLD_A3.PRG in the generated
build. Statuses 51/52 route to alternate town indices 15/7. Record the
actual selected status during testing so a failed destination overlay
can be investigated separately from the map's navigation and fade.

## Remaining environment motion — corrected native trace, 2026-11-03

`world_map_environment.h` also ports the projected-ground producer and the
424-entry coefficient-wave update. Ground uses the live rotation matrix's
third row, signed coefficient pivot and Zst, retains low-32-bit products/sums,
and delegates division to the supplied native divider before SHLR16/EXTS.W.
The wave helper takes the current coefficient table and native sine service;
it advances local phase per entry but stored phase by only the frame speed.
An undersized table is rejected before mutation rather than silently shortened.
The original initializer literals are speed `0011102A`, frequency `0005B059`,
amplitude `02B3`, and normal-background vertical offset `013B`.

Production-helper host checks cover wave coefficient products, phase wrap,
424 writes, untouched suffix, rejection without mutation and divider argument/
result binding; sine and divide services are mocked. Original-disc initializer,
rotation-matrix and divider anchors pass, as does Vita syntax checking.
These helpers are not yet attached to the live environment: native state
updates and window/zoom handling remain required before an atomic draw cutover.

The normal-background origin arithmetic is now ported to
`include/lagi/world_map_environment.h`. Original `06056E94..06056EF8`
adds environment +0x40 to the signed projected-ground value with native wrap.
For a sum at least 196, the consumer uses its negated 16.16 value; otherwise
it uses literal `FF140000` (-236 in 16.16). This is a signed threshold branch,
not a clamp to 236. The consumer selects NBG0 and calls MAIN `06028986`.
The stored environment +8 value remains `(256-ground)<<16`, distinct from
that final consumed Y. Horizontal origin preserves twelve arithmetic shifts,
then left shift ten and negation, including low-32-bit wrap.

The production header passes 5,832 host comparisons against a separate
64-bit arithmetic oracle, including threshold discontinuity, negative yaw and
signed overflow boundaries. Disc anchors for the consumer branch/call and
literals pass; the header/test also passes Vita syntax checking. It is not
wired into Draw yet: the projected-ground producer, live environment +0x40,
zoom/window consumers and coefficient-wave lifecycle must be connected together.
No visible behavior or hardware acceptance is claimed by this checkpoint.

Disc 1 WORLD Draw at `06056E54..88` stores the result of `06056D7C`
in environment +0x38. It derives the horizontal origin as
`-(yaw >> 12) * 0x400` and the vertical origin as
`(0x100 - scrollOffset) * 0x10000`, then calls `060565C0`.
The earlier description of `060565C0` as an NBG0 scroll-table generator was
incorrect. Its selected-table load and multiply loop read existing rotation
coefficients, then overwrite each with the fixed-point product of that value
and `0x10000 + MTH_Mul(amplitude, sine)`. It processes `0x1A8` entries. Sine
index is `(phase >> 16) & 0xFFF`; environment +0x50 supplies amplitude, +0x4C
the per-entry phase step, +0x48 the per-frame phase step, and +0x54 the phase.
The table is selected using the current rotation pass and VDP2 buffer index.
The literal at `06056650` is native fixed-point multiply `06035644`, and
`06056654` points to the native sine table `20216E80`.

Normal-background X/Y origins are separate environment fields +4/+8, derived
by the caller before wave modulation. Their consumer and the environment's
live phase/amplitude initialization/update must be recovered before hookup;
do not invent a per-line NBG0 scroll buffer from the `0x1A8` loop count.
The same wave arithmetic is recognizable in upstream
`shared/vdp2PlaneTask.cpp::vdp2ApplyWaveDistortion`, but its work-area offsets
are different and cannot be aliased to the WORLD environment.

`tests/world_map_environment_evidence_test.ps1 -DiscImage <Disc1.bin>` checks
the original instruction anchors, fixed-point/sine literals and call target
using read-only sector access. It passes on the current US Disc 1 image.
This is evidence preservation, not execution of the routine or rendered
environment acceptance. No runtime change is included in this checkpoint.

### E.4.1A — post-E022 Camp return (2026-12-12)

P1.3D device log at b1087b3, lines 10781–10789: E022 owner retires, story flags commit, Camp status 58 is admitted. Camp exit lines 18025–18035: module-manager state 1 enters current=58, next=00, m2=0, mC=0; after normal status exit evaluation next is still 00 and EVT000_1.CPK opens. Lines 18105–18113 and 18163–18171 repeat 00->00. This is an unset successor, not an erroneous explicit request by the movie player.

Read the supplied Disc 1 extracted archive's 1ST_READ.PRG (base 06006000, SHA256 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6). MAIN exit table uses entry address 06027AAC+2*(status-1), target base 06027AA8. Status 58 entry at 06027B5A is 0948, yielding 060283F0, the identical handler as previously implemented 55/56/5A. Verified return service and argument: handler requests WORLD status 4F using 06027110; call literal at 06028508. The original handler does not change story flags or packed destination selection. No new route index or story unlock should be invented.

Azel's supplied source kernel/moduleManager.cpp: exitMenuTaskSub1TaskDrawSub1 lacks case 58. The current Lagi generated-source adapter inserts 55/56/5A but omits 58. With assertions disabled, the missing case leaves next status 00 and the ordinary transition continues into the intro movie. Native setNextGameStatus only queues a destination if none is pending. Restore 58 at the existing common return case, preserving that rule; leave E022 owner admission, Camp exit script, save state, movie playback, WORLD initialization and renderer unchanged. Other unimplemented statuses sharing this native return handler are deliberately not admitted by this checkpoint.

Next: extend the existing world_movie_exit production fixture and disc binding check for 58; verify generated adapter and hardware route. Success means Camp 58->4F, native mode 6 WORLD startup, no movie loop, correct persisted selection and unlocked destinations. Separate graphics coordinate/attachment investigation follows.

### E.4.1B — implementation and host acceptance

110d420 adds status 58 to the existing shared return adapter and extends both the original-disc binding test and C++ production-body fixture. No other runtime source changed. Independently verified 1ST_READ.PRG table slots 55/56/58/5A, shared handler and call literal against extracted Disc 1; COMMON.DAT status58 pair 0202 confirmed. The local host copies exactly match Git blobs ec85129dd380bf3aecd7b3b87e0b74cc5a05aa3e (adapter) and b99122d6070d1b58f42940f8b54195b8242c8ea1 (fixture). Compiled and executed g++ C++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie: PASS. The fixture covers four statuses, 256 story-byte patterns each, three pending states per pattern (3072 return calls), and the earlier story routes. No altered story bytes, dragon level or pre-existing explicit pending request. Windows PowerShell disc-image/generated-source harness and full Vita build not run here; those remain separate from the host checks.

Hardware gate: load/reach Camp setup 2, use its normal exit, expect state1 current=58 next=00 before evaluation, next=4F before file-layout/fade, then [WorldMapStartup] status=4F mode=6 displaySeeded=1 sceneEnabled=1. The pre-evaluation next=00 is normal; it must not survive evaluation. Verify correct selected destination and unlocked routes, navigation/selection, no EVT000_1 restart, no new graphics regression. Preserve Build B flags and E021/E022 activation. Stop at device checkpoint before further progression changes. Do not assume Caravan entry has been implemented by this fix.

### E.4.1C — Camp return device acceptance (2026-12-12)

User reports all E.4.1B hardware validation checks PASS at tested HEAD 700dd80; Caravan remains intentionally unimplemented and outside this gate. Log lagi(20261212-222342).log confirms saved Camp setup 2 loaded (313–336), Camp status 58 evaluates next 00 -> 4F (514–516), and WORLD startup succeeds (524): mode 6, loaded=1, displaySeeded=1, sceneEnabled=1. Map selection 3 is unlocked and prepared (667–669), dispatches 53 (717–723); later field 53 returns to 4F and WORLD initializes again (20163–20175). Selection 7 is unlocked, prepares status 57 (20216–20217) and dispatches it (20238); log ends without demonstrating a working Caravan scene. Do not treat the outstanding Caravan loader/content as a Camp exit regression.

Retained-color startup probe remains PASS (17–23). No new runtime edits or P1 changes in this acceptance. The accompanying 521.8-second capture Lagi - Lagi(20261212-222349).mp4 documents the remaining dragon menu and enemy attachment defects; those belong to G.43/G.44, not E.4.1. Camp exit and tested WORLD return/re-entry are accepted. Preserve this known-good checkpoint before graphics changes.
