# E.6A | Forbidden Zone entry

## A1 | Trace at cf2f7a1

The 20261214-014322 device log confirms WORLD arrival and dispatch for
selection 17, status 0x61. The native encounter table then reports field 4,
subfield 0. LagiFlight shows mode 3 and previous 0x4F. AzelScene repeats
13 tasks and zero submissions. The VDP1 trace prints status 97 in decimal.
The [Caravan audit](E5_CAMP_CARAVAN_MORPH_AUDIO_AUDIT.md) records the
successful unlock. Do not modify saves, story flags or WORLD destinations.

Pinned Azel common.cpp maps field 4 to FLD_A7.PRG. Generated
mainMenuDebugTasks.cpp clears gFieldOverlayFunction and retains only A3,
A5 and D5. The A7 sources are compiled but unreachable. Field 0x16
also selects A7 for Title Tutorial 2 and must remain outside this change.
Field 4 uses subfields 0..2, unlike the separate two-entry dispatcher.

Follow upstream overlayStart_FLD_A7, initField, script table 060861B0,
subfieldA7_0, script 0x1D, data tables 06083584 and 060824E8, camera
06080274 and startTasksA7_0. Leave Azel in charge of position, tasks,
music, camera, radar and exit. Preserve the normal field 4 dialog branch.

The [older A7 link audit](GOAL7_TUTORIALS_ITEMS.md) predates the shared
spline, ray, beam spark, ring and model context integrations. Repeat the
live link before adding services. Keep the existing 11 production settings
and isolate field admission from title and later overlays.

## A2–A3 | Entry candidate 54204ad

Build with `tools/build_vita.ps1 -ForbiddenZone -Jobs 16` in PowerShell.
The production-forbidden-zone folder is separate. Normal builds leave
LAGI_FORBIDDEN_ZONE off. With direct CMake, put -DLAGI_FORBIDDEN_ZONE=ON
after -C cmake/LagiProduction.cmake. The Caravan activation chain is required.

The live link required only drawHorizon. Use the shared upstream field
routine with checked plane/bank indexing and four initialized corners.
The transporter camera consumer remains a stub. Skip its unbounded copy
and report the counter. Avoid transporter interactions during this test.
No new save or unlock logic. No conclusion yet on A7 event completion.

## A4 | Verification and first device run

MSVC passed the clipping cases and both extracted generated dispatchers
(fields 0 through 22, subfields -2 through 4, plus A3, A5, D5 and B2).
The Vita release ELF contains A3, A5, D5, A7, subfieldA7_0 and drawHorizon.
All 54 VPK entries passed CRC and eboot.bin matches the SELF.
VPK SHA-256 fb9a68a0e2ad69cf2eef1faf685404f53a3164f206c54429a49556c60503e2b0.

Use [the offline checklist](Lagi_E6A_validation.html) with a fresh log.
The December 14 log stops after WORLD dispatch in the checker. A synthetic
ordered trace reaches active cells and submissions. The selected marker
precedes overlay start. Ready means the subfield initializer returned.
A heartbeat with submissions and active cells still requires visual checks.
Return the log and report even if entry stalls. Hardware validation pending.
