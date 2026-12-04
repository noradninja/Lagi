#!/usr/bin/env python3
"""Test the generated native WEAK update and draw gate, not an independent model.
Usage: python tests/test_native_weak_marker.py <Azel root> <Disc 1 extracted directory>
Requires cmake, g++ and legally supplied BTL_A3.PRG / BTL_A5_2.PRG.
"""
import argparse
import pathlib
import subprocess
import tempfile

PRELUDE = r'''#include <cassert>
#include <cstdint>
#include <cstdio>
using u8=uint8_t;
enum {m0_shootEnemyWithGun=0,m6_dragonMoving=6,mB_enemyMovingDragon=11,mC_commandMenuOpen=12};
struct Engine {int m38C_battleMode=99; struct {bool m8000;} m188_flags; int m3A4_prelockMode[2];} engine;
struct Overlay {Engine* m4_battleEngine=&engine;} overlay;
struct Manager {Overlay* m10_battleOverlay=&overlay;} manager;
auto* gBattleManager=&manager;
struct Target {unsigned m50_flags=0; int m5A=1; int8_t m60=10;};
struct Task {bool finished=false; void markFinished(){finished=true;}};
struct sBaldorSubTask {Target* m84_pTargetable=nullptr; void (*m_DrawMethod)(sBaldorSubTask*)=nullptr; void (*m_UpdateMethod)(sBaldorSubTask*)=nullptr; int mAF=0,mA4=0; Task t; Task* getTask(){return &t;}};
bool input=false; bool battleEngine_isInputAllowed(){return input;}
int sounds=0; void playSystemSoundEffect(int x){assert(x==10);++sounds;}
void sBaldorSubTask0_update1(sBaldorSubTask*){} void sBaldorSubTask0_draw1(sBaldorSubTask*){}
int packets=0;
'''
CASES = r'''int main(){
    unsigned cases=0;
    for(int m=0;m<16;m++) for(int i=0;i<2;i++) for(int f=0;f<2;f++) for(int p=0;p<2;p++) for(int w=0;w<256;w++) {
        engine.m38C_battleMode=m; input=i; engine.m188_flags.m8000=f; engine.m3A4_prelockMode[0]=p;
        Target t; t.m60=static_cast<int8_t>(w); sBaldorSubTask task; task.m84_pTargetable=&t;
        task.m_DrawMethod=sBaldorSubTask0_draw; sBaldorSubTask0_update(&task);
        bool expected=(i||m==0||m==6||m==11||m==12)&&f&&p&&w>10;
        assert((task.m_DrawMethod!=nullptr)==expected); ++cases;
    }
    Target t; sBaldorSubTask task; task.m84_pTargetable=&t;
    t.m50_flags=0x20000; engine.m188_flags.m8000=false; engine.m3A4_prelockMode[0]=0;
    sBaldorSubTask0_update(&task); assert(task.m_DrawMethod==sBaldorSubTask0_draw1&&sounds==1&&task.mA4==16);
    sBaldorSubTask0_draw(&task); assert(packets==1);
    t.m50_flags=0; sBaldorSubTask0_draw(&task); assert(packets==1);
    t.m60=11; engine.m188_flags.m8000=true; engine.m3A4_prelockMode[0]=1;
    sBaldorSubTask0_draw(&task); assert(packets==2);
    t.m60=10; sBaldorSubTask0_draw(&task); assert(packets==2);
    t.m60=11; t.m5A=0; sBaldorSubTask0_update(&task); assert(!task.m_DrawMethod);
    t.m5A=1; t.m50_flags=0x100000; sBaldorSubTask0_update(&task); assert(!task.m_DrawMethod);
    t.m50_flags=0x70000; sBaldorSubTask0_update(&task); assert(task.t.finished&&t.m50_flags==0x40000);
    printf("PASS %u gate cases, normal reticle and stale weight/retirement\n",cases);
}
'''

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('azel', type=pathlib.Path)
    parser.add_argument('disc', type=pathlib.Path)
    parser.add_argument('--cmake-file', type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[1]/'CMakeLists.txt')
    args = parser.parse_args()
    # Original unsigned byte read at target+60, compare to 10, reject <=10.
    for name, address, flag_literal in [('BTL_A3.PRG', 0x6068e6a, 0x6068f68), ('BTL_A5_2.PRG', 0x6072b02, 0x6072c00)]:
        data=(args.disc/name).read_bytes()
        base=0x6054000
        assert data[address-base:address-base+12] == bytes.fromhex('e060023ce30a622c32378b02')
        assert data[flag_literal-base:flag_literal-base+4] == bytes.fromhex('00008000')
        # Same relative gate sequence for battle flag and prelock field.
        assert data[address-base-0x14:address-base-0x0c] == bytes.fromhex('4b0b00095304907f')
    cmake = args.cmake_file.read_text()
    start=cmake.index('# Restore the original ordinary WEAK marker gate')
    end=cmake.index('  set(weak_draw ', start)
    patch=cmake[start:end]
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d)
        src=(args.azel/'AzelLib/battle/battleTargetable.cpp').resolve()
        script=root/'generate.cmake'
        script.write_text(f'file(READ "{src.as_posix()}" source_text)\n'+patch+'\nfile(WRITE "generated.cpp" "${source_text}")\n')
        subprocess.run(['cmake','-P',str(script)],cwd=root,check=True)
        text=(root/'generated.cpp').read_text()
        u=text.index('void sBaldorSubTask0_update(sBaldorSubTask* pThis)\n{')
        end=text.index('void sBaldorSubTask1_draw',u)
        draw=text.index('void sBaldorSubTask0_draw(sBaldorSubTask* pThis)\n{')
        drawend=text.index('    pThis->mA8_cursorFrameCounter',draw)
        # Stub only packet submission after the actual generated draw guard.
        code=PRELUDE+text[draw:drawend]+'    ++packets;\n}\n'+text[u:end]+CASES
        (root/'test.cpp').write_text(code)
        subprocess.run(['g++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-no-pie','test.cpp','-o','test'],cwd=root,check=True)
        subprocess.run([str(root/'test')],cwd=root,check=True)

if __name__=='__main__':
    main()
