# P1.4B.10F | Persistent field subdivision slots

## 10F.1 | Decision and ownership

Accept 10E (42df1eb, 20261220-223636) for this profile. 11 passes,
one failure, sustained 30 FPS through the slow A5 segment. A5 Full phase 4
missed 550/5447 intervals, all rebuilds, versus 273/1988 on 9E.
The first 809 smooth intervals affect the comparison. Dropping them gives
550/4638. The two captures have different routes and dwell times.
BaseStreamTotals recorded 3844 deferrals, 960.74 MiB gross and zero restores.
See [10E](P14B_10E_BASE_STREAMS.md) for the CPU source contract.

### Renderer audit

* The live mesh already reuses transformed vertex arrays by FieldPlacementKey.
  StaticPrefixPlacement describes actual emitted polygon ends. Only exact
  six-vertex-per-quad placements get a key. Unknown keys and moving geometry
  need no persistent identity. Azel still determines selection and order.
* prepare_vdp1_model validates material indices and maintains nine UV pairs
  per quad. The draw path validates XYZ against corners and shade against
  current Gouraud bits. Preserve these checks at physical addresses. Logical
  prefix validity can survive only while its physical mapping also survives.
* Both ordered and bucketed index copies must fetch the physical 24-index
  template. The output offset, visibility, runs, materials, lighting and
  command indices stay logical. Dynamic tail slots stay canonical.
* Follow [the lifetime audit](NEPTUNE_1D0_AUDIT.md) and the current renderer
  path through sceGxmEndScene, prepareRegisteredNativeMaterial and
  sceGxmFinish(g_probeContext). Keep the same render thread, mapped allocations,
  retirement and producer ownership. No GPU pointers in the slot history,
  asynchronous reuse, extra waits or capacity growth. Exclude alternate
  resident indices, split mirrors and geometry experiments.
* A miss can reuse data only via the existing exact physical tags. Loss of
  association drops the prefix proof. Buffer replacement drops physical tags.
  Keep prior cache and draw paths available with the option off.
