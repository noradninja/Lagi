"""Verify shared interpolated root-track initialization in extracted Disc 1."""
import struct
import sys
import zipfile

BASE = 0x06006000
with zipfile.ZipFile(sys.argv[1]) as disc:
    main = disc.read('1ST_READ.PRG')


def word(address):
    return struct.unpack_from('>H', main, address - BASE)[0]


def literal(address):
    opcode = word(address)
    assert opcode >> 12 == 0xD
    return struct.unpack_from('>I', main, ((address + 4) & ~3) + 4 * (opcode & 255) - BASE)[0]


# Both interpolated modes test model flag 4 and execute identical seed code.
a, b = 0x0602265A, 0x06022762
assert main[a-BASE:a-BASE+0x32] == main[b-BASE:b-BASE+0x32]
assert literal(0x06022638) == literal(0x06022740) == 0x06022D44
for entry in (a, b):
    assert word(entry + 4) == 0xC804  # TST #4,R0
    assert word(entry + 6) == 0x8914  # flag clear: default pose branch
    for call, store, track_offset, store_op in (
        (0xE, 0x12, 0x7448, 0x2E02),
        (0x1C, 0x22, 0x7454, 0x1E01),
        (0x2A, 0x30, 0x7460, 0x1E02),
    ):
        assert word(entry + call) == 0x4C0B  # JSR @R12
        assert word(entry + call + 2) == track_offset
        assert word(entry + store) == store_op  # returned sample -> root axis
    assert word(entry + 0x2E) == 0xA017  # skip default pose branch
# Shared signed frame >= count-1 check skips the next-track sample.
for address, target in ((0x060226CE, 0x06022700), (0x060227D6, 0x0602280E)):
    assert word(address) == 0x3033  # CMP/GE R3,R0
    opcode = word(address + 2)
    assert opcode >> 8 == 0x89
    assert address + 6 + 2 * (opcode & 255) == target
print('PASS native mode4/5 root flag, track calls, seed stores and terminal guard')
