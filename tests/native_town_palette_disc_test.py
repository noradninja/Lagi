"""Verify common native timed CRAM callback and descriptor on extracted Disc 1."""
import struct
import sys
import zipfile

BASE = 0x06054000
ENTRIES = dict(CARA=0x06070F28, CAMP=0x0606CE70, ZOAH=0x0609924C,
               RUIN=0x0605788C, EXCA=0x060587D0, SEEK=0x06070F9C)
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in ENTRIES}


def span(name, address, length):
    offset = address - BASE
    assert 0 <= offset <= len(overlays[name]) - length
    return overlays[name][offset:offset + length]


def u32(name, address):
    return struct.unpack('>I', span(name, address, 4))[0]


# Both creators and the cutscene draw body, including literal pool.
ref = ENTRIES['CARA']
reference = span('CARA', ref, 0x1F0)
for name, address in ENTRIES.items():
    actual = span(name, address, 0x1F0)
    relocated = bytearray(reference)
    for offset in (0xB4, 0xC0, 0xC4, 0x1DC, 0x1E0, 0x1EC):
        relocated[offset:offset + 4] = actual[offset:offset + 4]
    assert relocated == actual, name
    assert u32(name, address + 0xC0) == u32(name, address + 0x1DC)
    assert u32(name, address + 0xC4) == u32(name, address + 0x1EC)
    assert u32(name, address + 0xC4) - u32(name, address + 0xC0) == 0x3E
    definition = u32(name, address + 0x1E0)
    assert struct.unpack('>4I', span(name, definition, 16)) == (0, 0, address, 0)
    assert u32(name, address + 0xB4) == definition - 16
    assert struct.unpack('>2I', span(name, address + 0xC8, 8)) == (0x0602FD7A, 0x25F00000)
    # CMP/PL after decrement: remaining > 0 holds; zero emits next frame.
    assert span(name, address + 0x44, 6) == bytes.fromhex('72ff42158f02')
    assert span(name, address + 0x174, 4) == bytes.fromhex('8532600d')
    assert span(name, address + 0x102, 4) == bytes.fromhex('2ee8893c')
    print(name, hex(address), hex(address + 0x19E))

# One aligned creator call in CARA, with the expected authored descriptor.
creator = ref + 0x19E
sites = [BASE + i for i in range(0, len(overlays['CARA']) - 8, 4)
         if u32('CARA', BASE + i) == creator]
assert sites == [0x06054204]
assert u32('CARA', sites[0] - 4) == 0x07010009
assert u32('CARA', sites[0] + 4) == 0x06082BB8
print('PASS shared native cutscene palette body, owner, clock and CARA script site')
