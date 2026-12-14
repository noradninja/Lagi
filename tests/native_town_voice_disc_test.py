"""Verify the native town voice creator and Caravan's static voice references."""
import struct
import sys
import zipfile

BASE = 0x06054000
CREATORS = dict(CARA=0x060715FA, CAMP=0x0606D542, ZOAH=0x0609991E,
                RUIN=0x06057F5E, EXCA=0x06058EA2, SEEK=0x0607166E)
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in CREATORS}
    files = {info.filename: info.file_size for info in disc.infolist()}


def span(name, address, size):
    offset = address - BASE
    assert 0 <= offset <= len(overlays[name]) - size
    return overlays[name][offset:offset + size]


def literal(name, address):
    opcode = struct.unpack('>H', span(name, address, 2))[0]
    assert opcode >> 12 == 0xD
    return struct.unpack('>I', span(name, ((address + 4) & ~3) + 4 * (opcode & 255), 4))[0]


reference = span('CARA', CREATORS['CARA'], 0x3E)
for name, entry in CREATORS.items():
    assert span(name, entry, 0x3E) == reference, name
    for offset, target in ((4, 0x0604A284), (6, 0x06052660), (0x1A, 0x06052658),
                           (0x22, 0x0602FC06), (0x2E, 0x0600E6B2)):
        assert literal(name, entry + offset) == target, (name, hex(offset))
    definition = literal(name, entry + 0x20)
    assert BASE <= definition <= BASE + len(overlays[name]) - 16
    init, update, draw, delete = struct.unpack('>4I', span(name, definition, 16))
    assert not update and draw + 0x42 == delete
    assert span(name, draw, 0x42) == span('CARA', 0x060713C8, 0x42)
    assert span(name, draw + 2, 2) == bytes.fromhex('e504')  # MOV #4,R5
    assert literal(name, draw + 0x12) == 0x0600F308  # raw PCM update
    assert literal(name, draw + 0x22) == 0x0600F5D8  # playback state

# Aligned literal references only, not an assertion that every branch is
# feasible in setup 0 or that every voice asset belongs to Disc 1.
cara = overlays['CARA']
names = set()
sites = 0
for i in range(4, len(cara) - 8, 4):
    if cara[i:i + 4] != struct.pack('>I', CREATORS['CARA']):
        continue
    assert cara[i - 4:i] == bytes.fromhex('07010009') or cara[i - 3:i] == bytes.fromhex('070109')
    arg = struct.unpack_from('>I', cara, i + 4)[0] - BASE
    assert 0 <= arg < len(cara)
    name = cara[arg:cara.index(b'\0', arg)].decode('ascii')
    assert name.endswith('.PCM')
    names.add(name)
    sites += 1
present = names & files.keys()
assert sites == 294 and len(names) == 255 and len(present) == 96
assert all(files[name] > 0 and files[name] % 2 == 0 for name in present)
# Native zero-argument dialogue close wrapper is a tail branch to the
# same close callback already bound for the EPK path.
assert span('CARA', 0x06071638, 4) == bytes.fromhex('af840009')
assert 0x06071638 + 4 + 2 * (0xF84 - 0x1000) == 0x06071544
assert span('CARA', 0x06072C54, 8) == bytes.fromhex('0700000906071638')
print(f'PASS six native voice creators; {sites} static sites, {len(names)} names, {len(present)} Disc 1 assets')
