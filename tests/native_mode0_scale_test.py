"""Test the generated Azel full-frame scale callback on Disc 1 spear tracks.
Usage: python tests/native_mode0_scale_test.py AZEL_LIB EXTRACTED_DISC1
Controlled pose/track containers; not a renderer or Vita acceptance test.
"""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]).resolve() / 'kernel/animation.cpp'
disc = Path(sys.argv[2]).resolve()
main = (disc / '1ST_READ.PRG').read_bytes()
prg = (disc / 'BTL_A5_2.PRG').read_bytes()
mcb = (disc / 'RAHAB.MCB').read_bytes()
w = lambda b, o: struct.unpack_from('>H', b, o)[0]
l = lambda b, o: struct.unpack_from('>I', b, o)[0]
# Original selector installs the scale callback at +0x28; its body uses
# signed word loads and two SHLL2 instructions per axis.
assert l(main, 0x06021384 - 0x06006000) == 0x060220b8
assert w(main, 0x060213f4 - 0x06006000) == 0x143a  # same scale member in mode2
for address in (0x060220c8, 0x060220d6, 0x060220e4):
    assert w(main, address - 0x06006000) == 0x023d
for address in (0x060220ca, 0x060220cc, 0x060220d8, 0x060220da, 0x060220ea, 0x060220ec):
    assert w(main, address - 0x06006000) == 0x4208
keys = [w(prg, a - 0x06054000) for a in (0x060afe68, 0x060afe74, 0x060afee0, 0x060afee2)]
assert keys == [0x894, 0x890, 0x898, 0x89c]
rows = []
for key in keys:
    start = l(mcb, key)
    assert w(mcb, start) == 0x20 and w(mcb, start+2) == 1
    frames = w(mcb, start+4)
    table = start + l(mcb, start+8)
    assert frames == (55 if key in (0x890, 0x894) else 1)
    axes = []
    for axis in range(3):
        track = axis + 6
        assert w(mcb, table+2*track) == frames
        axes.append(struct.unpack_from('>' + 'h'*frames, mcb, start+l(mcb, table+20+4*track)))
    rows.append(axes)
assert rows[0][2][-1] == 18567 and rows[0][0][-1] == 1425
with tempfile.TemporaryDirectory(prefix='lagi-mode0-scale-') as tmp:
    root = Path(tmp)
    script = root / 'generate.cmake'
    output = root / 'animation.cpp'
    script.write_text(f'include("{repo / "cmake/native_mode0_scale.cmake"}")\n'
                      f'file(READ "{source}" source)\n'
                      'lagi_adapt_native_mode0_scale("${source}" result)\n'
                      f'file(WRITE "{output}" "${{result}}")\n')
    subprocess.run(['cmake', '-P', str(script)], check=True)
    generated = output.read_text()
    def extract(signature):
        start = generated.index(signature)
        return generated[start:generated.index('\n}', start)+2]
    body = extract('void modelMode0_scale(s_3dModel* model)')
    step = extract('u32 stepAnimation(s_3dModel* p3DModel)')
    cases = '\n'.join('check(Axes{{'+','.join('{'+','.join(map(str,a))+'}' for a in axes)+'}});' for axes in rows)
    cpp = root / 'test.cpp'
    cpp.write_text('''#include <array>
#include <vector>
#include <cstdint>
#include <cassert>
using s32=std::int32_t;using u32=std::uint32_t;
using Axes=std::array<std::vector<std::int16_t>,3>;
struct Track{std::array<std::vector<std::int16_t>,9> m14_trackData;};
struct Animation{unsigned m0_flags=0x20,m4_numFrames{};std::vector<Track> m8_trackHeader;};
struct Pose{std::array<s32,3> m18_scale{65536,65536,65536};};
struct s_3dModel{unsigned m10_currentAnimationFrame{},m16_previousAnimationFrame{},m12_numBones=2,mA_animationFlags=0x20;Animation* m30_pCurrentAnimation{};std::vector<Pose> m2C_poseData{2};void(*m20_positionUpdateFunction)(s_3dModel*){},(*m24_rotationUpdateFunction)(s_3dModel*){},(*m28_scaleUpdateFunction)(s_3dModel*){};};
''' + body + '\n' + step + '''
void check(const Axes& axes){
    Animation a;a.m4_numFrames=axes[0].size();a.m8_trackHeader.resize(2);
    for(unsigned axis=0;axis<3;++axis){a.m8_trackHeader[0].m14_trackData[6+axis]=axes[axis];a.m8_trackHeader[1].m14_trackData[6+axis]=axes[axis];for(auto& v:a.m8_trackHeader[1].m14_trackData[6+axis])v=-v;}
    s_3dModel m;m.m30_pCurrentAnimation=&a;m.m28_scaleUpdateFunction=modelMode0_scale;
    for(unsigned tick=0;tick<a.m4_numFrames*2;++tick){const auto frame=tick%a.m4_numFrames;assert(stepAnimation(&m)==frame);for(unsigned axis=0;axis<3;++axis){assert(m.m2C_poseData[0].m18_scale[axis]==s32(axes[axis][frame])*16);assert(m.m2C_poseData[1].m18_scale[axis]==-s32(axes[axis][frame])*16);}}
}
int main(){
''' + cases + '\n}\n')
    exe = root / 'test'
    subprocess.run([os.environ.get('CXX','g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O1', '-g', '-fsanitize=address,undefined', '-no-pie', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True, env=dict(os.environ, ASAN_OPTIONS='halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1'))
print('PASS generated mode-0 scale callback and native stepAnimation: four Disc 1 spear animations, two loops, signed samples, two bones')
