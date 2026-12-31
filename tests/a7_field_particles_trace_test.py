"""Check Disc 1 A7 packet and pool facts against the generated Vita overlay."""
import sys
from pathlib import Path
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as disc:
    a7 = disc.read("FLD_A7.PRG")
    main = disc.read("1ST_READ.PRG")


def check(address, words):
    data = bytes.fromhex(words)
    start = address - 0x06054000
    assert a7[start:start + len(data)] == data, hex(address)


check(0x06056BC2, "e620 d23b e502 5303 986e 383c 420b 64e3")
check(0x06056CB4, "06076ea8")
check(0x06076EC4, "65f2 d38c 430b 64e3 52f1")
check(0x060770F8, "0601224e")
assert main[0x1224e-0x6000:0x12252-0x6000] == bytes.fromhex("e702 d309")
check(0x0605700E, "5cb1 4c15 8f16 5eb2")
check(0x06057030, "56a2 363c 4621 bf21 6593")
check(0x06056FC2, "1006 05c4")
check(0x06057144, "0000 ad42")
check(0x06084258, "ffff 9060 8000 8000")
root = Path(sys.argv[2]) / "azel_upstream"
trail = (root / "field_field_a7_a7_effectTask.cpp").read_text(encoding="utf8")
sky = (root / "field_field_a7_a7_skyTransporter.cpp").read_text(encoding="utf8")
common = (root / "field_field_a7_o_fld_a7_common.cpp").read_text(encoding="utf8")
assert "createParticlePoolTask(parent, 2, 0x20)" in common
assert "lagiFinishA7Trail(pThis->m14_subtask)" in sky
assert "i < task->m4_tick" in trail
assert "Unimplemented();" not in trail
for field, value in [("m0_CMDCTRL", "1006"), ("m4_CMDPMOD", "05c4"), ("m6_CMDCOLR", "ad42")]:
    assert f"cmd.{field} = 0x{value};" in trail
print("A7 field particle trace PASS")
