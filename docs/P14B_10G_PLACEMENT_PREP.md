# P1.4B.10G | Placement preparation

## 10G.1 | Evidence and scope

10F source 0a5a3da, log 20261220-231001. Seven passes, A5 sustained
30 FPS failed, six untested including alternate views. Keep 10F as
comparison only. A5 Full phase 4 missed 300/4241 (7.07%), worst complete
window 32/120. 299 ordinary misses were rebuilds. Frame 7504 spent
485217 us in sceGxmEndScene on a retained frame, 31 vblanks overall.
Cause unknown. Garil sub 2 missed 28/457. Dwell and route differ from 10E.

[10F](P14B_10F_FIELD_SLOTS.md) retained 1800220/1863474 static addresses,
including 1137026 after offsets changed. It still traverses UV tags and
rechecks visible corners. Median sampled subdivision preparation was
1458 us including planning (23 samples). The existing ordered gourIndexUs
starts at tPayload and ends after drawing. Use separate plan clocks.

### Reuse boundary

* [Earlier resident work](NEPTUNE_ARCHITECTURE.md) uses separate geometry,
  certificates, split streams and alternate draws. Keep those disabled.
  Operate on the existing CPU metadata and interleaved slots only.
* The bridge publishes immutable adapted model generations. Exact placements
  require generation, model, transform, offset, identity and emitted size.
  Unknown or changing geometry stays on the existing path. Movement in
  logical order is safe only when every physical address survives.
* Keep the active material signature, texture refresh and dirty generation
  checks. Check current ordered bindings before skipping subdivision UVs.
  Never transfer validity from a hidden quad that has yet to receive XYZ.
* Preserve the draw visibility walk, current corner lighting, blending,
  logical order, GPU storage and retirement. Continue 10F fallback on any
  missing proof. Hardware timing and regression checks remain required.

## 10G.2 through 10G.5 | Implementation

The planner emits an old logical start only if all slots were reserved by
the exact key. A partially evicted placement or duplicate that lost a
reservation cannot qualify. Before truncation the renderer snapshots prior
bindings and logical XYZ validity into bounded CPU arrays. The next
eligible Full rebuild also requires retained texture storage, unchanged
ordered bindings, prior mapped Full state, valid topology and live field
ownership. An intact placement jumps the UV walk and copies its validity
bits. Unseen positions remain invalid until first visible. Current lighting,
material refresh and ordered index copies are still mandatory.

Sampled comparisons check exact UV dimensions, flip and previously valid
XYZ corners against CPU slot tags on plan 1 modulo 64 and append samples.
A PlacementFault disables further bypass in the process. Return the raw
log for any fault. FieldEndStall records field EndScene calls >=10000 us.
No GPU synchronization change.

PlacementPrep totals cover rebuilds in each complete 120-interval window.
Use only windows with a matching 120-interval Full phase 4 A5 context.
slotUs measures the slot planner. materialUs covers active validation
including refresh. uvUs includes topology, proof work and UV traversal
excluding planner time. indexUs covers ordered index and run construction.
xyzTransferred counts visible suffix quads that avoided XYZ checks.
Exact UV and XYZ hit counts from 10F exclude the new bypass.
Do not add these costs to parent frame timings.

## 10G.6 | Device gate

Source e2620db, [offline checklist](Lagi_P14B10G_validation.html).
Use the existing Vita Release configuration with these options in order.

    -C cmake/P14B9FixedPacing.cmake -DLAGI_NATIVE_DEFER_BASE_STREAMS=ON -DLAGI_FIELD_PERSISTENT_SLOTS=ON -DLAGI_FIELD_PLACEMENT_PREP=ON

To return to 10F omit the last option while reapplying the profile.
The new option defaults off. Verify subarea 2, repeat A5 turns and menu
transitions at prior clocks, cycle alternate views and complete the missed
10F regression checks. Confirm nonzero bypass and audit coverage before
attributing changes. The log ending 002008 duplicates 231001 and 001953
has BankTrial enabled. Neither is an independent 10F comparison.

23 host suites passed including 21087 complete matches over 5000 randomized
transitions in the new test, plus native ordering and option-off Vita syntax.
Checked all 54 VPK entries, SELF equality and embedded markers. The offline
checker passed the packaged format and reproduced the 10F reference with
synthetic preparation rows. Hardware validation pending. VPK SHA-256
63b5211fda9e0799f0616eaf68c8007715c7d72f5f6a2c891f88cc753350c805
