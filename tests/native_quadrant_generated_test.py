"""Verify shared trace locations and the optional OFF generation path."""
from pathlib import Path
import sys

root = Path(sys.argv[1])
engine = (root / "battle_battleEngine.cpp").read_text(encoding="utf-8")
targets = (root / "battle_battleOverlay_C.cpp").read_text(encoding="utf-8")
if len(sys.argv) > 2 and sys.argv[2] == "OFF":
    assert "lagi_battle_quadrant_audit.inc" not in engine + targets
    assert "lagiAuditTargetEpoch" not in targets
    assert "lagiAuditGunReadiness" not in engine
    assert "lagiResetRadarAudit" not in engine
else:
    assert engine.count('lagi_battle_quadrant_audit.inc') == 1
    assert engine.count('lagiAuditRadar(') == 4
    assert engine.count('lagiResetRadarAudit();') == 1
    assert engine.count('lagiAuditGunReadiness(pThis);') == 1
    for label in ('Safety', 'Danger', 'Attack', 'orbit'):
        assert engine.count('"' + label + '", lagiAuditBefore') == 1
    assert targets.count('lagi_battle_quadrant_audit.inc') == 1
    assert targets.count('lagiResetTargetAudit();') == 1
    assert targets.count('lagiAuditTargetEpoch(pEngine);') == 1
    assert targets.index('m5A = i + 1;') < targets.index('lagiAuditTargetEpoch(pEngine);')
for line in ("m1E0_quadrantBitStatus |= uParm1 & 0xF;",
             "m1E0_quadrantBitStatus |= (uParm1 & 0xF) << 4;",
             "m1E0_quadrantBitStatus |= (uParm1 & 0xF) << 8;"):
    assert engine.count(line) == 1
for mask in ("0x80000000", "0x40000000", "0x20000000", "0x10000000"):
    assert "quadrantMask = " + mask in targets
print("PASS: existing shared radar/target operations preserved")
