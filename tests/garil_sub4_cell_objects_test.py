"""Disc-backed subarea 4 placement contract: python tests/garil_sub4_cell_objects_test.py FLD_A5.PRG."""
import collections
import pathlib
import struct
import sys

data = pathlib.Path(sys.argv[1]).read_bytes()
base = 0x06054000
assert len(data) == 316576
def u(ea, size=4):
    assert base <= ea <= base + len(data) - size
    return int.from_bytes(data[ea-base:ea-base+size], "big")

grid, area, width, height = [u(0x06092830 + i*4) for i in range(4)]
assert (grid, area, width, height) == (0x06092800, 4, 3, 4)
counts = collections.Counter()
for cell in range(width*height):
    ptr = u(grid+cell*4)
    cell_counts = collections.Counter()
    while ptr and u(ptr):
        cell_counts[u(ptr)] += 1
        ptr += 32
    expected = (
        {0x0605EE88:18, 0x0605EEDC:3, 0x0605EF30:20} if cell == 0 else
        {0x0605EE88:44, 0x0605EEDC:35, 0x0605EF30:32} if cell == 1 else {}
    )
    assert cell_counts == expected, (cell, cell_counts)
    counts.update(cell_counts)
assert sum(counts.values()) == 152
for factory, variant in ((0x0605EE88,0),(0x0605EEDC,1),(0x0605EF30,2)):
    assert u(factory+0x10,2) == 0xE000+variant
    opcodes = [u(factory+i,2) for i in range(0,0x54,2)]
    assert 0xE004 in opcodes and 0xE678 in opcodes
for pc in (0x0605EEC4,0x0605EF18,0x0605EF6C):
    opcode = u(pc,2)
    assert opcode >> 12 == 0xD
    assert u(((pc+4)&~3) + (opcode&255)*4) == 0x0609C6A8
assert [u(0x0609C628+i*4) for i in range(3)] == [0x0609C894,0x0609C932,0x0609C9D0]
assert [u(0x0609C634+i*4) for i in range(3)] == [0x0609C8F6,0x0609C994,0x0609CA32]
root = pathlib.Path(__file__).resolve().parents[1]
source = (root/"src/integration/lagi_oasis_sand_pits.inc").read_text()
cmake = (root/"CMakeLists.txt").read_text()
for factory, variant in ((0x0605EE88,0),(0x0605EEDC,1),(0x0605EF30,2)):
    assert f"case 0x{factory:08X}: variant = {variant}; memoryArea = 4;" in source
assert "readDataTable2(gFLD_A5->getSaturnPtr(0x06092830))" in source
assert "lagiSetupGarilSub4Field(pDT3, fieldA5_4_startTasks);" in cmake
assert "pit->burstTimer ? 0x0609C634 : 0x0609C628" in source
print("PASS 152 native placements, shared task definition, variant/area and day tables")
