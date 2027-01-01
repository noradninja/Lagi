# E.6I.11 | Atolm and battle presentation

## Hardware baseline

E.6I.10 at 8d1ebb8 restored the existing all-keys save and transitioned
to the center encounter. Josh stopped there. Escort combat and victory
were untested in that run. The log recorded 444/222/222/166 MHz in
ARM/GPU/BUS/XBAR order and 333/41/222/111 after clean exit. The 500 MHz
request was rejected. E.6I.11 keeps the existing clock policy.

## Disc 1 checks

* BTL_X0 0605E690 constructs the task. The orbit starts at hotpoint 2
  with the offset at 060B7518. The signed step is ±0xDA740.
* 0605E8B0 advances the target, camera, fades, bolt emission and recovery.
  The target vector stays in the task for the homing children. Use the
  existing enemy bolt implementation at 060A09EC. The update counter is
  absolute, including wind-up. The first shot is at 20. After every third
  volley the interval drops by two above five, then by one down to one.
  Volley 100 is at 184. Without the shield, a hit-lane attack adds 49
  visual bolts after 135. Only even zero-based volleys can carry damage.
  The rear blind quadrant is remapped by the existing command to a miss.
  The native zero-step light change is applied immediately to avoid
  dividing by zero in the interpolation helper.
* The attack hides body and rider on update 70 and restores them on 226.
  While hidden, the shared pose walk continues to update beam sources.
  Ordinary hit reactions should keep the mesh visible. AD.MCB offsets
  20C and 21C have 39 bones and flags 0019. The ordinary pose path skips
  scale while the interpolation path always multiplies by it. Initialize
  the missing channel to unity at model allocation. Preserve animated scale.
* Recovery finishes on 252. The existing 0605F1D8 delete callback releases
  the camera and signals the engine. Look for [X0Rage] delete, [X0Body]
  state changes and any [X0Missing]. Other X0 attack stubs remain separate.

## Presentation candidates

* Keep nonzero authored sprite extents at least one native pixel when
  fixed-point projection truncates them to zero. Zero authored extents
  remain zero. Earlier half=0 log values could also mean one pixel.
  The extent field now distinguishes these cases. Do not add emitters.
* NBG0 returns opaque RGB or transparent black on all samples. Disable
  destination blending only for the intermediate resolve. Full coverage
  saves a CPU clear of 384 × 224 × 4 bytes per resolve. Keep the clear for
  partial and empty clips and retain the final additive composite.
  Compare the same camera sweep at matching clocks. No measured gain yet.
* Keep the sky origin within the authored strip when projected horizons
  leave the map. The A5 and A7 sky pages have blank lower halves.
  Only horizon-relative B-plane scroll changes. Ground selection, wave
  phase, field skies and the A5 boss dual-perspective gradient are unchanged.
  Validate steep pitch and roll as well as a normal horizon.

## Reproduction

Use the E.6I.10 Release configuration, pinned Azel 4cebb24b and center
AzelLib e00955ef. Run the following from the repository with BUILD and
DISC set to the configured build and the local Disc 1 archive.

```sh
python tests/x0_pose_test.py "$BUILD" "$DISC"
python tests/x0_disc_test.py "$BUILD" "$DISC"
python tests/a7_field_particles_trace_test.py "$DISC" "$BUILD"
python tests/battle_cloud_test.py "$BUILD" "$DISC"
for fixture in x0_rage battle_sky particle_extent garil_gigralyph_hidden_draw garil_gigralyph_interpolated_draw
do
    c++ -std=c++20 -Iinclude "tests/${fixture}_test.cpp" -o "$BUILD/$fixture" && "$BUILD/$fixture" || exit 1
done
```

The host attack fixture records requests to the bolt service. It cannot
validate collision, actual HP loss, visibility, task scheduling or frame
pacing on hardware. Keep a copy of the pre-encounter save. Test a hit,
the rear miss, command return and another turn before testing victory.
