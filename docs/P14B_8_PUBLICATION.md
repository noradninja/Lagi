# P1.4B.8 publication and frame deadlines

## 8A | 7E device decision

Release e49d971, 20261220-173442, 2744 sampled intervals. See
[P1.4B.7](P14B_7_FRAME_PACING.md) for eligibility and pairing.
Heavy mode 2 composite (>4400 tests) recovered 1093 / 1094.5 us median
render time by order (107 / 90 matches). 28 matched intervals recovered
two vblanks, none regressed. Late counts 229/230 vs 189/232. Median
pre + render + post measured per sample fell from 34680 to 33586 us.
The last on-time and first late observations with overlap were 33161
and 33174 us. This boundary is empirical. Both median intervals were
about 50 ms. Other mode 2 matched savings were +38 / -36 us.

Garil 3/4 late counts rose from 22/103 to 37/96 with only six matches
in one order. Retain overlap as a candidate pending controlled holds.
Field 3/0, 3/2, 3/4 and 2/0 build medians went from roughly 4.70,
3.89, 3.96, 2.64 ms on time to 7.91, 5.88, 7.91, 6.46 ms late.
The largest final wait (17847 us, publication 12112) was on time.
Final wait includes exposed retirement. Draw count and finish alone
cannot explain misses. Sampled video supports 20 FPS in populated
Caravan and 30 with large foreground fire in an open view. Manual
visual acceptance outstanding. No change to production defaults.

## 8B | Ownership and publication

In 7E, SnapshotText stage 6360 reported scope 0, full, 129 copied
blocks and zero partial stages. SnapshotTextPublish 3240 reported
417960 cumulative copied blocks (3240 x 129). Later stages 8160 and
12960 still copied 129 each. The background snapshot already uses
pointer exchange. The independent text image was copied from Azel to
staging, then copied again under the slot (524288 VRAM + 4096 CRAM).
Only the second copy is targeted. Its share of publish time is unknown.

The producer waits for free, publishes resources, submissions, models
and sprite order in lagi_render_bridge.cpp, captures control, then
publishes the renderer snapshot. BankDetail.bridge spans the first
part after free through entry to presentation_publish_frame. text
covers bank selection and copy debt through clearing the mask. Both
are inside publish, which is generally inside pre. Keep the free/ready
protocol and display fences intact.

The trial exchanges two existing banks only for complete scope-zero
publications in modes 1-3 without menu, save layout or retention request.
The returned bank can be stale. A scope-zero stage always overwrites
both arrays. Restore from the immutable front before scoped staging,
movie publication or frontend overwrite. Repeated publish without a
new stage has no debt. Frontend writes restore full debt. Line scroll,
registers, background generations and native control stay independent.
The host test covers rotation, skipped stages, partial edits and restore.

## 8C | Geometry timing

Join BankDetail and ClearPace by pub. The existing buildNativeSceneFrame
timers measure scan/classification, static cache work, dynamic object
append, Edge, validation (including texture refresh), and GPU resource
preparation/upload. These omit some bookkeeping. Compare by area,
render target and on-time vs late, within each arm. Do not add refresh
to validation, or tasks to pre. Capture one sample every five eligible
publications without adding per-object timers.

## 8D | Background and bandwidth audit

prepareSceneVdp2Background updates GPU-visible raw blocks. raw is bytes,
prepare is elapsed us. renderSceneVdp2BackgroundPass can skip disabled
planes (path 0) or reuse retired matching scanline output (1). Otherwise
(2) it zeroes a linear ABGR8 CDRAM surface, begins a separate GXM
scene, draws and ends it. The same storage is sampled later. 352 x 224
active at pitch 384 means 344064 bytes of CPU writes per zero. zero is
inside rbg, which includes CPU submission. nbg is timed separately.
Neither reports isolated GPU duration. Preserve the clear until alpha,
discard and coverage including shared frontend uses are proven safe.
No new pass drains, shader changes, MRT assumptions or field exceptions.

[PowerVR synchronization](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/synchronisation.html)
and [tile storage guidance](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/using-multiple-render-targets-efficiently.html)
motivate avoiding forced serialization and tracking external memory.
These are general principles. GXM call order, formats and sizes above
come from neptune_renderer.cpp and the VitaSDK headers. No inference
of SGX tile capacity, hardware bandwidth or GPU time from GL examples.

## 8E | Hardware gate

[Offline checker](Lagi_P14B8_validation.html). Release 7f841a3,
FULLRES, NATIVE_CLEAR_OVERLAP and TEXT_BANK_TRIAL on, NATIVE_CLEAR_TRIAL,
GPU_PASS_TIMING and VDP2_INCREMENTAL_VERIFY off (LAGI_ prefix).
Keep Full view and clocks constant. Every 30 publications use copy,
exchange, exchange, copy. The checker excludes fallbacks, pairs only
within 3 percent of visible, polygon and primary counts and requires
matching background path, mode, workload band, area and composite.
Review both orders and recovered vs lost deadlines per location.
Require correct text, colors, movies, transitions and battle return.
Do not promote on a shorter copy alone. Recheck 3/4 independently
before accepting clear overlap globally.

Release linked, archive CRC passed (54 entries), eboot equals SELF,
decompressed markers checked. VPK SHA-256
c73cd810307a442feb2b088940818fbdb680fd268c4872de5968d19aa582df3c.
Default renderer Vita syntax passed. 15 MSVC suites including banks
passed, plus dirty mask, copy debt, incremental staging and portable
block comparison (MSVC builtin memcpy mapped to memcpy). Offline
checker passed both orders and 12 invalid/insufficient scenarios.

PowerShell script execution failed authorization on this host. Used
Python extraction and MSVC for the C++ menu, scroll and decoder cases.
NBG2 mixer, 9213952 staging pixels, NBG3 row assertions and 5184
untagged decoder cases passed. No disc signature or sanitizer rerun.
Hardware cadence and visual validation remain open.
