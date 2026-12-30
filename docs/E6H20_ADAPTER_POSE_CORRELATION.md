# E.6H.20C — bounded adapter pose / shared owner correlation

The new shared quadrant capture can report the target owner identity,
but the prior E.6H target-factor samples cannot join to an actor pose.
At the existing adapter decision, quadrant-change and turn markers,
observe the real live actors with their native base-owner identity,
formation age, engine quadrant and radar status, actor rotation and
position, dragon position, depth and flags. The values are in their
existing native coordinate spaces. They are not a derivation of the
source program's orientation or behavior rules.

The new A7ActorPose records are bounded to 512 per process. They are
only on the existing event paths and do not alter selection, targeting,
movement, effects, timing, damage, audio or radar publications. They
provide no new authoritative owner implementation. Compare the actual
shared NativeQuadrant and NativeTargetQuadrant lines to the matching
actor/owner events within a battle; do not use pointer addresses across
epochs. No change to the native renderer or guard.

Verification: static event attachment check PASS; E.6F and E.6G
offline diagnostic log parsers PASS; Vita Release build PASS.
The source-level counter/pose hypotheses now need a short device
capture, rather than another speculative behavior or duration change.

## Next hardware checkpoint

1. Use the same save and launch the trace-enabled build, then capture
   a short transporter cycle. Capture a failed or silent return if it
   occurs naturally. The FieldSoundOwner start/stop/gate and mutations
   should explain whether there is a missing request or a driver issue.
2. In one previously validated Valley or Garil encounter, orbit the
   enemy through all four quadrants; note observed marker/radar state.
3. Repeat in the available Forbidden Zone encounters, including a
   skimmer encounter and the detection effect if they arise naturally.
   Do not assume a given index represents a physical heading or that a
   particular authored behavior must occur. Capture what actually occurs.
4. Return to the field, confirm no regressions in the known lighting,
   palette, particles and camera. Do not force guarded interactions.

Separate runs are preferable for the bounded traces; avoid deriving
performance from an instrumented candidate. The next implementation
decision depends on this evidence and the source/native owner contracts.
The missing original-game owner handlers and next-area progression are
not claimed restored.
