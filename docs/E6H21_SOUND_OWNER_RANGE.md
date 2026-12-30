# E.6H.21A - native sound owner range safety

Baseline: E.6H.20C (e1e7254). Capture e6hlagifbkey.log (2834 lines):
eight outgoing start requests at count 0 (2290-2307); first release
0 -> 255 (2426), then 255 -> 248 (2514); return gate sees 248
(2684), increments to 249, and never requests travel audio. The
independent arrival request is present (2793-2797).

Repair only native unsigned bookkeeping: release at zero stays zero,
acquisition cannot wrap at the representational limit, completion checks
actual zero rather than interpreting a high unsigned value as negative.
Existing request sites, order, IDs, task states, timing, and callbacks
remain unchanged. Outgoing requests are not converted into new owners:
their existing zero-count stop requests remain unchanged. This is a
range guard, not a claim of reconstructed authored sound ownership.
No change to sound playback/mixer or disc data.

Checks: MSVC /W4 /WX native_sound_owner_count_test PASS (empty release,
sequential and overlapping owners, representational limits); generated
field_sound_owner_generated_test PASS (same six requests, three existing
mutations and three zero gates). Vita Release diagnostic VPK build PASS.

Hardware acceptance: existing outgoing and arrival audio unchanged;
return's existing start request present and audible; no owner wrap;
return completion brings count to zero. Audible playback is unverified
until the device test.
