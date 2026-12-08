# E.3K.2 — E022 native-field task services

2026-12-08. Preparatory services and original-data evidence. E022 is still held at dispatch; no native task is created by this checkpoint.

## Dragon

The original Draw at 060585AC..06058638 builds each bone matrix using shared identity, translation and ZYX rotation services (06035C10, 06035C4C, 06035D50), then submits the model and shadow via 06009BB6. The position and rotation storage addresses are 0605FB04 and 0605FB10. Both contain zero in the mounted overlay; this is initial data, not proof that the scene never writes them.

Important correction to the E006 analogy: E022 Delete at 06058670..060586B0 restores the root translation by copying three longwords from the default pose to the live pose. The original loads the dragon state at 0604A278, then uses state offsets 0x54 and 0x5C, corresponding to model offset 0x28 plus the pose-data and default-pose offsets 0x2C and 0x34. The NPC work-area record is cleared only if it equals the deleting child. Azel common.h and kernel/animation.h confirm the equivalent native fields m2C_poseData[0].m0_translation and m34_pDefaultPose->m0_bones[0].m0_translation. Do not substitute E006's playAnimation(nullptr) for this operation.

include/lagi/e022_dragon_services.h implements field-level publication and identity checks for the type-3 slot and NPC proxy, guarded slot clearing, pose capacity and cue index checks, matrix rebuild and submission, and root-only translation restoration. The helper templates use native Azel field names. They do not create work areas, free the persistent model, or independently establish liveness. The eventual task adapter must use the E022 admission and lifetime contracts, actual scheduler ownership, and a live scene token. Slot clearing must occur before the stream disappears, and the Delete helper requires detachment and the original NPC identity; foreign records are not modified. Failure/cancellation cleanup still needs integration. No new rendering path is necessary for the verified matrix operations.

## Background

Original creator at 06054312 tail-calls 0602FB9E with definition 0605E530 and size 0x40. Task definition: Init 0605433C, Update 0605455E, Draw 06054580, no Delete callback. Original Init references:

| Resource | Original destination | Bytes |
| --- | --- | ---: |
| CAMPSCR2.SCB | 25E40000 | 131072 |
| CAMPSCR2.PNB | 25E60000 | 4096 |

The palette source/destination literal pairs are 0605E05C/25F00A00 and 0605E25C/25F00000. These are Saturn addresses to map to the native VDP2 state, not Vita pointers. The source and destination bindings are verified, but background palette lengths, plane configuration, scrolling, Update and Draw semantics remain to be traced before the native background task can be installed.

## Verification

The actual Disc 1 archive was inspected locally. The original-data trace test passed:

```sh
python tests/e022_native_task_trace_test.py /path/to/PDS_Disc_1_contents.zip
```

The dragon field-service fixture passed using the committed header and existing e022_dragon_cue.h:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_dragon_services_test.cpp -o /tmp/e022-dragon-services
/tmp/e022-dragon-services
```

Tested slot publication, foreign identity rejection, cue dispatch, matrix operation order, insufficient matrix capacity, decoder-stop requirement, slot clearing, root translation restoration and preservation of rotation. This is a host fixture with representative native field shapes, not compilation against the full Azel/Vita integration. Local Git blob hashes were matched before upload. No full Vita build or hardware test performed.

Next: map the background Init/Update/Draw and remaining camera services, assemble actual native resource tasks, connect admission and lifetime services to real scheduler/stream objects, and exercise failure cleanup before admitting E022. Main remains unchanged.
