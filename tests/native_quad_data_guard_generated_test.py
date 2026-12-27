"""Check that the generated native factories reject missing data before allocation."""
from pathlib import Path
import sys
root = Path(sys.argv[1])
field = (root / "field_fieldParticlePool.cpp").read_text(encoding="utf-8")
battle = (root / "battle_particleEffect.cpp").read_text(encoding="utf-8")
f = field[field.index("s32 spawnParticleInPool(sParticlePoolManager*"):]
assert f.index("!pDesc->m8_pQuadData || pDesc->m8_pQuadData->empty()") < f.index("allocateHeapForTask")
assert f.index("!pDesc->m8_pQuadData || pDesc->m8_pQuadData->empty()") < f.index("pManager->m18_activeCount += 1")
b = battle[battle.index("void createParticleEffect(npcFileDeleter*"):]
assert b.index("pVdp1Quad->empty()") < b.index("createSubTaskWithCopy<sParticleTask>")
assert "stage=rejected reason=missing-data" in b
assert "sGunShotTask_UpdateSub4(&pNewParticleEffect->m8_quad)" in b
print("PASS: invalid particle data rejected before native task or slot allocation")
