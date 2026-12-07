# E.3K.1 — E022 entry trace (2026-12-07)

Status: entry route verified against Disc 1; scene script and Camp handoff tracing still open. Runtime admission remains disabled. Baseline: 075453f60adfe6d7c0a7a1b0d596dc3b6573ebdb (E.3J hardware acceptance 21/21; main).

## Scope

E021 already includes the dragon morph, cave departure and fade-out. E022 is the subsequent cinematic; the hardware tester identifies Camp as its gameplay destination. Do not reimplement the morph. Do not assume that Camp requires a separate module load: the E022 overlay itself contains Camp resource names.

## Original data route

Read big-endian values from the supplied extracted Disc 1 archive (COMMON.DAT base 0x00200000). Addresses below are Saturn low-memory addresses, not file offsets.

| Status | COMMON.DAT status table address | Bytes | Town selector address | Town/sub | Town descriptor address | Filename pointer |
| --- | --- | --- | --- | --- | --- | --- |
| 0B | 00212EC2 | 04 01 | — | battle | — | — |
| 0C | 00212EC4 | 01 16 | 00216710 | 09 00 | 00216668 | 00216CC8: TWN_E021.PRG |
| 0D | 00212EC6 | 01 17 | 00216712 | 0A 00 | 00216678 | 00216CE4: TWN_E022.PRG |
| 0E | 00212EC8 | 04 02 | — | battle | — | — |

The supplied Azel source (AzelLib/kernel/moduleManager.cpp and AzelLib/town/town.cpp) independently confirms loadTown selector 1, indices 0x16/0x17, town selector table at 0x2166E4 and filename descriptor stride 16 at 0x2165D8. Its town dispatch has no E022 overlay implementation. Its status 0D completion case is absent; do not infer an automatic 0E successor merely from the table ordering.

## Disc resource evidence

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| COMMON.DAT | 134788 | c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3 |
| TWN_E022.PRG | 49208 | b1ae56464f6ac8d7cfea7d2b29efc820c2cbb8e647d2dd96c93e7dce48a8a76d |
| E022.EPK | 3500208 | 3ca95a6b034817acc91f1506800721c24864e25a58ba318ca12bb684f7b60f50 |

E022 overlay file offset 0x2A5 contains E022.EPK (exact observed string start). E22SE.BIN and E22SE.SEQ also exist on Disc 1; their actual use must be traced, not assumed from naming. The PRG contains these additional filename strings, all present on Disc 1:

- 0xA014 COMMON3.MCB; 0xA020 COMMON3.CGB
- 0xA02C CAMPMP3.MCB; 0xA038 CAMPMP3.CGB
- 0xA540 CAMPSCR2.SCB; 0xA550 CAMPSCR2.PNB
- 0xBFCC SHOP.SCB; 0xBFD8 SHOP.FNT; 0xBFE4 ITEM.FNT

The strings indicate Camp-related code/data in this overlay but do not establish which routines execute in this sequence.

EPK initial big-endian u32 words at offsets 0x00..0x1C: 00000018 01100000 56220000 0000003C 00000F32 000008D1 000002E4 00000002. Field semantics not asserted here; do not assume E021's counts or script addresses apply.

## Overlay entry instruction evidence

TWN_E022.PRG file offsets (SH-2 big endian). PC-relative literal addresses are resolved within the file; target values are Saturn addresses.

| Instruction offset | Pool offset | Target |
| --- | --- | --- |
| 0016 | 00EC | 0602B400 |
| 001C | 00EC | 0602B400 |
| 0024 | 00F0 | 0602C166 |
| 003C | 00FC | 06035664 |
| 0054 | 00FC | 06035664 |
| 0070 | 0114 | 060314E2 |
| 007A | 0120 | 060316E8 |
| 0086 | 012C | 0600CBFC |
| 0092 | 0134 | 06054312 |
| 0098 | 0138 | 06054C78 |
| 00A0 | 0140 | 06056B90 |
| 00A6 | 0144 | 0605BB2C |
| 00AC | 0148 | 0600B3C6 |

At 0x0018/0x001A the first 0602B400 call has delay-slot MOV #-1,R4; at 0x0020/0x0022 the second has MOV #0x45,R4. E021 differs (second call MOV #0x0A,R4). Resolve service semantics before porting. The 06054000 overlay base is a working address hypothesis consistent with local literals (e.g. 060542A5 maps to the EPK string at 0x2A5); do not treat all literal values as function entry points.

## Current native boundary

Hardware log lagi(20261207-223916).log, lines 8806 and 8809:
```
[E021] owner retired generation=1
[E021] following status queued current=0C next=0D; E022 loader held
```

cmake/native_e021_dispatch.cmake intentionally queues 0D while returning from the 0C dispatch path. include/lagi/e021_dispatch_gate.h binds the handoff to the original module manager and requires retirement before Following. src/integration/lagi_e021_owner.inc retires only after authorized deletion and actual scheduler unlink. Preserve these properties; a queued status alone must not admit E022.

## Remaining trace before activation

1. Resolve overlay entry calls, EPK layout/commands, script entry and per-frame execution; identify scene-specific actor, camera, VDP and sound services.
2. Trace the cinematic completion into Camp in the original overlay and main program (including task ownership, flags, fade and persistent dragon state). Determine whether Camp is entered in the same overlay or a new module.
3. Design E022 admission using the authenticated same-manager Following receipt, exact 0D/0A/00/TWN_E022.PRG identity, single consumption and fail-closed behavior for foreign/debug requests. Preserve E021 ownership/cleanup.
4. Add focused host tests before admitting the loader; no guessed status, story-bit writes, synthetic scene or premature Camp transition.

No runtime change or hardware test is claimed by this documentation commit. E.3K.1 is in progress; do not mark it complete until the scene and exit traces are grounded.
