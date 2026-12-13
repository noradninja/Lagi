"""Verify Caravan NPC draw-mode dispatch and native matrix/draw anchors."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    main = disc.read('1ST_READ.PRG')


def u16(data, base, address):
    return struct.unpack_from('>H', data, address-base)[0]


def u32(data, base, address):
    return struct.unpack_from('>I', data, address-base)[0]


def literal(data, base, pc):
    op = u16(data, base, pc)
    assert op >> 12 == 13
    return u32(data, base, ((pc+4)&~3)+4*(op&255))


# Dispatcher: mode 0 clears model flag bit 2, 1 and 2 set it; 3 only
# clears the draw method. The normal/alternate callbacks are distinct.
for pc, target in ((0x06073F60,0x0600CE0A),(0x06073F84,0x06073E08),
                   (0x06073F8A,0x0000FFFB),(0x06073F94,0x06073E80),
                   (0x06073FA0,0x06073EF4)):
    assert literal(cara,BASE,pc)==target
assert [u16(cara,BASE,a) for a in (0x06073F90,0x06073F92,0x06073F9E,0x06073FA2,0x06073FAA,0x06073FB0,0x06073FB2)] == [0x2239,0xE304,0x223B,0xE304,0x223B,0xE000,0x1403]
# Mode 1 copies the first pose translation to the NPC position, calls
# the model's own draw function and draws a ground-only X/Z shadow.
assert [u16(cara,BASE,a) for a in (0x06073E82,0x06073E90,0x06073E9A,0x06073EA4,0x06073EA6,0x06073EAA,0x06073EB6)] == [0xE060,0x0E26,0x0E26,0x0E26,0xE04C,0x430B,0x3127]
assert u16(cara,BASE,0x06073F2C)==0x2000
for pc, target in ((0x06073EBA,0x06035BC0),(0x06073EC0,0x06035C98),(0x06073ECC,0x06035D10),(0x06073EE0,0x0601E25C),(0x06073EE8,0x06035C38),
                   (0x06073EF8,0x06035BC0),(0x06073F04,0x06035C48),(0x06073F0C,0x06035D70),(0x06073F20,0x06035C38)):
    assert literal(cara,BASE,pc)==target
# MAIN YXZ rotation loads angle high words Y,X,Z; branches to the same
# Y/X/Z matrix helpers used by the existing shared engine.
assert [u16(main,0x06006000,a) for a in (0x06035D78,0x06035D7C,0x06035D80,0x06035D82,0x06035D8A,0x06035D8C,0x06035D8E)] == [0x8562,0xB075,0x6461,0xB022,0xE008,0xA0C5,0x046D]
# Aligned two-argument script call sites. Exclude the callback-table word.
call=struct.pack('>I',0x06073F5C)
sites=[]
for i in range(4,len(cara)-11,4):
    if cara[i:i+4]!=call:continue
    if any(cara[p:p+2] in (b'\x07\x02',b'\x1f\x02') for p in range(i-4,i-1)):
        sites.append((BASE+i,*struct.unpack_from('>ii',cara,i+4)))
assert sites==[(0x060541A4,0,3),(0x060542B8,0,0)]
print('PASS native draw callbacks, flags, root/ground shadow, YXZ transform and Edge hide/show calls')
