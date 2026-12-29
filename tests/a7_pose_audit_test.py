"""Ensure observation is attached to existing events, not a new update loop."""
from pathlib import Path
import re

source = (Path(__file__).resolve().parents[1] / "src/integration/lagi_a7_battle.cpp").read_text()
assert source.count("void auditFormationPose(Formation* f, const char* event)") == 1
assert re.findall(r'auditFormationPose\(f, "([^"]+)"\);', source) == [
    "decision", "quadrant", "turn"]
assert 'static_cast<void*>(static_cast<s_workAreaCopy*>(a))' in source
assert 'a->rotation.m4_Y.asS32()' in source
assert 'e->m1E0_quadrantBitStatus' in source
start = source.index("void auditFormationPose(")
end = source.index("void draw(Actor*", start)
body = source[start:end]
for no_write in ("a->depth=", "a->rotation=", "a->position=", "f->action=",
                 "e->m1E0_quadrantBitStatus=", "e->m22C_dragonCurrentQuadrant="):
    assert no_write not in body
assert "remaining = 512" in body
print("PASS: bounded correlation at existing adapter events")
