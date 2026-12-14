"""Verify native cursor frames/timing and Caravan fire/ground anchor geometry."""
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as disc:
    main = disc.read('1ST_READ.PRG')
    common = disc.read('COMMON.DAT')
    cara = disc.read('TWN_CARA.PRG')
    models = disc.read('CARAVMP.MCB')

# The existing Azel menuCursor.cpp is the shared service. These native
# tables and instruction spans guard the authored frame count and timing.
assert struct.unpack_from('>32H', common, 0xdc60) == (
    0x2000, 0x10b, 0, 3, 0x2008, 0x10a, 0, 4,
    0x2010, 0x108, 0, 5, 0x2014, 0x107, 0, 6,
    0x2018, 0x106, 0, 7, 0x201c, 0x108, 0, 6,
    0x2020, 0x10a, 0, 4, 0x2028, 0x10b, 0, 3)
assert struct.unpack_from('>8H', common, 0xdca0) == (
    0x2030, 0x520, 0, 0, 0x2080, 0x520, 0, 0)

def code(start, end):
    return main[start-0x6006000:end-0x6006000]

# Spinning draw: subtract live vblank count, advance if <=0,
# add two ticks, wrap at 8, store frame and countdown.
assert code(0x6015e36, 0x6015e54).hex() == (
    '5543d3496232352845158d075e427e01e2083e228f017502ee0014e21453')
# Category update: decrement, reset to 40 on negative; blink >20.
assert code(0x6015e94, 0x6015ea2).hex() == '554375ff45158900e528000b1453'
assert code(0x6015eb8, 0x6015ec0).hex() == '5243e31432378b09'
assert code(0x6015f56, 0x6015f5a).hex() == '07f00760'

# Descriptor offsets follow the native town task structs, not a fitted
# translation. All four actors/effects share an authored X/Z anchor.
for ea, task, y in ((0x6082f08,0x6087a84,0),
                    (0x6082f58,0x6087a98,0x3e3),
                    (0x6082f84,0x6087ac0,0x199),
                    (0x6082fac,0x6087ac0,0)):
    assert struct.unpack_from('>5I', cara, ea-0x6054000) == (
        2,task,0x2c000,y,0x33199)

def u32(offset):
    return struct.unpack_from('>I', models, offset)[0]

def vertices(offset):
    count, ptr = struct.unpack_from('>II', models, offset+4)
    assert 0 < count < 100 and ptr+count*6 <= len(models)
    return [struct.unpack_from('>3h', models, ptr+i*6) for i in range(count)]

def quads(offset):
    ptr = offset+12
    result = []
    while any(indices := struct.unpack_from('>4H', models, ptr)):
        lighting,ctrl,pmod,colr,src,size = struct.unpack_from('>6H',models,ptr+8)
        result.append((indices,pmod,colr))
        ptr += 20 + (0,8,48,24)[(lighting>>8)&3]
    return result

# Animated fire hierarchy: root sprite and two planar glow meshes.
root = u32(0xc)
assert root == 0x9778
assert struct.unpack_from('>3I',models,root) == (0xa48,0x9784,0)
assert struct.unpack_from('>3I',models,0x9784) == (0xa88,0,0x9790)
assert struct.unpack_from('>3I',models,0x9790) == (0xb58,0,0)
for offset in (0xa88,0xb58):
    assert len(vertices(offset)) == 11 and all(v[1] == 0 for v in vertices(offset))
    q = quads(offset)
    assert len(q) == 6 and all(p in (0x480,0x440) and c == 0x2100 for _,p,c in q)

# The separate wood-pile model is two pyramids, four quads each with
# a repeated apex. Its lower ring is within 19 fixed-point LSBs of Y=0
# after the descriptor translation (model vertices are promoted <<4).
wood = u32(0x58)
assert wood == 0xc28
v = vertices(wood)
q = quads(wood)
assert len(v) == 10 and len(q) == 8
assert all(indices[1] == indices[2] for indices,_,_ in q)
assert sorted({y*16+0x3e3 for x,y,z in v if y in (-62,-61)}) == [3,19]
print('PASS original cursor tables/timing and fire hierarchy/wood-pile ground anchor')
