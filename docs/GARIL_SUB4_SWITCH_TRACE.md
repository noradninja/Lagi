# Garil subarea 4 switch restoration

FLD_A5.PRG 060582D0/060582EA create two 0x68 tasks (descriptor 06098FC4). The original placement descriptors at 06098F24 and 06098F44 select switch indices 0/1. Their LCS callbacks 06058156 remove the covered geometry, start debris and hide the target. The pending rotation update at 06057F86 commits original story bits 0x6EA/0x6EB only when the angle is within 0xB60B6 of its goal. These bits are independently persisted. Collision and draw use their original tables at 06098F64..06098FB3. Parent LCS inspection selects scripts 6–9 using the original byte 0x70 flags and completion IDs 0x5BB–0x5BE. The tornado task is a separate native task; this change does not synthesize its completion or bypass the two switches.

Native debris impact dust callback (0605F6F0) is not represented in the shared host debris parameter API; dust on impact remains a known parity gap. Runtime validation pending.
