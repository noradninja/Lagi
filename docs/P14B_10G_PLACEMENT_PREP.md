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
