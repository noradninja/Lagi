# E.6G: field callback boundary and battle lighting

## Accepted device observations

E.6F: transporter camera tracks correctly (confirmed by Josh). During Forbidden
Zone battles the colored-light debug view renders black meshes, despite working
shot/laser transient lighting. Field lighting is correct. Keep the accepted
camera and existing renderer paths intact.

The E.6F crash dump identified an instruction fetch at guest address 06055B74.
The field interaction boundary allowed a raw SH-2 address to reach a native
callback invocation. Other unresolved addresses observed in the source audit:
0605975A, 0605A3A4, 0605E70A, 0605DBB8. This is independent of GPU lighting.
The existing source ownership gap identified in E.6F remains open.

## Native safety boundary

- Recognize demonstrated guest work-RAM addresses before publishing LCS targets
  or consuming an already-active interaction.
- Keep raw callback identity; log unavailable/rejected rather than invoke it.
- Do not decrement interaction charges, mark success, grant items or advance
  a script for an unresolved callback. Cancel through the existing list service,
  preserving the active successor before unlinking.
- Real native callbacks and null callbacks retain their existing behavior.
- This is containment, not callback implementation. Some environment items may
  no longer be lockable; completion of their interactions is NOT validated.
  The guard does not certify arbitrary native addresses or replace upstream work.

## Lighting evidence

The supplied A7 program passes authored records to the existing common service
in all three map initializations. The helper's 108 instruction words through
its return delay slot match the corresponding earlier battle helper. Static
data test checks literal loads, branch instructions, record bounds/clip values,
helper equivalence and the generated single call.

| Map | Record | Call/branch | Shared helper |
|---|---|---|---|
| 0 | 060A9EA0 | 060571FE | 0607F008 |
| 1 | 060A8F04 | 06056A02 | 0607F008 |
| 2 | 060A8EC4 | 06056132 | 0607F008 |

The existing battle grid environment service initializes color, three falloff
vectors, light angles, interpolation state and near/far clipping. Its shared
draw path already consumes those fields. The arena setup had omitted that
service; the new connection reads the original map record rather than providing
synthetic defaults. Weapon lights use an independent transient path. No changes
to Neptune, shading precision, palette, combat progression or camera.

BattleEnvironmentLight records the actual populated grid values and clip
distances, or rejected=missing-grid. A nonzero logged light is not proof of
displayed pixels. Clip changes are intentional inputs of the existing service;
inspect geometry, depth, water and horizon after entering battle, not just color.

## Gate

Release production configuration with LAGI_FORBIDDEN_ZONE=ON. Compare ordinary
and colored-light views in each reachable arena, transient lights, field return,
supported interactions, and availability of the item involved in the crash.
Confirm no false reward or progress on an unavailable interaction. Recheck
transporter cameras and palettes as regressions. Use the E.6G checklist and
capture the full device log and any new dump. Do not call this complete
Forbidden Zone restoration; missing authoritative handlers remain a blocker.
