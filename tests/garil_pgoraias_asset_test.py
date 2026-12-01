"""Verify the actual Disc 1 Pgoraias hotpoint and model table capacities."""
import pathlib
import struct
import sys

p = pathlib.Path(sys.argv[1]).read_bytes()
m = pathlib.Path(sys.argv[2]).read_bytes()
base = 0x6054000

def u32(b, a):
    return struct.unpack_from(">I", b, a)[0]

def w(a):
    return u32(p, a-base)

assert w(0x060ADEFC+4) == 0x060ADEC0
assert w(0x060ADEC0+0xC) == 0x060AD864
assert p[0x060ADEFC-base] == 6 and p[0x060ADEC1-base] == 24
counts = [w(0x060AD864+i*8+4) for i in range(10)]
assert counts == [4,0,0,1,0,1,0,0,0,0]
assert 6*sum(counts) == 36

def count_nodes(offset, seen):
    if not offset:
        return 0
    assert offset not in seen and offset+12 <= len(m)
    seen.add(offset)
    obj, sub, next_node = struct.unpack_from(">III", m, offset)
    assert obj < len(m)
    return 1+count_nodes(sub, seen)+count_nodes(next_node, seen)

assert count_nodes(u32(m,4), set()) == 10
assert count_nodes(u32(m,8), set()) == 1
for slot in [0x38,0x3c,0x40]:
    assert 0 < u32(m,slot) < len(m)
print("PASS: original formation, 10/1-bone hierarchies, pose and animation slots, 36 target registrations")
