"""Compare relocated native town routines in the user's extracted Disc 1 zip."""
import struct
import sys
import zipfile

BASE = 0x06054000

with zipfile.ZipFile(sys.argv[1]) as disc:
    def span(name, address, size):
        data = disc.read('TWN_' + name + '.PRG')
        offset = address - BASE
        assert 0 <= offset <= len(data) - size
        return data[offset:offset + size]

    def word(name, address):
        return struct.unpack('>H', span(name, address, 2))[0]

    def literal(name, address):
        opcode = word(name, address)
        assert opcode >> 12 == 0xD
        return struct.unpack('>I', span(name, ((address + 4) & ~3) + 4 * (opcode & 255), 4))[0]

    walk = span('CARA', 0x06070CC6, 0xF2)
    for name, address in (('RUIN', 0x0605762A), ('EXCA', 0x0605856E),
                          ('CAMP', 0x0606CC0E), ('ZOAH', 0x06098FEA),
                          ('SEEK', 0x06070D3A)):
        assert span(name, address, len(walk)) == walk
    assert word('CARA', 0x06070D9E) == 0x000B
    assert literal('CARA', 0x06070D5E) == 0x06035644

    # Fixed position + angle bounds, then a tail call into shared tracking.
    assert span('CARA', 0x06070738, 0x3C) == span('ZOAH', 0x06098A5C, 0x3C)
    assert literal('CARA', 0x06070738) == literal('ZOAH', 0x06098A5C) == 0x06052658
    assert literal('CARA', 0x06070768) == 0x0606EF84
    assert literal('ZOAH', 0x06098A8C) == 0x060972A8
    assert word('CARA', 0x06070772) == 0x8072  # mode 1 in the tail-call delay slot

    # Time-interpolated light setup and all four relocated helper entries.
    assert span('CARA', 0x06075CDA, 0x48) == span('ZOAH', 0x0609DFFE, 0x48)
    for a, b in ((0x06075D40, 0x0609E064), (0x06075D44, 0x0609E068),
                 (0x06075D54, 0x0609E078), (0x06075D58, 0x0609E07C)):
        ca = struct.unpack('>I', span('CARA', a, 4))[0]
        zo = struct.unpack('>I', span('ZOAH', b, 4))[0]
        assert zo - ca == 0x28324
        assert span('CARA', ca, 0x300) == span('ZOAH', zo, 0x300)

print('PASS shared native automatic walk, fixed camera and interpolated light code')
