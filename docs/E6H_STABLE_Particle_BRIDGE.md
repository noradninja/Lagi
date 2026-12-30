# E.6H.19B — Stable native PRG particle resource ownership

The actual existing field particle reader `a7GetOrParseQuadList` returns a
pointer to the vector object inside a growing vector of key/value pairs.
Field pool allocation passes that value to particleInitSub; sAnimatedQuad
**retains** the pointer for later update and draw. On cache growth,
reallocation can invalidate that already-published vector pointer even if
the vector's data allocation itself is moved intact. The old key also uses
only the Saturn offset, not the loaded image identity.

This is a concrete native data-bridge lifetime defect. It affects the
existing field beam/charge and other native field effect consumers. It is
not established as the cause of any particular device visual report.
The battle actor adapter's separate underwater/detection behavior is not
modified by this change.

Reuse the established BTL_A3_2 immutable-resource cache pattern. The shared
StableOverlayResourceCache owns stable map nodes keyed by image identity and
offset. Both the existing A3 battle particle and A7 field particle bridges
use it, with the existing initVdp1Quad data reader. No raw data or assets
are stored in the repository; the loaded overlay remains the data owner.
This cache is for process-lifetime, immutable overlay images only; no
eviction while tasks borrow values, no cross-image lookup, no interpreter.
No per-frame update/draw, scheduling, timing, actor, progression, material
or rendering changes.

Host fixture retains pointers against 8,192 more insertions across two
synthetic images and tests repeated same-key hits and distinct image
identity, including stable internal payload address. PASS. Generated source
checks for both bridges PASS; Release Vita build PASS. Existing native link
audit PASS (374 compile entries, 54 VPK entries, no host-only diagnostic
code). Device validation of existing field particle behavior is pending.

No unresolved guest interaction callback has been enabled.
