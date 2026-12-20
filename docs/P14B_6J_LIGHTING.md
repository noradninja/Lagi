# P1.4B.6J — production lighting candidate

## J.1 — decision from fd9c442

Device log 20261220-011532 passed 16 controls and 8192 grid cells.
85 checks matched 60571 quads (51839 visibly lit corners). Visual
acceptance remains open. 251 of 335 groups matched. GPU lost 111/111
heavy and 75/75 light groups. Heavy CPU/GPU medians 35252.5/37090 us
for render plus tasks. Paired penalty 1850.5 us, CPU first 1929.25 us,
GPU first 1789 us. All 97 heavy groups with identical request and
visibility counts favored CPU. The only overall GPU win was group 411
with a large first CPU spike. Neither heavy path met 33333 us.

Heavy GPU gather, emission and upload cost 7249 us combined by paired
median. Even subtracting wait and readback at fixed other costs leaves
35611 us. Keep the verified separate pass available for diagnostics.
No workload switch. Preserve CPU defaults.
