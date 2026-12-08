# E.3K.1 — E022 script, stream and Camp exit trace

2026-12-07. Companion to E022_ENTRY_TRACE.md. Based on local inspection of the supplied PDS_Disc_1_contents.zip and Azel-master.zip; tests/e022_sequence_trace_test.py passed against that archive. This is static data/control-flow validation, not runtime playback or hardware validation.

## Entry and script

TWN_E022.PRG load base 06054000. Entry at 06054000 loads script pointer 06054158 via instruction 06054082 and calls 0600CBFC. At 060540AC..B0 it calls 0600B3C6 with R4=1. Azel mainMenuDebugTasks.cpp identifies that routine as updateDragonIfCursorChanged; level 1 is Valiant Wing (common.h). Preserve this authored entry action rather than inventing a morph or manually changing the form on exit.

The script is 06054158..060542A4 inclusive. Decode using the existing townScript.cpp opcode alignment and call argument rules; all branch/call targets in this range land on decoded instructions.

| Script address | Operation |
| --- | --- |
| 06054158 | call script 06054169 |
| 06054160 | jump to 06054185 |
| 06054169 | native initNPC(0), updateWorldGrid(0x100000,0x100000), return |
| 06054185 | native 0605BBB8(0605E048,0605E050), then 0605BE98(1) |
| 060541A0 | wait fade; add cinematic bars |
| 060541A2 | native 06057444(060542A5), string E022.EPK |
| 060541AC | native 060586B2(0605E044), then wait 30 |
| 060541BC | native 06058420(0), 0605BE20(60), 0605746C(), 060569AC() |
| 060541E4 | wait stream frame >1545; query 0605748E; if not done play SFX 0x65 |
| 06054208 | wait stream frame >3548; same conditional, SFX 0x66 |
| 0605422C | wait stream frame >3658; same conditional, SFX 0x66 |
| 06054250 | call script 06054261; jump to 06054281 |
| 06054261 | wait 1; query 060574CC; compare result <=30; repeat until true |
| 06054281 | native 0605BE98(60); wait fade |
| 0605428D | native 06057504(), 060569BA(); remove cinematic bars |
| 0605429D | native 0603011E() = terminateTown; end |

0605748E calls 0600F5D8 and tests states 5/-1, matching Azel townIsCutsceneDone. 060574CC calls 0600F5DC and divides the result by two with signed rounding, consistent with the existing half-position service. 0605746C tail-calls 0600E6B2 when stream owner exists. Other local callbacks require full service mapping before activation. Do not use elapsed wall clock or unconditional sound calls instead of script waits.

## Complete EPK structure

Header 24 bytes; mono 16-bit, 22050 Hz (0x56220000 fixed point), 60 Hz timeline; header total frame count 3890 (0xF32), whereas cumulative frame packet durations are 3888. Final header word 0x8D1 has not been assigned semantics. Do not silently conflate header end condition with packet duration sum. Nominal packet duration 64.8 seconds, excluding separate scene setup/exit.

All 3,500,208 bytes accounted for. Outer packet histogram: 0=1944, 1=309, 2=1, 0x11=1, 0x12=1, 0x13=1. Nested opcode histogram: 0=1944 (camera), 0x10..0x13=1944 each (animation), 1=16 (subtitle set), 2=16 (subtitle clear). There is no outer 0x10 actor allocation in this stream, despite nested updates for slot zero. Trace how the slot-zero owner is bound before playback; do not copy E021 actor tables. First packets at offsets 24 (subtitle resource), 764 (slot 1), 32560 (slot 2), 67124 (slot 3), 85648 (first frame). No packet boundary errors.

## Original completion / Camp destination

Correction to the earlier uncertainty: E022 DOES terminate the overlay, then the main program selects Camp. The script's final call 0603011E is registered as terminateTown in Azel townScript.cpp, marking the town owner finished and closing files. Embedded Camp resource strings do not establish same-overlay continuation.

1ST_READ.PRG load base 06006000 (corroborated by 06027CBA: A2F2 E40D, the prior E021 successor branch). Status table entry at 06027AC4 is 0216, selecting case 06027CBE. The case calls 06027110 (setNextGameStatus) at 06027D02, with MOV #0x58,R4 in delay slot 06027D04. COMMON.DAT status 58 table bytes 02 02, town selector 02 gives town 00/sub 02; descriptor points to TWN_CAMP.PRG at 00216BE0. Azel moduleManager.cpp agrees; loadTown2 sets packed bits (0x87,6,status-0x50) then invokes normal town loading.

The case performs six original byte operations before requesting status 58. Masks are read from original table 06042F14..23, verified as 80 40 20 10 08 04 02 01 7F BF DF EF F7 FB FD FE. With bitfield base 0604A3F8 (corroborated by existing early status handlers) and Azel's MSB-first bit convention:

| Instruction range | Original operation | Azel bit |
| --- | --- | --- |
| 06027CBE..C8 | OR 0x80 at 0604A3FD | set 40 |
| 06027CCA..D4 | AND 0xEF at 0604A405 | clear 107 |
| 06027CD6..E0 | OR 0x02 at 0604A405 | set 110 |
| 06027CE2..EA | OR 0x04 at 0604A405 | set 109 |
| 06027CEC..F4 | OR 0x01 at 0604A3F8 | set 7 |
| 06027CF6..D00 | AND 0x7F at 0604A3F9 | clear 8 |

These are authored status-handler operations, not a manual workaround; retain their order and execute only on authenticated E022 completion after safe owner retirement. No bit semantics inferred by name. Do not set status 0E merely because it follows 0D numerically.

## Integration boundary

E.3K.1 core entry/script/exit route is traced. Remaining implementation prerequisites: resolve scene-specific callbacks, slot-zero actor, display setup, resource and audio lifetimes. E.3K.2 may establish a fail-closed handoff contract and host tests while E022 loader stays held. Preserve current manager identity, reject direct/debug status requests, ensure only one receipt is consumed, and defer actual loader activation until native owner services exist. Camp activation only after successful E022 teardown and original status handler. Main stays at hardware-validated 075453f. No runtime changes in this trace.
