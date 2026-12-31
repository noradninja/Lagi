# E.6I.7 | Battle cloud scanline transfer

The Vita photos from 409f92d show curved, repeating bands across the cloud
plane. The previous priority correction exposed an existing byte-order
problem. No changes to blending, wave parameters, point sampling or layer
priority are included here.

Both Disc 1 overlays reference MAIN 06014274. The Azel update produces
224 native triples (X, Y and horizontal zoom) and reuses Y next frame.
The generated cinematic bar transfer is a byte copy. Neptune reads the
VRAM words big-endian. Publishing the ARM buffer directly reverses all
three components. For example native 16.16 unity 00010000 becomes
00000100, or 1/256, at the reader.

The A7_2 and first X0 environments now allocate a second 0xC00 bytes in
the same task allocation and register that half with the existing slot 1
transfer. After each native update the E011 serializer writes 672 words
before the queued transfer. The remaining 384 bytes are zero. This keeps
the original arithmetic, ownership, and X0 update condition intact.
Already serialized VDP2 transfers and ordinary A7 water remain unchanged.

In an MSVC developer shell run
`python tests/battle_cloud_test.py BUILD_DIR DISC_1_ZIP`.
The test uses the generated wave function with host fixed-point services,
the COMMON sine table, both PRG palettes, FNS_A7_2 tiles and map, and
the production shader translated to scalar C++ by the NBG0 fixture.
Across 120 frames per battle, out-of-range horizontal zoom counts went
from 26880 to 0. The corrected row decoder matched native X, Y and zoom.
Four full scalar rasters per battle agreed with direct VRAM decoding.
These checks do not exercise the Vita GPU or validate the separate RBG0
horizon. Compare sky motion in both battles on device and keep the log.
