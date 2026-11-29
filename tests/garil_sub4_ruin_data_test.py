"""Disc-backed native ruin mesh contract. Pass FLD_A5.PRG and FLD_A5_4.MCB."""
import pathlib, struct, sys

p = pathlib.Path(sys.argv[1]).read_bytes()
m = pathlib.Path(sys.argv[2]).read_bytes()
base = 0x06054000
assert len(p) == 316576 and len(m) == 250880
def prg(ea, fmt): return struct.unpack_from(">"+fmt, p, ea-base)
def mcb(offset, fmt): return struct.unpack_from(">"+fmt, m, offset)
def slot(key): return mcb(key,"I")[0]
def verts(key):
    _, count, offset = mcb(slot(key),"III")
    return count, m[offset:offset+count*6]

assert prg(0x0609C51C,"4I") == (0x0605E99C,0x0605E8EE,0x0605E7E8,0)
assert prg(0x0605EB10,"4I") == (0x0601224E,0x00480000,0xFF600000,0x08000000)
assert prg(0x0605EB06,"4H") == (0x5000,0xB64,0x80,0xCC)
assert prg(0x0605E866,"8H") == (0xE4,0xCC,0x598,0xB68,0x84,0xB4C,0xB70,0x8C)
assert prg(0x0605E734,"9H") == (0xB6C,0x88,0xB48,0xE4,0xCC,0xB44,0x598,0xB74,0x90)
assert prg(0x0609C50C,"8H") == (0x60,0x64,0x64,0x64,0xB44,0xB48,0xB48,0xB48)
rows = [prg(0x0609C4E4+10*i,"5H") for i in range(4)]
assert rows == [(0x5A8,0x5AC,0x5C4,0x5CC,0x5E8),
                (0x5A0,0x5B0,0x5BC,0x5D0,0x5E0),
                (0x5A4,0x5B4,0x5C0,0x5D8,0x5E4),
                (0x59C,0x5B8,0x5C8,0x5D4,0x5DC)]
for row,n in zip(rows,(41,41,47,47)):
    assert all(verts(key)[0] == n for key in row)
    assert verts(row[0]) == verts(row[4])
    assert verts(row[0]) != verts(row[3])
root=slot(0x80)
assert mcb(root,"3I")[::2] == (0,0)
node=mcb(root,"3I")[1]
for i in (3,1,2,0):
    model,child,node=mcb(node,"3I")
    assert model == slot(rows[i][4]) and child == 0
assert node == 0
print("PASS original ruin callbacks, pose and collision keys, 176 morph vertices, and hierarchy ordering")
