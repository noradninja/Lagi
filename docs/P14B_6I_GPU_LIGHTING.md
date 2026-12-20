# P1.4B.6I - independent lighting comparison

## I.1. Acceptance of ce054ce

The 2026-12-20 003443 device log passed the one-pixel program first,
all 16 controls including six archived discrepancies, and all 8192
grid cells. 110 active observations, 3 empty, 80110 exact quads,
320440 corners, 61047 visibly point-lit. No missing pixels, channel
errors, fallback, skips, overflow or unsupported polygons. Accept
observed device arithmetic and point coverage. No manual checklist
was supplied and this cannot prove all possible inputs.

In 32 heavy observations (>4400 primary tests), median pack plus upload
was 6249.5 us vs 13535.5 previously. Median through retirement was
8248 us vs 15985.5 previously. CPU reference was 7859.5 us. Within
each observation, GPU through retirement lost by a median 207 us.
Only three heavy observations favored the GPU before comparison.
Readback/verification still cost a median 2396 us. All 32 ordinary
heavy ScenePerf samples exceeded 33333 us in render plus tasks
(median 35566.5). The CPU path remained active on every frame.

At 4892 requests, 12 frame-cache reports had median 3046 hits, 1846
misses. The compact GPU gather transformed every requested corner.
Retain the exact slot + world-bit identity rule. Earlier per-native-index
and cross-light experiments are recorded separately and stay off.

## Decision

Run a diagnostic comparison of independent paths, gated by full checks
on the same publication. Preserve the CPU default outside this build.
Require device evidence for performance, errors and visual behavior
before the subsequent production test. A shorter GPU wait by itself
does not establish a faster frame.
