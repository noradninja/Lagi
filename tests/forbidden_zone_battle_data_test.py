"""Check the optional A7 adapters against an extracted Disc 1 files ZIP."""
import struct
import sys
import zipfile

disc = zipfile.ZipFile(sys.argv[1])
overlay = disc.read('BTL_A7.PRG')
base = 0x06054000
common = disc.read('COMMON.DAT')


def read(fmt, address, data=overlay):
    return struct.unpack_from('>' + fmt, data, address - base if data is overlay else address)


factories = [0x6057a2a, 0x60587ac, 0x60587ac, 0x6059d14, 0x60587ac,
             0x605b566, 0x6054250, 0x6054250, 0x6054250]
maps = [0x6057788, 0x6056c54, 0x6056588, 0x6056588, 0x6056c54,
        0x6056c54, 0x6057788, 0x6057788, 0x6057788]
for sub, (factory, arena) in enumerate(zip(factories, maps)):
    table, _, callback = read('3I', 0x60a8414 + 32*sub)
    assert callback == arena and read('4I', table) == (factory, 0, 1, 0)
    suffix = {0x6057788: 1, 0x6056c54: 2, 0x6056588: 0}[arena]
    for layer, capacity in [('FNS', 0xe000), ('FRS', 0x20000)]:
        for kind, limit in [('SCB', capacity), ('PNB', 0x4000)]:
            assert 0 < disc.getinfo(f'{layer}_A7_{suffix}.{kind}').file_size <= limit

for name, table, animations, enemy in [
        ('SDON', 0x60aa0e8, [0x1c], 84), ('OZL', 0x60a8754, [0x44], 37),
        ('STK01', 0x60aa304, [0x9c, 0x9c], 29),
        ('STK02', 0x60aa8e8, [0x7c, 0x7c, 0x84], 31)]:
    bundle = disc.read(name + '.MCB')
    assert disc.getinfo(name + '.CGB').file_size
    for variant, anim in enumerate(animations):
        model, pose, points = read('HHI', table + 8*variant)
        root, = read('I', model, bundle)
        pending, seen = [root], set()
        while pending:
            node = pending.pop()
            assert node not in seen and node
            seen.add(node)
            _, child, sibling = read('3I', node, bundle)
            pending.extend(x for x in (child, sibling) if x)
        start, = read('I', pose, bundle)
        clip, = read('I', anim, bundle)
        _, bones, frames = read('3H', clip, bundle)
        assert 0 < start < len(bundle) and len(seen) == bones and frames
        total = 0
        for bone in range(bones):
            pointer, count = read('2I', points + bone*8)
            if count:
                assert base <= pointer < pointer + count*20 <= base+len(overlay)
                total += count
        hp, = read('H', 0x179c + (enemy + (variant == 1))*8, common)
        assert hp and total
        print(name, variant, bones, 'bones', total, 'targets', hp, 'HP')

for address in (0x60aa160, 0x60af684, 0x60aa978):
    widths, colors, nodes = read('III', address+24)
    assert nodes == 10
    assert base <= widths <= base + len(overlay) - 4*nodes
    assert base <= colors <= base + len(overlay) - 8*nodes
print('Verified nine entries, five formation callbacks and three arena callbacks.')

# Six-skimmer arena centre and surface offsets, SDON moves and STK02 quads.
assert read('4i', 0x60a7f24) == (-0xf000,)*4
assert all(read('i', 0x60aa390 + i*12) == (0,) for i in range(6))
assert read('10B', 0x60a9fb4) == (0, 0, 2, 1, 4, 0, 3, 2, 4, 0)
for address, count in [(0x60aa4c0, 8), (0x60aa5a0, 14), (0x60aa728, 16)]:
    assert read('I', address + 28*(count-1)) == (0x01011001,)
    assert all(read('B', address + 28*i) == (0,) for i in range(count-1))
print('Verified surface offsets, movement pattern and sphere, flash and wake frames.')

# Mesh and movement data for the A7 return pass.
swarm = disc.read('STK01.MCB')
wing = disc.read('STK02.MCB')
shell, = read('I', 0x60, swarm)
assert read('I', read('I', 12, swarm)[0], swarm) == (shell,)
assert read('H', shell+24, swarm)[0] & 0x100
assert read('HH', read('I', 0xa0, swarm)[0]+2, swarm) == (9,45)
node, = read('I', 12, wing)
todo, seen = [node], set()
while todo:
    node = todo.pop()
    assert node not in seen
    seen.add(node)
    model, child, sibling = read('3I', node, wing)
    if model:
        assert read('H', model+24, wing)[0] & 0x100
    todo.extend(x for x in (child, sibling) if x)
assert len(seen) == 8
field = disc.read('FLD_A7.PRG')
for offset, durations in [(0x81258,(80,90,100,90,90,0)),(0x81330,(80,90,100,90,90,150,0))]:
    assert tuple(read('I',offset-0x54000+36*i,field)[0] for i in range(len(durations))) == durations
for bank, sounds in [(11,(0x70,0x75)),(12,(0x69,0x6c,0x6a,0x6b))]:
    ptr, _, count = read('IHH',0x152dc+bank*16,common)
    for sound in sounds:
        assert 0 <= sound-100 < count
        route=read('4B',ptr-0x200000+4*(sound-100),common)
        assert route[0]==3 and route[3]<8
print('Verified STK mesh records, attack clip, field tracking paths and audio routes.')
