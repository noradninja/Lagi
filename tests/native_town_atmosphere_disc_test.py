"""Check shared atmosphere update/creator and CARA authored descriptor contracts."""
import struct
import sys
import zipfile

BASE = 0x06054000
ENTRIES = dict(CARA=0x0607232C, CAMP=0x0606E274, ZOAH=0x0609A650,
               RUIN=0x06058C90, EXCA=0x06059BD4, SEEK=0x060723A0)
with zipfile.ZipFile(sys.argv[1]) as disc:
    overlays = {name: disc.read('TWN_' + name + '.PRG') for name in ENTRIES}


def span(name, address, size):
    offset = address - BASE
    assert 0 <= offset <= len(overlays[name]) - size
    return overlays[name][offset:offset + size]


def long(name, address):
    return struct.unpack('>I', span(name, address, 4))[0]


entry = ENTRIES['CARA']
for name, address in ENTRIES.items():
    assert span(name, address, 0x134) == span('CARA', entry, 0x134)
    assert span(name, address + 0x158, 0x1C) == span('CARA', entry + 0x158, 0x1C)
    assert long(name, address + 0x158) == 0x060361F4  # RNG
    assert long(name, address + 0x160) == 0x0605265C  # camera global
    assert long(name, address + 0x16C) == 0x06035488  # modulo
    assert long(name, address + 0x170) == 0x06035644  # fixed-point multiply
    definition = long(name, address + 0x174)
    assert struct.unpack('>4I', span(name, definition, 16)) == (0, address, 0, 0)
    assert long(name, address + 0x178) == 0x06052654  # townVar0
    assert long(name, address + 0x17C) == 0x0602FB9E  # subtask create

# Every aligned CARA creator reference follows a positional light setup.
# Static site scan, not a claim of full dynamic script reachability.
configs = set()
count = 0
for address in range(BASE + 12, BASE + len(overlays['CARA']) - 4, 4):
    if long('CARA', address) != entry + 0x114:
        continue
    assert long('CARA', address - 12) == 0x06075D5C
    assert long('CARA', address - 4) == 0x07010009
    configs.add(long('CARA', address + 4))
    count += 1
assert count == 26, count
assert configs == {0x06083404, 0x0608342C, 0x06083454}
for address in configs:
    values = struct.unpack('>6H7I', span('CARA', address, 0x28))
    assert all(values[i] > 0 for i in (7, 11, 12))  # modulo divisors
    assert values[6] + values[7] - 1 < 0x10000000  # color phase step
    assert values[10] + values[12] - 1 < 0x10000000  # range phase step
print('PASS shared atmosphere native callbacks, task owner, 26 sites and 3 descriptors')
