"""Check the native shop's dynamic drawing anchors on the supplied Disc 1."""
import struct
import sys
import zipfile

BASE = 0x06054000
ENTRY = 0x06077C80
ENTRIES = dict(CAMP=0x06073BC8, CARA=ENTRY, E006=0x0605DBAC,
               E011=0x0605EC58, E014=0x0605DEF8, E021=0x0605E528,
               E022=0x0605DC40, EXCA=0x0605F528, JIRI=0x0605DC68,
               RUIN=0x0605E5E4, SEEK=0x06077CF4, ZOAH=0x0609FFA4)
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in ENTRIES}
    common = disc.read('COMMON.DAT')
    main = disc.read('1ST_READ.PRG')


def span(name, address, size):
    offset = address - BASE
    assert 0 <= offset <= len(overlays[name]) - size
    return overlays[name][offset:offset + size]


def literal(name, address):
    op = struct.unpack('>H', span(name, address, 2))[0]
    assert op >> 12 == 0xd
    return struct.unpack('>I', span(name, ((address + 4) & ~3) + 4 * (op & 255), 4))[0]


for name, entry in ENTRIES.items():
    delta = entry - ENTRY
    for address, size in ((0x06076594, 0x32), (0x06076696, 0x5A),
                          (0x06076728, 0x48), (0x06076770, 0x42),
                          (0x06076AEC, 0x92), (0x06076BFA, 0x8C),
                          (0x06076ECE, 0x40), (0x06076F24, 0x90),
                          (0x06076FB0, 0x6A), (0x06077040, 0x74),
                          (0x060770BE, 0x60)):
        assert span(name, address + delta, size) == span('CARA', address, size), (name, hex(address))
    for address, expected in ((0x06076B08, 0xE50B), (0x06076B22, 0xE40D),
                              (0x06076B4A, 0xE422), (0x060766AC, 0xE411),
                              (0x060766CC, 0xE417), (0x0607677E, 0xE41C),
                              (0x06076FD6, 0xE41E), (0x06076FEE, 0xE41F),
                              (0x060770D0, 0xE402)):
        assert span(name, address + delta, 2) == struct.pack('>H', expected)
    for address, target in ((0x06076AEC, 0x060353E6), (0x06076AF8, 0x060353FE),
                            (0x06076B14, 0x06024D58), (0x06076B3C, 0x06024866),
                            (0x06076A48, 0x06025104), (0x060770F2, 0x06025104),
                            (0x060770DC, 0x06025334), (0x06076EDC, 0x25E6E000)):
        assert literal(name, address + delta) == target
    for address, value in ((0x0607671C, b'STOCK'),):
        # 0607671C is the literal itself, rather than the instruction.
        a = struct.unpack('>I', span(name, address + delta, 4))[0]
        assert span(name, a, len(value)+1) == value + b'\0'
    for address, label in ((0x06077146, b'Buy Item'), (0x0607714C, b'Buy Gun Part'),
                           (0x06077166, b'Sell Item'), (0x0607716C, b'Sell Gun Part'),
                           (0x06077178, b'Switch Sell/Buy')):
        ptr = literal(name, address + delta)
        a = struct.unpack('>I', span(name, ptr, 4))[0]
        assert span(name, a, len(label)+1) == label + b'\0'

# Native icon lookup uses COMMON object type then the table at 216E58.
assert struct.unpack_from('>10I', common, 0x16E58) == tuple(range(10))
assert main[0x06025126-0x06006000:0x06025130-0x06006000] == bytes.fromhex('e720e62ce500b01b6453')
for id in list(range(1, 57)) + list(range(58, 66)):
    assert common[0xC3F5+12*id] < 10
    a, b = struct.unpack_from('>II', common, 0xC3F8+12*id)
    for address, width in ((a, 17), (b, 40)):
        offset = address - 0x200000
        assert 0 <= offset < len(common)
        s = common[offset:common.index(0, offset)]
        assert s and all(32 <= x < 127 or x == 10 for x in s) and b'%' not in s
        assert max(map(len, s.split(b'\n'))) <= width
        assert len(s.split(b'\n')) <= (1 if address == a else 2)
print('PASS shop dynamic text, icon, font, cursor and map anchors across 12 overlays')
