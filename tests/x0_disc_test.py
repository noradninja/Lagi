"""Use BUILD_DIR and DISC_ZIP to check source boundaries for the Rage fixture."""
from hashlib import sha256
from pathlib import Path
from struct import unpack_from
from sys import argv
from zipfile import ZipFile

with ZipFile(argv[2]) as disc:
    x0 = disc.read("BTL_X0.PRG")
    for name in ("FRS_A5_0", "FRS_A7_0", "FRS_A7_2"):
        sky = disc.read(name + ".PNB")[2048:]
        assert len(sky) == 2048
        assert len(set(unpack_from(">512H", sky, 0))) > 1
        assert len(set(unpack_from(">512H", sky, 1024))) == 1
base = 0x06054000
attack = x0[0x0605e690-base:0x0605f200-base]
assert sha256(attack).hexdigest() == '28e1cc5668c1c359510d977ec6211b6542406b47acbbfa7956a21b067f14add4'
assert unpack_from('>iii', x0, 0x060b7518-base) == (0,0x5000,0x14000)
for step in (-0xda740,0xda740):
    assert step.to_bytes(4,'big',signed=True) in attack
root = Path(argv[1]) / 'azel_upstream'
body = (root / 'center/BTL_X0_enemy.cpp').read_text()
assert 'fixedPoint(-0xDA740)' in body and '0xFF2588C0' not in body
assert '#include "lagi_x0_rage.inc"' in body
delete = body[body.index('// 0605f1d8'):body.index('// 0605e690')]
assert 'battleEngine_restoreCameraAfterEnemyAttack();' in delete
assert 'm100_attackAnimationFinished = 1;' in delete
sites = {p.name: p.read_text().count('lagi::battleSkyScroll(') for p in root.rglob('*.cpp')}
assert {k:v for k,v in sites.items() if v} == {
    'BTL_X0_env.cpp':2, 'BTL_A7_2_env.cpp':1,
    'battle_BTL_A3_2_BTL_A3_2_map.cpp':1, 'battle_BTL_A3_BTL_A3_map6.cpp':1,
    'battle_BTL_A5_BTL_A5_env.cpp':1, 'battle_BTL_A7_BTL_A7_env.cpp':1}
print('X0 attack range, orbit constants, cleanup and seven sky sites PASS')
