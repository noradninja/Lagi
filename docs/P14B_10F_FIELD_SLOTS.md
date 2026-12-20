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

## 10F.2 through 10F.5 | Field path

The fixed table accepts up to 512 placement ranges and 7281 complete U16
grids, subject to the existing smaller renderer bounds. It reserves surviving
addresses within the new static extent before assigning remaining polygons.
A duplicate cannot claim a reserved address twice. Shrinking can evict
slots. Invalid ranges or excess placements select the identity mapping.
After a changed mapping only the common address prefix can participate in
the old logical prefix proofs. Neither a key match nor a common address
alone authorizes any payload reuse.

VitaSDK arm-vita-eabi/include/psp2/gxm.h documents sceGxmFinish as blocking
the CPU until GPU rendering completes. This implementation relies on the
existing call and never stores a mapped pointer in the planner.

The fixed pacing profile resets both experimental switches. On an existing
Vita Release build, pass these options in order to test 10F.

    -C cmake/P14B9FixedPacing.cmake -DLAGI_NATIVE_DEFER_BASE_STREAMS=ON -DLAGI_FIELD_PERSISTENT_SLOTS=ON

## 10F.6 | Hardware gate

Release source 0a5a3da. [Offline checker](Lagi_P14B10F_validation.html).
FieldSlotTotals samples cumulative counters at the same frame as
BaseStreamTotals. kept counts reserved addresses. shifted is the subset
whose placement moved logically. uvHits and xyzHits count exact comparisons
that skipped updates at nonidentity addresses. These are different
populations. A high kept count alone does not establish a speedup.

Use the same device, clocks, A5 route, turns and dwell as 10E. Compare
the phase 4 late fraction and worst complete 120-interval reporting window
(10E 40/120, distinct from the sliding maximum 45/120). Check dynamic
geometry, light, texture flips, occlusion reveals and fallback views.
Retain 10E as the rollback until hardware validation.

22 host suites including 5000 randomized placement transitions, the ordered
command script and the offline checker passed. Vita syntax checked with
the switch off. Checker rejects the previous build and reproduces the
10E baseline when given synthetic slot headers and paired counters.
Verified all 54 archive entries, SELF equality and packaged markers.
VPK SHA-256
f68ae174e4565554c0e4baf10e9cb2b31b11be37b9e38a06a807f372395950ac
