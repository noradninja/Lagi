# Garil Lathum and boss victory audit (2D.3–2D.4)

## Source identities

Disc 1 COMMON.DAT, base 00200000, table 002005DC with 14-hex-byte entries:
- 01: BTL_A5.PRG (18 subbattles).
- 11 hex: BTL_A5_2.PRG (one subbattle).
- 12 hex: BTL_A5_3.PRG (one subbattle).

Azel battleManager.cpp remapBattleOverlayId maps overlay 1/subbattle 11 hex to 11 hex/subbattle zero; overlay 1/subbattle 10 hex to 12 hex/subbattle zero. These are distinct from Pgoraias subbattle 0F.

## Lathum source audit

At d0e6147, native-build CMake already replaces the BTL_A5_3_data.cpp placeholder Init, Update, Draw, storage and factory. It includes typed rig, draw, damage, emergence, reaction, turn, projectile, ring, three attacks, death and update services. No evidence from the current hardware checkpoint warrants replacing these implementations.

The existing update publishes formation activity for model phases 0/1, and phase 2 emits dying ambient particles. It selects death mode 11 through lagiUpdateLathumDeath. The latter starts the meter death flags, retires group targetables, waits for engine intro/attack readiness, sets a 240-update counter, restores camera, signals attack animation finished, and eventually hides the body after its 15-update counter. Verify that the engine does not enter results prematurely during these phases; do not change this order based solely on a missing Gigra actor. Full original-callback and hardware verification remains open.

## Separate boss-result progression gap

Azel battleEngine.cpp battleEngine_checkBattleCompletion owns the formation-running count and result-screen/formation-transition selection. The original battle-specific actors must keep publishing activity through any handoff or death cinematic; they must not directly write victory bits as a shortcut.

Azel battleResultScreen.cpp battleResultScreen_updateSub17 explicitly branches for overlay 11/subbattle zero (along with several other boss encounters) to an Unimplemented boss-victory progression task. The native CMake patch implements reward, rating, growth, berserk, result display, dismissal and fade behavior, but does not replace this boss-victory branch. Therefore Gigra's death alone is not sufficient to restore post-battle story progression. Trace the original BTL_A3 generic result routine at 06061318 and its boss-specific callees before implementing that branch.

Azel battleEnd.cpp FUN_BTL_A3__0605fc74 applies existing victory bookkeeping, including byte 12 mask 40 for overlay 11/subbattle zero and byte 12 mask 80 for overlay 12/subbattle zero. BattleEnd_delete invokes it after normal end handling unless engine flag 10000 is set. Those are bookkeeping boundaries, not evidence of the complete story event. Do not set either at encounter initialization or when Gigralyph reaches its first transition.

Remaining 2D.4 work: implement the native boss result task, verify reward and dragon-level ownership, trace the original manager/field return and cinematic flags in the PRGs, then exercise the full sequence on hardware. Do not write a guessed progression bit or bypass the result task.

This is a source audit, not full runtime parity or a hardware acceptance claim. No Lathum runtime changes were made.
