# E.6D Forbidden Zone combat

Device candidate 56b0b19 on feature/forbidden-zone. E.6C entry confirmed by the tester. The 222400 and 220707 captures have identical SHA-256 hashes, so neither establishes which formation went underwater in the subsequent playthrough. Several groups use the Intruder Removal System message. Capture a fresh log.

## Disc 1 and adapter evidence

| Sub | Formation | Device checks |
| --- | --- | --- |
| 0 | Scavengers | SDON pattern 060A9FB4, forced shifts, provocation and rear volley after flank. Front WEAK. |
| 1, 2, 4 | Lazara | STK01 mirrored rows 060AA1B8, Laser, Laser Storm and flank evasion. Front and rear WEAK. |
| 3 | Lazara Skimmers | STK02 06059D48 cancels all four centre heights of -F000. Look for wakes, single dive, splash, Ray Blast and Energy Sphere. Rear WEAK. Front factor zero can prevent damage. |
| 5 | Lazara Hunting Group | Four of each, distinct altitudes. Verify both groups after the other dies. Laser, Laser Storm, Ray Blast and Laser Stream. Mixed skimmers use front WEAK. |
| 6–8 | Hellions | OZL 060A85C8 layouts, Stone Slasher contact and return. Neutral factors. |

The adapter publishes quadrant factors through native model damage and target pre-lock. No forced HUD marker. Check targeting separately from damage. The skimmer step and clamp come from 0605A8D0. Sphere, muzzle and wake sprites start at 060AA4C0, 060AA5A0 and 060AA728. The A7 arena uses the shared rotation draw and battle line table at +7C across the three maps. No field, transporter or boss activation changes.

## Remaining differences

Action scheduling, leader loss, attack power, projectile cadence, formation interpolation and the one-diver limit are provisional. Ray and Stream use shared trails. Shield and poor-evasion cues reposition the swarm without implementing a separate shield damage state. No claim of complete enemy AI or attack animation parity. The log reports decisions, target factors and surface crossings. It cannot prove visible water, lock-on, HUD, or projectile contact for spheres.

## Checks

Production Release with LAGI_FORBIDDEN_ZONE=ON. Passed generated startup test, C++17 tests/a7_encounters_test.cpp and tests/forbidden_zone_battle_data_test.py against Disc 1. VPK CRC, 54 entries, executable equality, combat and production markers verified. SHA-256 7ce70ea103b3c24b5e38e22b97f10018b860e24134932fab6a0ff2e948f47e23. Use Lagi_E6D_validation.html for hardware acceptance. Pending on Vita.
