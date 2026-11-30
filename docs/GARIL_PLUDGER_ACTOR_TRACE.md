# Pludger actor initialization and resource trace

Original Disc 1 BTL_A5.PRG, load base 06054000. Decoded with Azel PDS_Tool SH-2 disassembler. Continuation of GARIL_PHASE2_ENCOUNTER_TRACE.md.

## 0605565C lead

- Original task descriptor 060AD68C: init 06055754, update 06055810, draw 06055988. Stores variant at CC. Selects identical (0,6000,0) vectors at 060AD674 for the two variants, copied to both +6C and +94.
- Init calls 0607125E/0607134A/06071300 with descriptor 060AD058 (NPC slot A, name index 14, 3 models, metadata byte 9). Model rows at 060AD020, animations at 060AD038, pose/metadata pointers at 060AD04C. Slots 4/8/8C with per-model row values 178/17C/200. The first two models have distinct data pointers 060ACC40 and 060ACCB4. Do not substitute the existing Nanyd model list.
- Init sets model frame byte A0=0, scale A4=10000, flags/state fields A8/C4=0, orientation C8=2, C9=0.
- Each update adds the local offset at +6C to battle center (0605582A..06055866), publishes orientation C8 into flags bits 16–17, advances model index A0 modulo 33 and reads a model key at 060AD630+index*2. The table is 8, C, 10, ... 88. The model-key cycle is distinct from skeleton animation.
- Draw loops three models, branches on the per-model visibility byte +68 and composes the authored model-specific matrix stack. The secondary attachments are not interchangeable with the primary model.

## 0605D37C members

Descriptor 060B1094: init 0605D598, update 0605D66C, draw 0605E14C. Controller passes member index 0–9, R6=R7=0, and variant as stack argument. Member height table 060B1080: 30,29,26,24,22,20,17,15,13,10. Radius table 060B108A: 22,27,35,20,27,23,30,23,33,23.

Normal factory path consumes four native RNG values:
1. Mask to 0FFFFFFF for orbit phase D4. Use angle bits 16–27 with original fixed-point cosine and sine; multiply by radius byte << 12. Height is the height byte << 12.
2. Top five bits plus 25 to drift timer C2.
3. Bit 08000000 chooses the sign branch.
4. OR F0000000 or AND 0FFFFFFF according to preceding branch, multiply signed value by 028F into CC.

Initial local offset also copied to A0/A4/A8. Rotation Y at +20 is set from 04000000 minus orbit phase D4. Other factory modes R6!=0 have separate positioning and must not be substituted for the normal formation path. Factory RNG is distinct from subsequent init RNG at 0605D5E6.

Member init descriptor 060AD0E0 (slot 2, name index F, one model). Model row 060AD0D4, model key 4, metadata 2C, pointer 060AD080; animation list 060AD0DC starts at 34. Update 0605D66C updates targetables and world position from local offsets plus battle center, invokes 0605E19E, then dispatches states 0,1,B. State 0 uses nested phases 0..4 at 0605D71C. State 1 enters 0605DA5C; state B enters 0605DEEC. Draw 0605E14C checks visibility, transforms the model, and invokes the common model callback. 0605E19E writes byte 0A to each targetable at +60 and invokes the shared damage/death check; when it returns nonzero, sets actor flag 1 and plays sound 65.

## Implementation and validation

garil_multi_actor_seed.h transcribes the normal factory arithmetic and lead model cycle as typed, independently testable functions. It does not invent actor allocation, targetables, or state transitions. The caller must use original disc byte tables and the existing runtime RNG/trig services. Host test compiled and ran with C++17, -Wall -Wextra -Werror, address and undefined behavior sanitizers; 80 table/quadrant/sign cases, 32 timer values, and two lead animation cycles. No runtime factory wiring, full host build or Vita test yet. Next: complete member state 0/1/B transitions and lead damage/attachment draw using the shared model service, then wire controller and actor factories as one coherent runtime change.
