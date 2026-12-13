"""Validate original palette track descriptors and instruction anchors."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    zoah = disc.read('TWN_ZOAH.PRG')

def u16(data, address):
    return struct.unpack_from('>H', data, address - BASE)[0]

def u32(data, address):
    return struct.unpack_from('>I', data, address - BASE)[0]

assert tuple(u32(cara, 0x06086748 + 4*i) for i in range(4)) == (0, 0, 0x06070F28, 0)
# Native initialization: index/hold zero, descriptor at +0, clock at +4.
assert [u16(cara, a) for a in (0x060710EA, 0x060710EC, 0x060710F2, 0x060710F4, 0x060710F6)] == [0x1E43, 0x1E42, 0x2E32, 0x7001, 0x1E01]
for data, decrement, flags, duration, dma in (
    (cara, 0x06070F6C, 0x0607103A, 0x0607109C, 0x06070FF0),
    (zoah, 0x060990EA, 0x060991A2, 0x0609920E, 0x060991D8),
):
    assert u16(data, decrement) & 0xF0FF == 0x70FF
    assert u16(data, flags) == 0x8408
    assert u16(data, duration) == 0x8532
    assert u32(data, dma) == 0x0602FD7A and u32(data, dma+4) == 0x25F00000
# Authored descriptor and frame table (not an external recreation).
descriptor = 0x06082BB8
assert u16(cara, descriptor) == 64
assert cara[descriptor + 8 - BASE] == 1
entry = u32(cara, descriptor + 4)
assert entry == 0x06082B30
frames = []
while u32(cara, entry):
    source = u32(cara, entry)
    assert BASE <= source <= BASE + len(cara) - 32
    frames.append((source, u16(cara, entry + 4)))
    entry += 8
assert len(frames) == 16 and [d for _, d in frames] == [20] + [2]*15
assert 64 * 32 == 0x800
assert sum(d for _, d in frames) == 50
print('PASS original Caravan descriptor: 16 palette frames, CRAM 0x800, 50 hold ticks, one shot; shared Zoah stepping anchors')
