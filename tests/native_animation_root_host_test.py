"""Host-only extracted root callback test (Linux GCC, CMake, Python 3).
Usage: python tests/native_animation_root_host_test.py /path/to/AzelLib
The generated callbacks and vector track decoder are real source; task/model
structures are minimal mocks. This is not a target translation-unit build.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

workspace = tempfile.TemporaryDirectory()
root = Path(workspace.name)
source = Path(sys.argv[1]).resolve() / 'kernel' / 'animation.cpp'
adapter = Path(__file__).resolve().parents[1] / 'cmake' / 'native_animation_root.cmake'
script = root / 'generate.cmake'
script.write_text('include("${ADAPTER}")\nfile(READ "${SOURCE}" source)\n'
                  'lagi_adapt_native_animation_root("${source}" generated)\n'
                  'file(WRITE "${OUTPUT}" "${generated}")\n')
subprocess.run(['cmake', '-DADAPTER=' + str(adapter), '-DSOURCE=' + str(source),
                '-DOUTPUT=' + str(root / 'animation.cpp'), '-P', str(script)], check=True)
s=(root/'animation.cpp').read_text()
def extract(signature):
    i=s.index(signature+'\n{'); j=s.index('\n}\n',i)+2
    return s[i:j]
pre='''#include <cassert>
#include <cstdint>
#include <vector>
#include <array>
#include <iostream>
using s16=int16_t; using s32=int32_t; using u16=uint16_t;
struct Vec { std::array<s32,3> v{}; s32& operator[](unsigned i){return v.at(i);} Vec& operator+=(const Vec& b){for(unsigned i=0;i<3;++i)v[i]+=b.v[i];return *this;} };
struct sAnimTrackStatus { int delay=0; unsigned currentStep=0; s32 value=0; };
struct sPoseData { Vec m0_translation,m24_halfTranslation; sAnimTrackStatus m48[3]; };
struct sAnimationData { struct sTrackHeader { u16 m0_tracksLength[3]{}; std::vector<s16> m14_trackData[3]; }; std::vector<sTrackHeader> m8_trackHeader{1}; int m4_numFrames=9; };
struct sStaticPoseData { struct Bone { Vec m0_translation; }; std::vector<Bone> m0_bones{1}; };
struct s_3dModel { int m8=0,m10_currentAnimationFrame=0; std::vector<sPoseData> m2C_poseData{1}; sAnimationData* m30_pCurrentAnimation; sStaticPoseData* m34_pDefaultPose; };
'''
post='''
int main(){
 for(int mode: {4,5}) for(int flags: {0,4}) for(bool terminal: {false,true}) {
  sAnimationData anim; sStaticPoseData def; s_3dModel model{};
  model.m8=flags; model.m30_pCurrentAnimation=&anim; model.m34_pDefaultPose=&def;
  const int initial[3]={100,-200,300}; const int delta[3]={32,-48,64};
  for(unsigned a=0;a<3;++a){
   def.m0_bones[0].m0_translation[a]=1000+int(a);
   anim.m8_trackHeader[0].m14_trackData[a]={s16(initial[a]),s16((delta[a]&0xfff0)|2),s16(0x0011)};
   anim.m8_trackHeader[0].m0_tracksLength[a]=3;
   model.m2C_poseData[0].m0_translation[a]=9999;
  }
  auto fn=mode==4?modelMode4_position0:modelMode5_position0;
  int interval=mode==4?2:4;
  if(terminal) anim.m4_numFrames=interval+1;
  for(int frame=0;frame<=interval;++frame){
   model.m10_currentAnimationFrame=frame; fn(&model);
   for(unsigned a=0;a<3;++a){
    auto& p=model.m2C_poseData[0];
    assert(p.m0_translation[a]==(flags?initial[a]*16:1000+int(a))+frame*(delta[a]/interval));
    assert(p.m24_halfTranslation[a]==delta[a]/interval);
    assert(p.m48[a].currentStep==2);
    assert(p.m48[a].delay==(frame==interval && !terminal?0:1));
   }
  }
 }
 std::cout<<"PASS mode4/5 flag on/off initial sample, signed delta, subframes, cursor advancement and terminal guard\\n";
}
'''
(root/'test.cpp').write_text(pre+'\n'.join(extract(x) for x in ['s32 stepAnimationTrack(sAnimTrackStatus& r4, const std::vector<s16>& r5, u16 maxStep)','void modelMode4_position0(s_3dModel* p3dModel)','void modelMode5_position0(s_3dModel* pDragonStateData1)'])+post)
subprocess.run([os.environ.get('CXX', 'g++'),'-std=c++20','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-no-pie',str(root/'test.cpp'),'-o',str(root/'test')],check=True)
subprocess.run([str(root/'test')],check=True)
workspace.cleanup()
