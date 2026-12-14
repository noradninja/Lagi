"""Verify native shop entry, data selection and arithmetic across Disc 1 towns."""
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
    assert {'SHOP.FNT', 'SHOP.SCB', 'ITEM.FNT'} <= set(disc.namelist())


def span(name, address, size):
    offset = address - BASE
    assert 0 <= offset <= len(overlays[name]) - size
    return overlays[name][offset:offset + size]


def u16(name, address):
    return struct.unpack('>H', span(name, address, 2))[0]


def u32(name, address):
    return struct.unpack('>I', span(name, address, 4))[0]


def literal32(name, address):
    op = u16(name, address)
    assert op >> 12 == 0xD
    return u32(name, ((address + 4) & ~3) + 4 * (op & 255))


def literal16(name, address):
    op = u16(name, address)
    assert op >> 12 == 9
    return u16(name, address + 4 + 2 * (op & 255))


# These code spans (not an assertion of full task-body equivalence) have
# identical opcodes, and their shared data/allocator literals agree.
for name, entry in ENTRIES.items():
    delta = entry - ENTRY
    for address, size in ((ENTRY, 0x16), (0x06077510, 0x22),
                          (0x06076C58, 0x24), (0x06076E08, 0x76),
                          (0x060779DE, 0x68), (0x0607767E, 0x12),
                          (0x060776D4, 0x0E), (0x060777DA, 0x30),
                          (0x060778C0, 0x3E)):
        assert span(name, address + delta, size) == span('CARA', address, size), (name, hex(address))
    for address, target in ((ENTRY, 0x0605264C), (0x06077514, 0x0020C3F6),
                            (0x06076C58, 0x0020C3F6), (0x06076E08, 0x0020EFBC),
                            (0x060778C4, 9999999), (0x060779E8, 0x0604A3F8)):
        assert literal32(name, address + delta) == target
    for address, value in ((0x060777DC, 0x2FC), (0x060778C0, 0x2FC),
                           (0x060779EC, 0x2C4), (0x060779FC, 0x276)):
        assert literal16(name, address + delta) == value
    assert span(name, 0x060778E2 + delta, 2) == bytes.fromhex('4001')  # half unit price
    assert span(name, 0x06077680 + delta, 2) == bytes.fromhex('e263')  # max count 99
    assert span(name, 0x06077686 + delta, 2) == bytes.fromhex('e109')  # quantity 9
    assert span(name, 0x060776DC + delta, 2) == bytes.fromhex('e209')  # sell quantity 9

    # Native presentation: verify code spans plus absolute shared service
    # literals; the relocated art pointers are separately checked by art test.
    for address, size in ((0x06076506, 0x24), (0x0607653A, 0x58),
                          (0x06077B14, 0x28), (0x06077B44, 0x2C)):
        assert span(name, address + delta, size) == span('CARA', address, size)
    for address, target in ((0x0607650C, 0x3FFF7FFF), (0x0607651A, 0x012F456F),
                            (0x06076524, 0x06032DAC), (0x0607652A, 0x25E6E000),
                            (0x0607652C, 0x06028A26), (0x06076558, 0x25E7FFFE),
                            (0x06076572, 0x8000), (0x06076580, 0x3FFFF),
                            (0x06077B24, 0x0600FC14), (0x06077B2C, 0x25F00C00),
                            (0x06077B30, 0x0602FD7A), (0x06077B36, 0x25E70000),
                            (0x06077B3A, 0x0601016C), (0x06077B4C, 0x06024FD8),
                            (0x06077B6A, 0x06024FD8)):
        assert literal32(name, address + delta) == target
    assert literal16(name, 0x06077B14 + delta) == 0x800
    assert literal16(name, 0x06077B2A + delta) == 0x120
    # MOV.L stores both exact cycle patterns, not bitwise AND masks.
    assert span(name, 0x06076516 + delta, 2) == bytes.fromhex('2242')
    assert span(name, 0x06076520 + delta, 2) == bytes.fromhex('2342')

    # Input state dispatch and button precedence. Compare code-only ranges
    # (skip literal pools containing relocated overlay-local addresses).
    for address, size in ((0x06077284, 0x7C), (0x06077320, 0x1F0),
                          (0x060775D4, 0x26), (0x06077614, 0x102),
                          (0x06077728, 0x16), (0x060778FE, 0x76),
                          (0x06077998, 0x36)):
        assert span(name, address + delta, size) == span('CARA', address, size), (name, hex(address))
    assert literal32(name, 0x06077298 + delta) == 0x060501B8
    assert span(name, 0x06077346 + delta, 4) == bytes.fromhex('8544c886')
    assert span(name, 0x06077504 + delta, 4) == bytes.fromhex('8544c806')
    assert span(name, 0x060775D8 + delta, 4) == bytes.fromhex('85462028')
    assert span(name, 0x060776F4 + delta, 4) == bytes.fromhex('85462038')
    assert span(name, 0x06076CB6 + delta, 6) == bytes.fromhex('620072fba08a')
    assert span(name, 0x06076DF2 + delta, 6) == bytes.fromhex('62007205a041')
    assert span(name, 0x06077274 + delta, 4) == bytes.fromhex('e00280ea')
    assert span(name, 0x060779B2 + delta, 10) == bytes.fromhex('84ea70ff80ea600e4015')

    # Native creation is a sibling of the script owner, not a child of
    # the task that the shop pauses. Its Update/Draw/Delete are distinct.
    assert span(name, 0x06077A46 + delta, 0x5A) == span('CARA', 0x06077A46, 0x5A)
    assert literal32(name, 0x06077A48 + delta) == 0x0602FA66
    definition = literal32(name, 0x06077A5E + delta)
    assert struct.unpack('>4I', span(name, definition, 16)) == (
        0, 0x06077284 + delta, 0x060779DE + delta, 0x060779E4 + delta)
    assert literal32(name, 0x06077A64 + delta) == 0x0605264C
    assert span(name, 0x06077A70 + delta, 8) == bytes.fromhex('73e8513521bb1315')
    assert span(name, 0x06077A2E + delta, 8) == bytes.fromhex('60e020088d03e102')

# MAIN startScriptTask writes the native script owner into 0605264C.
def main_span(a, n):
    return main[a - 0x06006000:a - 0x06006000 + n]

assert main_span(0x060304EC, 2) == bytes.fromhex('de38')
assert main_span(0x060305D0, 4) == bytes.fromhex('0605264c')
assert main_span(0x060304FA, 2) == bytes.fromhex('2e02')
# Native allocator appends through the anchor's next-sibling link.
assert main_span(0x0602FA8A, 16) == bytes.fromhex('55f175e86453654225588bfb24e2e400')

# CARA shared shop script branches select exactly four stock descriptors.
for site, descriptor in ((0x0605AF38, 0x06083A10), (0x0605AF60, 0x060839D8),
                         (0x0605AF88, 0x060839A4), (0x0605AFA0, 0x06083978)):
    assert span('CARA', site-4, 4) == bytes.fromhex('07020009')
    assert u32('CARA', site) == ENTRY
    assert u32('CARA', site+4) == descriptor and u32('CARA', site+8) == 0
for offset, label in ((0, b'Buy Item'), (12, b'Sell Item'), (24, b'Buy Gun Part'),
                      (40, b'Sell Gun Part'), (56, b'Switch Sell/Buy')):
    assert span('CARA', 0x06087F28 + offset, len(label)+1) == label + b'\0'
assert struct.unpack_from('>I', common, 0xEFBC)[0] == 0x20EE74
assert struct.unpack_from('>I', common, 0xEFC8)[0] == 0x20EFAA
print('PASS native shop entry and arithmetic anchors across 12 overlays; authored CARA branches and shared sale tables')
