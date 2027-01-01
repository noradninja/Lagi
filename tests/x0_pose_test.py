"""Validate the Disc 1 body, hit reaction and generated initial scale."""
from pathlib import Path
from struct import unpack_from
import sys
from zipfile import ZipFile

with ZipFile(sys.argv[2]) as disc:
    prg = disc.read('BTL_X0.PRG')
    bundle = disc.read('AD.MCB')
hit, = unpack_from('>H', prg, 0x60b7e7c - 0x6054000 + 4 * 2)
for index in (0x20c, hit):
    pos, = unpack_from('>I', bundle, index)
    flags, bones = unpack_from('>HH', bundle, pos)
    assert bones == 39 and not flags & 0x20
pose, = unpack_from('>I', bundle, 0x1f4)
assert unpack_from('>iii', bundle, pose + 24) == (65536,)*3
root = Path(sys.argv[1]) / 'azel_upstream'
menu = (root / 'mainMenuDebugTasks.cpp').read_text()
init = menu[menu.index('bool init3DModelRawData('):]
assert init.index('m2C_poseData.resize') < init.index('if (pAnimationData && !(p3dModel->mA_animationFlags & 0x20)) resetPoseScale(p3dModel);') < init.index('createDragonStateSubData1Sub1(')
anim = (root / 'kernel_animation.cpp').read_text()
assert all(f'pOutputPose[i].m18_scale[{axis}] = 0x10000;' in anim for axis in range(3))
print(f'Atolm unscaled idle and hit {hit:#x}, 39 bones, identity scale PASS')
