# E.3K.2 — E022 dragon binding and startup callback trace

2026-12-08. Source/Disc 1 trace only; the E022 native loader stays disabled. This resolves the slot-zero question in E022_SEQUENCE_TRACE.md. The reproducible audit tests/e022_dragon_binding_trace_test.py passes against PDS_Disc_1_contents.zip.

## Slot zero is the existing dragon

The E022 script at 060541AC invokes 060586B2 with descriptor 0605E044. Its first two bytes are 08 00: NPC index 8 and stream entity index 0. This function checks the stream completion query first, allocates a 12-byte resource child at 060586C2..CC (task definition 0605FB1C, resource task pointer 06052650, creation routine 0602FB9E), stores the descriptor at work-area offset 0 and 0x80000000 at offset 8.

At 060586D2..EA, the call to shared main-program routine 0600F650 takes:

- R4: streaming file, dereferenced via the stream task pointer at 06052660.
- R5: descriptor byte 1 (zero).
- R6: the newly allocated resource child.
- R7: the object at global pointer 0604A278 plus 0x28 (dragon model).

1ST_READ.PRG 0600F650 calls 0600EE7E at 0600F65E with MOV #3,R6 in the delay slot. The latter computes the slot record and stores type, owner and model at offsets 0, 4 and 8. This matches AzelLib/town/townCutscene.cpp setupCutsceneDragon/setupCutsceneDragonSub0, and AzelLib/town/e006/twn_e006.cpp setupDragonEntityForCutscene, which registers gDragonState->m28_dragon3dModel as type 3. E022 also calls 06021690 with the dragon model and null animation after registering the NPC owner.

The local task definition at 0605FB1C is (null,0605853C,060585AC,06058670). Update reads dragon state and descriptor-specific data; Draw loops over the dragon's bones and calls shared matrix routines before the model/shadow submission at 06009BB6. Delete uses the descriptor's NPC index and clears its work-area pointer only if it still refers to the retiring task (06058698..AC). Do not copy the E006 update/delete behavior wholesale: E022 has its own callbacks and additional data operations that remain to be mapped.

The model is borrowed, not owned by this stream child. The upstream type-3 decoder updates root translation and rotations, whereas type-1 streamed objects receive per-bone translation and rotation. stopPCMStreaming marks type-1 owners finished; it does not do so for type 3. Native E022 teardown must separately retire the dragon child, detach its stream slot and NPC pointer, and preserve the persistent dragon model and allocation. Do not send the borrowed model through the default streamed-model free path.

## Actor packet requirements

Complete E022.EPK scan confirms 1944 frames, each with one 20-byte camera command and one update for each of the four slots. The command lengths include the eight-byte command header.

| Slot | Allocation | Model bytes | Texture bytes | Hierarchy index | Static pose index | Pose command bytes |
| --- | --- | ---: | ---: | --- | --- | ---: |
| 0 | Borrowed dragon, type 3 | N/A | N/A | Existing model | Existing model | 392 |
| 1 | EPK type 1 | 13988 | 17792 | 04 | 4C | 212 |
| 2 | EPK type 1 | 15636 | 18912 | 04 | 4C | 212 |
| 3 | EPK type 1 | 716 | 17792 | 04 | 0C | 20 |

The 384-byte slot-zero payload corresponds to 32 twelve-byte records. The mounted dragon model's bone count and pose capacity must be checked before decoding; the packet extent alone does not prove the native model is compatible.

## Other startup evidence

06057444 creates the stream task via 0602FC06 with definition 0605E830 and publishes it at 06052660. 0605746C calls 0600E6B2 on the stream handle. 060569AC zeroes two town main-logic callbacks at offsets E8/EC; 060569BA restores 06054CFA and 060563F4. 0605BE98 accesses the existing display state at 0604B484 and invokes shared 06034C20/06034AAA twice with target 0x8000. Exact native display mapping and other scene-specific callbacks still need verification.

## Integration implications

The current include/lagi/e021_epk_preflight.h and e021_actor_admission.h contain E021-specific sizes, slot and endpoint checks. Do not merely rename E022.EPK and feed it to E021 admission. Reuse the shared hierarchy decoder and allocator checks after establishing E022-specific admission and type-3 pose extent handling. In particular, no synthetic allocation packet for slot 0 should be introduced.

Next: map the remaining startup/display and dragon update callbacks, implement bounded E022 preflight and borrowed-model lifetime services, then connect the real scene owner to the admission contract. Retain the loader hold and the E021 hardware baseline. No native runtime implementation, full Vita build or hardware validation claimed for this trace.
