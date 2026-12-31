# E.6I.8 Forbidden Zone field particles

The existing transporter task creates a trail at startup and another after
all eight segments return. Its initial effect receives a stop flag after
four revolutions. Use the native work area member for that flag, since the
ARM object has a base class before the Saturn fields.

FLD_A7.PRG 06056FF8 transforms both ends of each live segment. The active
count is read at +4, while +0 is allocation capacity. The existing updater
adds one slot every four ticks up to 60. The draw bridge follows 06056E7C,
using the shared fixed-point line projector and VDP1 context 0. The command
is 1006/05C4/AD42 with mesh and endpoint colors FFFF and 9060 from
06084258. Neptune now applies the biased RGB555 offsets on shaded lines.
The original field tasks own timing, positions, and lifetime.

For the separate sprite pool, 06056BC2 passes count 32 and area 2 to
06076EA8. That function forwards the area to 1ST_READ.PRG 0601224E,
which clamps indices above 2. The former area 1 selected a different
character address for particle textures. This corrects the pool setup.
The scattered points in the reference still need visual identification.
No extra emitter has been added.

Run python tests/a7_field_particles_trace_test.py DISC_ZIP BUILD_DIR
after configuring with Forbidden Zone enabled. Also run native_line_color_test
and garil_boss_growth_line_test with the latter given 1ST_READ.PRG.

On hardware compare field flight before and after activation. Record the
points separately from key wakes and beam sparks. Check the initial trails
drain and the later streaks move from the transporter with correct depth
during a pan. Inspect [A7Pool] at state changes and [A7Trail] for live vs
submitted segments. Emission counts alone cannot establish visibility.
