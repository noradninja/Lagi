# P1.4B.6H - corner parity and input transport

## H.1. Receipt for 84b1028

Device log 2026-12-19 221713. Point case 0 returned a blank pixel.
Triangle coverage passed startup and served all 83 live samples. Three
idle samples had no eligible geometry. 66212 of 66224 tested quads
matched. CPU results protected 12 quads (12 corners, 24 channels,
peak difference two codes). 53847 of 53884 visibly point-lit corners
were on accepted quads. There were no missing pixels on the triangle
path, skips, unsupported quads or overflows. The supplied HTML was the
checker itself. No manual visual result was recorded.

Among 36 samples above 4400 primary requests, medians in microseconds
were 7478 CPU reference, 13535.5 pack, 357 submit, 2073 wait and 2387
compare. Median input was 1900032 bytes. The 11 samples at 800-1400
requests used 450048 bytes and 3469 us packing. Pack exceeded the CPU
reference on every active sample. Keep synchronous readback diagnostic.

GpuLightDelta reported one input per failing publication, six in total.
The Camp example had floored squared distance 225. The five Caravan
examples had 900. Reducing the root from 15 to 14 or 30 to 29 reproduces
all six observed RGB555 differences. The log did not expose intermediate
shader results or the second mismatching corner on each publication.
Treat the root explanation as a testable hypothesis. See
native_gpu_lighting_cases.h and native_gpu_lighting_roots_test.cpp.

## H.2. Arithmetic

In native_corner_light_v.cg, compare the square of the floored root
and its successor against the floored distance. Repair a one-step error
on either side. The existing near/far test is unchanged. Host checks
cover every integer distance below 2^24 at the float square root and
its immediate neighbors. The comparison is bounded. It cannot certify
the device's dot, divide, sqrt or signed conversion. All six captured
inputs now run on the device with CPU expectations. Two additional
controls exercise 224 and 899, immediately below the failing squares.
The original eight cases remain, giving 16 in total.

## H.3. Coverage

Build independent sce_vp_psp2 programs for PSIZE 1, PSIZE 2 and a
triangle version without PSIZE. Try them in that order. The point
centers are at half a pixel and one pixel respectively inside each
2x2 cell. The triangle uses the existing half-cell coverage. The
shader output and the front/back GXM widths agree on point size.
Each attempt owns its resources and releases them after retirement
before another attempt. Scene begin/end errors stop the probe.

Each candidate must draw all 8192 cells into the private RGBA target.
The first 16 test lighting and the remaining 8176 encode their unique
addresses in the three channels. Check alpha and expected codes at the
same sample site used by live readback. GpuLightGrid reports missing and
wrong cells, total covered pixels and the first 2x2 cell. GpuLightCoverage
reports each attempt, including any shader patch failure. GpuLightProbe
reports the selected path. A triangle-only result is useful diagnostic
evidence and leaves the single-point objective open.

## H.4-5. Dynamic inputs and timing

VitaSDK psp2/gxm.h supplies the unnormalized S16 format, two independent
vertex streams, point width calls and vertex default uniform reservations.
Use the same named-array binding pattern as the existing NBG0 state.
Compiler and header acceptance do not establish runtime support.

* Static atlas positions occupy a separate float2 stream, generated once
  per coverage attempt. Original corner data uses float3 delta, float3
  signed material/depth seed and three signed 16-bit normal components
  plus padding. No conversion of the full seed to a signed short.
* Share a five-float4 block for range, threshold, directional state,
  prepared basis and point color across consecutive submitted polygons
  with the same immutable light slot. Recompute at a slot change. No
  sorting or sharing across publications. The previous expanded layout
  remains as the test reference and for discrepancy reporting.
* Prepare in cached memory and upload with one copy to the mapped stream.
  The private pass now issues one draw per span plus 16 separate controls.
  Draw count and the cost of vertex uniforms may offset input savings.
  CPU comparison, exact quad admission and original subdivision are unchanged.
* bytes is dynamic vertex data including controls. uniformBytes counts
  logical parameter bytes, excluding alignment, static positions, indices
  and driver overhead. Neither field measures bus traffic. For 1235
  quads, 4956 corners including controls cost 158592 bytes as points
  or 475776 bytes as triangles, before uniforms. Compare with 1900032
  bytes in H.1, which had eight controls.
* Compare per-sample packUs + uploadUs to the old packUs. Include
  submitUs and waitUs to check whether the gain survives submission.
  verifyUs and cpuUs still run alongside the candidate. No live bypass
  or production FPS conclusion follows from this synchronous test.

## H.6. Hardware gate

Implementation ce054ce on feature/field-geometry-cache. From the
[6G build configuration](P14B_6_GPU_LIGHTING.md), keep
LAGI_NATIVE_GPU_LIGHTING_AUDIT=ON and LAGI_NATIVE_INDEXED_LIGHTING_AUDIT=OFF.
Regenerate with CMake and build Lagi.vpk-vpk. All three shaders build
from one source, without fastprecision. The GPU audit still defaults off.

Use the [offline checklist](Lagi_P14B6H_validation.html) and one fresh
startup log. Hold Camp for 30 seconds. In Caravan hold entrance and
reverse NPC views 30 seconds each, pan slowly three times, then hold
flame and sky for 30 seconds. Return the original log and report even
if point coverage fails. Capture video for visual regressions. An
unrecoverable initialization failure only needs the available log.

Require a successful grid on the selected path, zero live discrepancies,
no missing samples, skips, unsupported or overflow quads, matching
litApplied and lit with nonzero heavy coverage, and manual visual parity.
Separate any failed point attempt from the selected result. Check
packing, upload, uniform submission and retirement together before
designing a production experiment.

Host validation passed all eleven MSVC suites, including 65536 randomized
compact/expanded comparisons, full atlas addresses, slot transitions,
six regression inputs and 50331648 bounded root estimates. Disabled ARM
syntax passed. Release compiled, linked and packaged. Verified 54 archive
entries, CRC, embedded SELF, all three distinct GXP binaries and expected
parameters in the linked ELF. Fourteen checker fixtures passed. Device
execution pending.

VPK SHA-256 0aed2c1848d188d8347c8f7fd0037e0d6fc0db56a3d1bb6189695c46f2f4017b.
