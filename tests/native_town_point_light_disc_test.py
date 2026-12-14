"""Verify positional light setup and draw contracts against extracted Disc 1."""
import struct
import sys
import zipfile

BASE = 0x06054000
SETUPS = {
    'CARA': 0x06075D5C, 'CAMP': 0x06071CA4, 'ZOAH': 0x0609E080,
    'RUIN': 0x0605C6C0, 'EXCA': 0x0605D604, 'SEEK': 0x06075DD0,
}
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in SETUPS}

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

    setup = span('CAMP', SETUPS['CAMP'], 0x4E)
    draw = span('CAMP', 0x06072210, 0x30)
    for name, address in SETUPS.items():
        assert span(name, address, len(setup)) == setup
        assert literal(name, address + 4) == 0x0605265C
        draw_address = literal(name, address + 0x1C)
        assert literal(name, address + 0x36) == 0x0601E0B4
        assert span(name, draw_address, len(draw)) == draw
        assert tuple(literal(name, draw_address + i) for i in (4, 0x16, 0x20)) == (
            0x06036034, 0x0601E200, 0x0601DF14)
        print(name, hex(address), hex(draw_address))

print('PASS shared native positional light setup and draw contracts')
