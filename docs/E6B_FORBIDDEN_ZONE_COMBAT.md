# E.6B | Forbidden Zone regular encounters

The E.6A device report on 54204ad passed 11 checks. Exit and re-entry
were untested. The 20261222-003122 log reaches field 4, subfield 0,
story bit 89 clear, selector 00208764, root 00207D84 and row 00207C54.
The transporter camera warning occurs before the battle. Loading under
white then requests overlay 2, sub-battle 2 with riders 1 and 2. The
startup gate rejects BTL_A7.PRG. Keep the original encounter counters,
WORLD unlock and save flags.

## Disc 1 trace

The overlay's nine 32-byte entries at 060A8414 each reference a single
formation and an arena callback. The pinned Azel dispatcher recognizes
only 06057A2A and leaves its actor factory unfinished. Use the shared
battle engine, model and hotpoint readers, meter and damage services.
A7 selects its own assets and plane commands. The existing A5 rotation
draw supplies the two camera passes. Battle music remains in Azel.

| Sub | Factory | NPC files | Actors | FNS/FRS suffix |
|---|---|---|---:|---|
| 0 | 06057A2A | SDON | 3 | 1 |
| 1, 4 | 060587AC | STK01 | 5 | 2 |
| 2 | 060587AC | STK01 | 5 | 0 |
| 3 | 06059D14 | STK02 | 6 | 0 |
| 5 | 0605B566 | STK01 and STK02 | 4 pairs | 2 |
| 6–8 | 06054250 | OZL | 3 | 1 |

The three map initializers at 06056D8C, 060565B0 and 06055D00 load
suffixes 1, 2 and 0 respectively. The last one conflicts with the
upstream comment suggesting suffix 3. Verify the PRG pointers, paired
bundles, bone counts, targeting, COMMON HP, trail tables and VRAM bounds
with python tests/forbidden_zone_battle_data_test.py <Disc-1-files.zip>.
No game data is committed.

## First combat build 033b46d

Run tools/build_vita.ps1 -ForbiddenZone -Jobs 16. Production without
the switch omits A7. The Release archive has 54 entries with valid CRCs,
and eboot.bin matches the linked SELF. SHA-256
8bdf55aebd9d6969eac19d7b1fa46ae9e41892e1a770ab55e1007cfa57a3c788.

Use [the checklist](Lagi_E6B_validation.html) and keep the original save.
The checker reports starts, actor registrations, turns, impacts, defeats
and subsequent field heartbeats. Inspect rewards and controls manually.
An allocation failure requests the engine's flash-chip exit path.

This is a first playable test candidate. The attack scheduler selects one
living actor per turn and uses provisional timing, aim, damage and movement.
It omits the original coordinated volleys, paired links, special attack
scripts, detailed kill animations and some arena effects. Laser tables
060AA160, 060AF684 and 060AA978 feed the existing homing trail renderer.
The separate BTL_A7_2 boss, transporter camera and full story progression
remain outside this checkpoint. Hardware results pending.

## E.6C | Correct battle entry under the white loading cover

In the 20261223-220707 device log the field reaches full white at line
3435. Overlay 2 sub-battle 3 passes preflight and generic data loads at
3444. No A7 PRG load or BattleStartup enter follows. The 119 submissions
come from the outgoing field. The transporter warning predates this event.

The generated battleOverlayTask_Draw retained an empty A7 branch after
the CMake fallback removed its upstream factory. It incremented m0 to 2
without a task. The runtime correctly retained white while the engine
pointer was missing. E.6C.1 removes the duplicate dispatch list. After
preflight and font setup the existing checked factory must succeed before
m0 advances. No change to fade timing, boss admission or encounter rules.

Build b071f2f with -ForbiddenZone. In an MSVC shell run
tests/battle_startup_test.ps1 -BattleBuild cmake-build-vita-production-forbidden-zone
and repeat for cmake-build-vita-production. The old generated Draw failed
the mocked A7 factory retry check. Both corrected modes passed. The test
covers all nine A7 entries, unsupported A7_2, fonts and cover release.
It does not execute the real Vita battle task. The Disc 1 data test and
VPK archive and SELF checks also passed.

Use [the E.6C checklist](Lagi_E6C_validation.html). Confirm the white
screen clears, models appear, and combat and flight resume. If stalled,
collect the log before restarting. Look for BattleStartup enter, then
BattleEntryPhase and A7Combat. Hardware result pending.
