"""Verify recorded source call edges, shared helper equivalence, and generated adapter."""
import pathlib
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as disc:
    a7 = disc.read("BTL_A7.PRG")
    a3 = disc.read("BTL_A3.PRG")
base = 0x06054000

def read(blob, fmt, address):
    return struct.unpack_from(">"+fmt, blob, address-base)

def literal(blob, address, register):
    ins, = read(blob, "H", address)
    assert ins >> 8 == 0xd0 | register
    return read(blob, "I", ((address+4)&~3)+(ins&255)*4)[0]

for m, record_site, target_site, dispatch, register, op in [
    (0, 0x060571f4, 0x060571fc, 0x060571fe, 3, 0x430b),
    (1, 0x060569f2, 0x060569f8, 0x06056a02, 2, 0x422b),
    (2, 0x06056122, 0x06056128, 0x06056132, 2, 0x422b),
]:
    record = literal(a7, record_site, 4)
    assert literal(a7, target_site, register) == 0x0607f008
    assert read(a7, "H", dispatch) == (op,)
    values = read(a7, "16i", record)
    assert any(values[:3]) and 0 < values[15] < values[14]
    print(f"PASS: map={m} record={record:08x}, common light/clip service")

# Full instruction sequence including return delay slot.
helper = read(a7, "108H", 0x0607f008)
assert helper[106] == 0x000b
assert helper == read(a3, "108H", 0x0607c254)
assert literal(a3, 0x06054374, 2) == 0x0607c254
assert read(a3, "H", 0x06054376) == (0x420b,)
print("PASS: service instructions match through RTS delay slot")

generated = pathlib.Path(sys.argv[2]) / "battle_BTL_A7_BTL_A7_env.cpp"
source = generated.read_text()
assert source.count("sVdp2PlaneTask_InitVdp2Sub4(g_BTL_A7->getSaturnPtr(lightRecord))") == 1
for m in range(3):
    assert source.count(f"lagiA7Planes(pThis,{m})") == 1
assert "map==2 ? 0x060a8ec4 : map==1 ? 0x060a8f04 : 0x060a9ea0" in source
assert "rejected=missing-grid" in source
print("PASS: all three generated arena paths use the existing service")

