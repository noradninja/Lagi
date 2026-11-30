# Garil phase 2 — native encounter dispatch trace

Checkpoint: `a5378dc4e3e8591dd90812556ee8dfffd6694eab` (1A–D hardware accepted). This is a trace checkpoint, not a runtime implementation or a request for hardware validation.

## Original data

Disc 1 archive: `PDS_Disc_1_contents.zip`. The following effective addresses are interpreted relative to the overlay load base 06054000, using big-endian values. Source hashes (SHA-256):

- BTL_A5.PRG (418316 bytes): 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186
- BTL_A5_2.PRG (419380 bytes): 4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578
- BTL_A5_3.PRG (365872 bytes): cd4b77b2fea5d10cc1cd1eb81351f3e14b53ae213f1edc1b044598b1347035dc
- FLD_A5.PRG (316576 bytes): 3743201c4b369da9bd88377c315711be5fd18246ba6ac3d1d656048c026efeb4

The upstream Azel archive contains `AzelLib/battle/BTL_A5/BTL_A5_data.cpp`, `BTL_A5_2_data.cpp`, `BTL_A5_3_data.cpp` and typed formation/actor files. SH-2 instructions below were decoded using the disassembler in Azel's PDS_Tool/sh2dasm.cpp.

## 2A–B: common dispatch for subbattles 11–13

BTL_A5 battle table at 060AC9F8, 0x20 bytes per entry. Its first longword points to a list of 12-byte records: function, argument, flags. The following values were read directly from the PRG.

| Subbattle (decimal) | Entry EA | Formation record | Factory | Arg | Flags | Environment factory |
|---|---|---|---|---|---|---|
| 9 | 060ACB18 | 060ABE9C | 060547DA | 0 | 1 | 0605A724 |
| 10 | 060ACB38 | 060ABE9C | 060547DA | 0 | 1 | 0605A71A |
| 11 | 060ACB58 | 060ABE84 | 060585E8 | 0 | 1 | 0605A742 |
| 12 | 060ACB78 | 060ABECC | 060585E8 | 1 | 1 | 0605A74C |
| 13 | 060ACB98 | 060ABECC | 060585E8 | 1 | 1 | 0605A756 |
| 14 | 060ACBB8 | 060ABE9C | 060547DA | 0 | 1 | 0605A72E |
| 15 | 060ACBD8 | 060ABEFC | 06058DF8 | 15 | 1 | 0605A760 |

Each list's next function pointer is zero. 11 and 12/13 are variants of the same new formation family, not independent factory implementations. 12 and 13 have identical formation records but distinct environment dispatch. Do not map 060585E8 to the existing 0605F31A dual formation: that is a different original factory.

At this checkpoint Lagi's startup service already allows the three A5 overlays, and the generated BTL_A5_data.cpp integration in CMakeLists.txt adds all six environment dispatch addresses above. Upstream's 060585E8 formation case is still Unimplemented(); the checked CMake transform does not replace it. The next runtime boundary is typed formation dispatch, not another overlay allowlist or field trigger workaround.

### 060585E8 factory

- 060585F8–06058602: create 0x50-byte original task using descriptor 060AD754. Descriptor longs: 0, 060583E8, 0, 0 (update-only).
- 06058608–0605861E: clear bytes +0/+1 and longs +0x30/+0x34; allocate NPC resource slots 10 and 2.
- 06058620–06058652: arg 0 calls 06058724, stores returned task pointer at +0x48 and sets +0x40 = 1. Nonzero arg clears both fields. 06058724 creates a separate 0x80-byte task using descriptor 060AD7C4 (0, 060587D4, 060588F2, 0); initial palette data 060AD784.
- 06058654–06058664: call 0605565C with parent and +0x40; store returned pointer at +4. This child has a 0xD4 original work area and descriptor 060AD68C (06055754, 06055810, 06055988, 0). It stores the variant at +0xCC and selects a 12-byte vector from 060AD674 based on whether the variant is zero. Original rows: (0, 0x6000, 0) and (0, 0x6000, 0).
- 06058666–060586AA: create ten children indexed 0..9 via 0605D37C, passing index in R5, zero in R6/R7, and +0x40 as the stack argument. Store child pointers at +8 through +0x2C. This is a distinct 0xD8 original work-area factory with descriptor 060B1094 and index/variant fields at +0xBC/+0xB8; it is not the existing upstream Nanyd actor constructor.
- 060586AC–060586CC: call 06070AF8 with (0x18, 1, 9), set battle engine's +0x3CC object's +2 word to 0x78, then call 0606C134 with argument 10. Verify helper names against existing translated call sites before binding.
- 060586CE–06058710: clear three bytes starting +0x38; initialize word +0x44 to 0x5A. A conditional original global-state check can initialize +0 to 5. Do not discard this branch merely because the normal route starts in state zero.

### 060583E8 update entry

At 060583F8–0605840A it increments the battle engine byte +0x3B2 (running formation count). 06058412–06058474 has a debug-dependent path touching the child at +4 and all ten members. The normal path clears four stack longs, masks the low nibble at engine +0x1E0, and makes quadrant-related calls at 060584A4–060584D4 using the high word of the lead child's +8, masked by 3. 060584E4 onward iterates the ten members and tests their task-header flags at +8. Full state-machine tail and child updates/death retirement still need transcription; spawning ten generic stand-ins would not establish correct battle parity.

Implementation must use typed host fields, shared battle-model/targetable ownership and cleanup APIs, native fixed-point movement and authored resource selection. No raw Saturn task offsets on host objects.

## 2C: Hopper death

The subbattle table identifies the 060547DA variant formation for 9/10/14; CMake currently contains native variant model/movement/damage transforms and distinct single-enemy transforms. Do not infer which death callback is Hopper's solely from the battle index or actor class name. Trace the actual member/model record and death-state callback from the disc and compare the generated integration before changing the shared death path.

## 2D: boss/progression boundaries

- BTL_A5 subbattle 15 has its own factory, 06058DF8. It tests arg == 15 at 06058DFA, otherwise returns. For arg 15 it tail-dispatches 06080106 with 060ADEFC as the descriptor/data argument. The helper at 06080106 and the 060ADEFC data must be traced before translating the boss. Do not replace it with a generic encounter or award a story bit on entry.
- BTL_A5_2 (Rahab assets in upstream BTL_A5_2.cpp) is separate: entry 060AEEC4, formation record 060AEDC8, factory 06054078, argument 0, flags 1, environment 060629FC. Factory allocates 0x100 bytes with descriptor 060AEF24, then allocates NPC slot 8 and calls 0605A948 and 060584BC; these are separate from the 060585E8 family. Upstream BTL_A5_2_data.cpp factory is still a stub; inspect the actual branch integration before implementing.
- BTL_A5_3 is the separate Lathum overlay. The existing branch already has a large native Lathum integration in CMakeLists.txt (rig, draw, damage, emergence, reaction, turn, projectiles, attacks, death, update). Do not rewrite or remove it as part of 2D without evidence of a missing path.
- FLD_A5.PRG event/script routing and victory/return conditions remain to be traced for phase 2D; no completion state changes have been made.

## Validation boundary

Only the table bytes, SH-2 decode excerpts and existing integration boundaries have been inspected. No new runtime implementation, host build, or hardware acceptance is claimed. Keep the 1A–D hardware-verified field work and renderer behavior unchanged. Next implementation work is the 060585E8 family, including both authored variants, followed by Hopper death and the outstanding boss/field return routes. Hardware test only once the phase has functioning, build-checked runtime changes.

The 060586F4 entry gate tests main-game bit 88 and the encounter-count byte at 0024BCC8. The latter is byte 40 in the persisted battle record array at 0024BCA0, so the scripted entry is selected when both the story bit and record 20's count are clear. The native dispatcher now routes 11–13 through 060585E8.

## Hopper and Pgoraias checkpoints

The generated Vita A5 variant actor calls the Hopper bone-debris factory under NPC owner E, with impact particle resource slot 6 and descriptor 060B056C. Both source commits (f3e7ff5 and bc66d93) are ancestors of the current branch, and the native Release target compiles the generated actor and debris units. Hardware observation of impact animation and battle return remains open.

For subbattle 15, 06080106 passes 060ADEFC as the argument to an Init/Update task of Saturn size 4C. Its callback descriptor at 060B460C identifies Init 0607E930, Update 0607FDB0, no Draw, and Delete 06080102. This controller is distinct from the Pgoraias actor and the environment task dispatched by 0605A760. The authored data at 060ADEFC starts with 06060000, 060ADEC0, 0, 0, 060ADD94. The next packed words are 0019010A and 02020200. Keep these as Disc 1 inputs and decode each field at its consumer. Init reads the list through the data pointer at +10, then routes actor initialization through 0607E856 and calls 0607E6C8 for the controller slots. Update starts by addressing the engine through 0600675E and branches into its own mode table. The host port needs both this controller and the actor callbacks before enabling 06058DF8.
