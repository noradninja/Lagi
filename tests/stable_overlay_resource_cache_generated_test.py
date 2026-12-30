"""Check the generated consumers really use the shared immutable cache."""
from pathlib import Path
import sys

root = Path(sys.argv[1])
field = (root / "field_field_a7_a7_beamChargeWobble.cpp").read_text(encoding="utf-8")
battle = (root / "battle_BTL_A3_2_Arachnoth.cpp").read_text(encoding="utf-8")
assert "StableOverlayResourceCache<sSaturnMemoryFile, std::vector<sVdp1Quad>> cache" in field
assert "cache.get(ea.m_file, static_cast<u32>(ea.m_offset)" in field
assert "std::vector<std::pair<u32, std::vector<sVdp1Quad>>> cache" not in field
assert "StableOverlayResourceCache<sSaturnMemoryFile, std::vector<sVdp1Quad>> tables" in battle
assert "tables.get(source.m_file, static_cast<u32>(source.m_offset)" in battle
assert "return initVdp1Quad(ea);" in field
assert "return initVdp1Quad(source);" in battle
print("PASS: field and battle particle bridges share stable image/address cache")
