# E.6H.21B-C - native gun target readiness and regression

Capture e6hlagigarilbattle.log: lines 6161-6174 record mode 16 -> 0,
submode 0 -> 1 -> 2, six zero-index target observations followed by three
positive indices. The remaining capture stays at submode 2 while
presentation runs at ~29.97 FPS. Generated native gun selection has no
case 2. In case 1 an empty selected-count branch skipped the body and
fell through to the energy-consumption arm, incrementing 1 to 2.

Native service repair: keep selection work conditional on a nonempty
published snapshot; keep the existing cancellation/input lock path
available independently of snapshot readiness. The existing confirm
gate now also requires a positive published count. If no valid target
exists, stay in selection: do not consume energy, fabricate a target,
retarget, force a timeout, or introduce a new gameplay submode. All
existing camera-reset and mode-return calls are unchanged. The separate
pre-existing direct special-weapon submode-2 route is not resolved by
this fix and was not exercised by this capture.

Tests (MSVC /W4 /WX): generated selection arm extracted and compiled
against a minimal service mock, with empty/temporarily unavailable
registry, stale positive slot with zero count, cancel and cancel lock,
publication recovery, inactive slot, confirm lock, normal confirm, and
no same-update fall-through: PASS. Existing native_target_snapshot_test:
PASS. Vita Release diagnostic build: PASS. Actual input and camera
behavior require hardware confirmation. No formation data is changed.
