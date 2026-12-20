# P1.4B.7 — native frame pacing

## 7A — 6J disposition

8a0ebc3, device log 20261220-163012, all nine manual checks passed.
Video still showed 20 FPS on both populated angles and 30 on open
views. Heavy transforms reused 23173 of 56373 misses. Heavy lighting
median 8877 us, render 31734 us, final finish interval 7850 us.
Keep temporal point reuse off (already default). No measured win.

Correction to the earlier estimate of a 2510 us deficit. The 35843 us
median of render plus tasks describes work. It is not a measurement of
elapsed frame time. Producer tasks can overlap the previous render.
Use display intervals and measure the gap before the next render.
