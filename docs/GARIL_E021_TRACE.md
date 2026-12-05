# E021 native cinematic bring-up — 2D.4E.3

## Scope and actual evidence

2026-12-05, from e34d496. Original Disc 1 archives materialized under /mnt/data/files. Supplied Azel PDS_Tool/sh2dasm.cpp compiled with g++ and used to inspect original overlay/resident executable at their authored bases 06054000/06006000. No original game bytes committed. Scope is English Disc1. Source identities:

| File | Bytes | SHA256 |
|---|---:|---|
| TWN_E021.PRG | 67540 | 695ce26a65d64be4d77b48fea4f008e3dd32696f6867bbc92aa3b66ec26e534b |
| E021.EPK | 5850808 | 9dab57f28d910da416990fcaee975670085615467a7ada242762d4c0c7c70326 |
| TWN_E022.PRG | 49208 | b1ae56464f6ac8d7cfea7d2b29efc820c2cbb8e647d2dd96c93e7dce48a8a76d |
| E022.EPK | 3500208 | 3ca95a6b034817acc91f1506800721c24864e25a58ba318ca12bb684f7b60f50 |
| 1ST_READ.PRG | 253650 | 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6 |
| COMMON.DAT | 134788 | c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3 |

Status0B exit requests0C, town setup16 -> E021 setup0, as traced in GARIL_BOSS_VICTORY_AUDIT.md. E021 is an EPK-driven real-time scene using town grid, VDP2 rotation and streamed animated models/audio, not a Cinepak movie. Do not skip it or dispatch another scene. Existing explicit pending-town guard remains in place.

## Original entry 06054000

- Sets overlay Delete callback060540D6. Audio bank query0602B6A8; if not already0A, invokes0602B400(-1,0) and (0A,0). Checks0602C05C(0x64); if negative, calls0602C166(parent,0x64). This extra bank/PCM readiness behavior differs from simply copying E011's sound bank selection.
- Near clip0800; far clip00400000; reciprocal computations06035664, far reciprocal256 shift8. Original town DRAM init060314E2(parent,00250000,000B0000,list0605E55C); VDP1 allocator060316E8(parent,25C18800,00063800). Delete060540D6 calls DRAM teardown060315B4, VDP1 teardown06031742, then local060574A4; trace actual host ownership before dispatch.
- Register NPCs0600CBFC(setups0605E7BC, entry script06054174, original setup arg). Setup+0=2; grid0605E7A4 is1x1, cell size00400000, cell table0605E7A0 ->0605E788; cell geometry descriptor table0605E5A8; environmental LCS count0. Script pointer table0605E7B8 ->06054174. Use existing readTownSetup/readTownGridSetup/registerNpcs only after full grid structure and model references are validated. Current preflight checks roots/first cell bounds only, not complete grid or model decoding.
- Call shared startScript0603050A(parent); background factory06054C12(parent); main logic factory06055560(parent); projection06057478(01C71C71); camera factory0605C414(parent); common06031EEA(parent,4). Verify remaining shared/local equivalence rather than inventing task order.
- Background task definition06062CBC contains Init06054C3C / Update06054EA0 / Draw06054ED4 / null Delete; alloc40. Main logic task definition06062DA4 includes0605556A/060555E2/06056CDC. Camera def060643BC contains0605C7C8/0605C7F8. These callback bodies need native integration.

Original DRAM resource table0605E55C lists five names and FFFFFFFF terminator. Sizes confirmed in archive:

| File | Bytes |
|---|---:|
| COMMON3.MCB | 284236 |
| COMMON3.CGB | 20416 |
| EVT021MP.MCB | 5824 |
| EVT021MP.CGB | 51616 |
| DRAGONM1.MCB | 101388 |
| EVT021.SCB | 116736 |
| EVT021.PNB | 4096 |
| SPACE.PNB | 2048 |

The fifth DRAM entry has no paired CGB in the actual list. Do not infer an added DRAGONM1.CGB upload merely from filename availability. Need audit existing allocator pairing and actor use. EPK header is 24 bytes, mono16-bit, sample rate16.16=56220000 (22050 Hz), frameRate60, totalFrames6900 (115 s of nominal stream duration). Use streaming buffer, not whole EPK resident in town heap. EPK command packet/model/channel ownership and real Vita playback remain unverified.

## Reachable script

c1de045 adds include/lagi/e021_scene_preflight.h. Reads the actual resource/setup pointers and reachable script records from PRG, actual EPK metadata. Bounded graph walk with explicit allowed arities, alignment and branch/overlap checks; returns only after validation. It is a static decoder, not a script interpreter or proof of termination for corrupt programs. Does not validate all native call operands or EPK packets. Do not use it alone as runtime entry admission.

296 distinct instruction addresses: 135 native calls to 20 unique targets; 84 opcode46 frame waits, 32 comparisons, 33 conditional branches, two unconditional jumps, one subroutine call, two ends and existing wait/fade/bars operations. Preserve original program order, including nonmonotonic frame gates 3560->3536,4250->4240,5450->5440. Do not sort by time or replace with host timers.

Native callback map (addresses are original E021 unless resident address):
| Target | Arity | Call sites | Status |
|---|---:|---:|---|
| 0600CCB4 | 1 | 1 | existing kernel initNPC |
| 060144C0 | 2 | 1 | existing kernel updateWorldGrid |
| 0605C4A0 | 2 | 1 | local lighting/camera setup; trace equivalent |
| 0605C780 | 1 | 2 | local fade out; native camera state/fade/menu contract |
| 06057D2C | 1 | 1 | shared createEPKPlayer |
| 06058D08 | 1 | 1 | new scoped signed-priority color offset |
| 0605C708 | 1 | 1 | local camera-dependent fade in |
| 06057D54 | 0 | 1 | shared townStartCutscenePlayback |
| 06057294 | 0 | 1 | shared disableMainLogic |
| 060581DC | 1 | 1 | special child task, definition060640A0, size8 |
| 06059258 | 1 | 4 | streamed-model replacement/animation child, def060642C8, size6C; trace |
| 06058D5C | 3 | 46 | new native masked fade adapter |
| 06057D76 | 0 | 32 | shared townIsCutsceneDone |
| 0602C2CA | 1 | 32 | existing kernel playSystemSoundEffect |
| 0605796E | 1 | 5 | scheduled descriptor-driven child, def06062FAC, size10; trace |
| 0602C2BE | 1 | 1 | resident sound command05, issues 8 messages slots7..0 via0602C268; not playSystemSoundEffect; trace actual audio adapter |
| 06057DEC | 0 | 1 | shared townDeleteCutscene |
| 060572A2 | 0 | 1 | shared enableMainLogic |
| 0603011E | 0 | 1 | existing kernel terminateTown |
| 06057DB4 | 0 | 1 | shared townGetCutsceneHalfPosition |

Opening: initNPC0, updateWorldGrid(200000,200000), jump06054199, camera setup descriptors06060DA0/DA8, fade out1, wait fade, bars close, create EPK pointer06054BA5, wait30, colorOffset0, fade in60, start playback, disable main logic, special child arg06060D3C. Original frame2 spawns descriptor06060D40, frame2780 ->06060D58, frame4240 ->06060D70, frame5440 ->06060D88. Other descriptor-driven child arguments06061974/61A00/61A8C/61B18/61BA4. Last frame wait6630, two child creation calls, callScript06054B85. This subroutine waits1, calls remaining half-position service, compares >30, loops if still >30; on return performs fadeOut60, resident sound callback(2), wait fade, delete stream, enable logic, remove bars, terminateTown, end. No invented hard wait or direct setNextGameStatus from script. Module exit0C owns next status0D separately.

9e96979 adds src/integration/lagi_e021_shared_script.inc. Nine of the 15 overlay-local targets have source bindings (seven existing native services plus two E021-specific callbacks). 06058D08 compares signed priority bytes and sets both CLOFSL registers, marks dirty (host publication requirement). 06058D5C samples current channel color and passes low16 target and authored duration to native fadePalette, mask bit1 first channel then bit2 second, no independent timing. Existing E011/E006/other town bindings unchanged. Actual EPK playback/main logic services not executed in this fixture; callback identity verified with substitutes. Need 6 remaining overlay callbacks + resident audio command before complete script binding; new binder not included in any production TU yet.

## Original VDP2 background

9e96979 adds include/lagi/e021_background_plan.h. 06054C3C Init:
- Calls reinit VDP2 and NBG1 shared service. CRAM DMA from PRG06061DB0 -> A00 length200,06061BB0 -> C00 length200,06062BB0 ->80 length20.
- RGB0 config table06062C50 pairs (2,1),(5,1),(6,1),(7,0),(27,2),(11,8),(34,1),(37,1); rotationA06062C94 and B06062CA8 both (31,1),(13,1); color calculation06062CF0(44,1). Terminator single u32 0. Type13 semantics need confirm in actual upstream/native setup functions.
- EVT021.SCB VRAM40000, EVT021.PNB60000, SPACE.PNB64000. RAMCTL lowB4, CYCA0=310F754F. Map planes A table06062BD0 first60000; B06062C10 first60800; rest 64000 in both, offsets relative VDP2. Native coefficient tables slots6/7 at20000/24000 size80, backing coefficient arrays at06050538 (+800 for A1,+1000/+1800 for B0/B1), init table5 at2A000. Line color value0 at2A400 LCTA15200; back value0 at2A600 BKTA15300. Priorities PRISA0304 PRISB0407 PRISC/PRISD0404 PRINA0600 PRINB0700 PRIR3. Scale8E14. CCCTL mask FEFF then OR0100, color calculation table(44,1). SPCTL mask F8FF OR0300, FFF0 OR3, CFFF OR1000. OVPNRA5000.
- Update06054EA0 zeroes ground offset+34; Draw06054ED4 snapshots actual camera position and rotations, clipping/project params, calls rotation setup06029028, local06055044, draw bars0603254A(6), commit0602905E, local06054BB0. Must trace remainder of A/B coefficient/draw math and typed rendering hooks; no reuse of a different overlay's visual constants. Current decoder validates setup descriptors only, not full native Init or Draw. No actual VDP2 writes performed yet.

## Validation and next checkpoint

Executed locally using C++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie with ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1, real original PRG and EPK:
- e021_scene_preflight_test: PASS all 296 records, expected table/file identity and metadata, 17 mutations rejected plus truncated PRG. Tests preserve previous output on failure.
- e021_background_plan_test: PASS exact original palette/file/map/settings values and 12 malformed-record rejections.
- e021_shared_script_test: PASS all46 authored masked fade call records, 84 channel fade requests, all65536 signed priority-byte pairs, plus mask0/2 edge cases and mapping identity. Controlled native types/functions. All three rerun successfully after second implementation; no sanitizer failures.
Exact tested/committed blob identities verified: scene header e170b1d84e11a67627f0587a03324d424b1262a3, test e71a7ac76b292c73bba265ad0c7802198707a077; background header89f4b29ae69044ed00d1b7a96d37371b4a79ce15, test5f3f1922b77e485337c6c8155a3d7890fee34240; shared script adapter57a26310d04253e526332e004eef73dc22c54e0f, test8b8bfa8ac89d1aa0c956f5f861d2ee88b9d85a48.

Next E.3: full asset preflight with actual mounted-disc sizes and 24-byte streamed header; trace grid and fifth DRAM file ownership; implement typed E021 RBG0 Init/Update/Draw and camera/light services using native VDP2 machinery; trace and bind descriptor child factories060581DC/06059258/0605796E and resident sound0602C2BE. Audit EPK stream commands and existing native audio/video services (do not invent playback), then typed E021 entry and Delete with all callback dependencies, register actual town overlay name/setup and release pending gate only when supported. Original next E022 routing still pending. Prior expanded replacement/graphics receipt integration fixtures not rerun this turn. No full Vita build or hardware test; no live entry activated.
