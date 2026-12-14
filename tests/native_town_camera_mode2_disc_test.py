"""Verify the native mode 2 update, LCS wrapper and dispatch across Disc 1 towns."""
import struct
import sys
import zipfile

BASE = 0x06054000
MODES = {
    'CARA': 0x0606FEB8, 'CAMP': 0x0606BE00, 'ZOAH': 0x060981DC,
    'RUIN': 0x0605681C, 'EXCA': 0x06057760, 'SEEK': 0x0606FF2C,
}
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in MODES}

    def span(name, address, size):
        offset = address - BASE
        assert 0 <= offset <= len(overlays[name]) - size
        return overlays[name][offset:offset + size]

    def word(name, address):
        return struct.unpack('>H', span(name, address, 2))[0]

    def literal(name, address):
        opcode = word(name, address)
        assert opcode >> 12 == 0xD
        return struct.unpack('>I', span(name, ((address + 4) & ~3) + 4 * (opcode & 255), 4))[0]

    def branch(name, address):
        opcode = word(name, address)
        assert opcode >> 12 in (0xA, 0xB)
        return address + 4 + 2 * ((opcode & 0x7FF) - (opcode & 0x800))

    mode = span('CARA', MODES['CARA'], 0xE4)
    cursor = span('CARA', 0x0606F3EC, 0x62)
    for name, address in MODES.items():
        assert span(name, address, len(mode)) == mode
        dispatch = address - 0xF34
        assert word(name, dispatch + 0x1C) == 0x8802
        assert literal(name, dispatch + 0x4C) == address + 0xB0
        assert literal(name, dispatch + 0x52) == address
        assert branch(name, address + 0xBE) == address
        assert span(name, branch(name, address + 0xB6), len(cursor)) == cursor
        assert struct.unpack('>6H', span(name, address + 0xC2, 12)) == (
            0xF6, 0xEE, 0x5666, 0xFFF, 0x4800, 0x3000)
        assert struct.unpack('>5I', span(name, address + 0xD0, 20)) == (
            0x2D82D8, 0x060501B8, 0x20216E80, 0x06035644, 0x20217E80)
        print(name, hex(dispatch), hex(address))

print('PASS shared native mode 2 camera update, LCS and dispatch')
