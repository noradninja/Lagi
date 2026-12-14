"""Verify Camp/Caravan script animation wrappers and the shop topic branch."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    camp = disc.read('TWN_CAMP.PRG')


def span(data, address, size):
    offset = address - BASE
    assert 0 <= offset <= len(data) - size
    return data[offset:offset + size]


for address, counterpart, length, count in (
        (0x06074250, 0x06070198, 0xD0, 156),
        (0x06074320, 0x06070268, 0x60, 51),
        (0x06074618, 0x06070560, 0x104, 754),
        (0x0607471C, 0x06070664, 0x94, 437)):
    reference = bytearray(span(camp, counterpart, length))
    if address == 0x06074618:
        assert reference[0x8C:0x90] == bytes.fromhex('0606f304')
        reference[0x8C:0x90] = bytes.fromhex('060733bc')
    assert span(cara, address, length) == reference
    assert sum(cara[i:i+4] == struct.pack('>I', address)
               for i in range(4, len(cara)-4, 4)) == count

# Every directly identified two-option shop prompt shares the same dispatch:
# add one to the zero-based choice, then switch-call three branches. Talk
# selects branch 2, not branch 1 (which starts the shop UI).
for menu, talk in ((0x0605B5AC, 0x0605B5FD), (0x0605B91C, 0x0605B96D),
                   (0x0605BB28, 0x0605BB79), (0x0605BE44, 0x0605BED5),
                   (0x0605C1BC, 0x0605C20D), (0x0605C48C, 0x0605C4DD)):
    assert span(cara, menu, 4) == bytes.fromhex('27020009')
    label = struct.unpack('>I', span(cara, menu+8, 4))[0]
    assert span(cara, label, 5) == b'Talk\0'
    assert span(cara, menu+12, 8) == bytes.fromhex('0e09000116030009')
    _, shop, actual_talk = struct.unpack('>3I', span(cara, menu+20, 12))
    assert shop == 0x0605AF24 and actual_talk == talk

print('PASS four shared NPC script wrappers and six authored shop topic switches')
