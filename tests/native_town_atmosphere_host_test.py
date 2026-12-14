"""Compile the extracted generated atmosphere task against mock task/overlay APIs.
Usage: python tests/native_town_atmosphere_host_test.py /path/to/AzelLib /path/to/Disc1.zip
"""
from pathlib import Path
import os
import struct
import subprocess
import sys
import tempfile
import zipfile

azel = Path(sys.argv[1]).resolve()
adapter = Path(__file__).resolve().parents[1] / 'cmake/native_town_atmosphere.cmake'
with zipfile.ZipFile(sys.argv[2]) as disc:
    cara = disc.read('TWN_CARA.PRG')
records = [cara[a-0x06054000:a-0x06054000+40] for a in (0x06083404, 0x0608342C, 0x06083454)]
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    script = root / 'generate.cmake'
    script.write_text('include("${ADAPTER}")\nfile(READ "${AZEL}/town/cara/twn_cara.cpp" cara)\n'
                      'file(READ "${AZEL}/town/townCamera.cpp" camera)\n'
                      'lagi_adapt_town_atmosphere("town/cara/twn_cara.cpp" "${cara}" "${cara}" c)\n'
                      'lagi_adapt_town_atmosphere("town/townCamera.cpp" "${camera}" "${cara}" t)\n'
                      'file(WRITE "${OUTPUT}/cara.cpp" "${c}")\nfile(WRITE "${OUTPUT}/camera.cpp" "${t}")\n')
    subprocess.run(['cmake', '-DADAPTER='+str(adapter), '-DAZEL='+str(azel), '-DOUTPUT='+tmp, '-P',str(script)],check=True)
    c = (root/'cara.cpp').read_text()
    assert 'struct sCaraAtmosphereTask' not in c and c.count('&lagiCreateTownAtmosphere,') == 1
    text = (root/'camera.cpp').read_text()
    body = text[text.index('struct sTownAtmosphereTask :'):]
    table = (azel/'common_generated.cpp').read_text()
    start = table.index('s32 CosSinTable[')
    table = table[start:table.index('};',start)+2]
    pre = r'''#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <unordered_map>
using s32=int32_t; using u32=uint32_t; using s16=int16_t; using u16=uint16_t; using s8=int8_t;
struct fixedPoint{ s32 v; fixedPoint(s32 x):v(x){} s32 asS32()const{return v;} operator s32()const{return v;} };
struct s_workArea;
struct s_task { s_workArea* area{}; bool finished{}, deleting{}; bool isFinished(){return finished;} bool isDeleting(){return deleting;} void markFinished(){finished=true;} s_workArea* getWorkArea(){return area;} };
struct s_workArea{ s_task task{this}; virtual ~s_workArea()=default; s_task* getTask(){return &task;} };
using p_workArea=s_workArea*;
template<class T> struct s_workAreaTemplate:s_workArea{using Fn=void(*)(T*); struct TypedTaskDefinition{Fn init,update,draw,del;};};
std::unordered_map<const void*,s_task*> linked;
void* registered{}; void(*dispose)(void*){};
namespace lagi::tasks {s_task* find_linked_work_area_task(const void* a){auto i=linked.find(a);return i==linked.end()?nullptr:i->second;} void register_work_area_disposer(void* a,void(*fn)(void*)){registered=a;dispose=fn;}}
template<class T> T* createSubTask(p_workArea parent){assert(parent);auto* p=new T; linked[p]=p->getTask();return p;}
struct Overlay{std::array<uint8_t,40> bytes;}; Overlay* gCurrentTownOverlay{};
struct sSaturnPtr{int offset;Overlay* file; sSaturnPtr operator+(int x)const{return {offset+x,file};} static sSaturnPtr createFromRaw(s32 a,Overlay* o){return {a,o};}};
u16 readSaturnU16(sSaturnPtr p){return u16(p.file->bytes.at(p.offset))*256u+p.file->bytes.at(p.offset+1);}
u32 readSaturnU32(sSaturnPtr p){return u32(readSaturnU16(p))<<16|readSaturnU16(p+2);}
s32 readSaturnS32(sSaturnPtr p){return s32(readSaturnU32(p));}
struct sCameraTask:s_workArea{struct {s8 m0{},m1{},m2{};}m10;u32 m2C{};};
sCameraTask* cameraTaskPtr{};p_workArea townVar0{};
u32 randomCalls{}, rng=0x12345678;u32 randomNumber(){++randomCalls;return rng=rng*1664525u+1013904223u;}
u32 performModulo(u32 d,u32 n){assert(d);return n%d;}
fixedPoint MTH_Mul(fixedPoint a,fixedPoint b){return s32((int64_t(a.v)*b.v)>>16);}
'''
    post = r'''
int main(){
 s_workArea owner, replacement, wrong; sCameraTask camera;
 linked[&owner]=owner.getTask();linked[&camera]=camera.getTask();
 townVar0=&owner;cameraTaskPtr=&camera;
 for(auto record:records){
  Overlay overlay{record};gCurrentTownOverlay=&overlay;
  registered=nullptr;assert(lagiCreateTownAtmosphere(0)==0 && registered && dispose);
  auto* p=static_cast<sTownAtmosphereTask*>(registered);
  assert(!p->m8_colorPhase && !p->mC_colorPhaseJitter && !p->m10_pointLightPhase && !p->m14_pointLightPhaseJitter && !p->m18_pointLightAmplitudeJitter);
  const sSaturnPtr config{0,&overlay};u32 cp=0,rp=0,cj=0,rj=0,aj=0;
  const auto calls=randomCalls; auto expectedRng=rng;
  for(int frame=0;frame<120;++frame){
   expectedRng=expectedRng*1664525u+1013904223u;
   const auto sin=CosSinTable[cp>>16];
   std::array<u32,3> rgb{};for(unsigned a=0;a<3;++a)rgb[a]=u32(readSaturnU16(config+int(2*a)) + ((int64_t(readSaturnU16(config+int(6+2*a)))*sin)>>16))&255;
   const auto range=u32(readSaturnS32(config+20)+((int64_t(readSaturnS32(config+24)+aj)*CosSinTable[rp>>16])>>16));
   cp+=readSaturnU32(config+12)+cj;if(cp>=0x10000000){cp&=0xfffffff;cj=expectedRng%readSaturnU32(config+16);}
   rp+=readSaturnU32(config+28)+rj;if(rp>=0x10000000){rp&=0xfffffff;aj=expectedRng%readSaturnU32(config+32);rj=expectedRng%readSaturnU32(config+36);}
   sTownAtmosphereTask::Update(p);
   assert(uint8_t(camera.m10.m0)==rgb[0]&&uint8_t(camera.m10.m1)==rgb[1]&&uint8_t(camera.m10.m2)==rgb[2]&&camera.m2C==range);
   assert(u32(p->m8_colorPhase)==cp && u32(p->m10_pointLightPhase)==rp && u32(p->mC_colorPhaseJitter)==cj && u32(p->m14_pointLightPhaseJitter)==rj && u32(p->m18_pointLightAmplitudeJitter)==aj);
  }
  assert(randomCalls==calls+120);
  const auto before=randomCalls;const auto phase=p->m8_colorPhase;const auto range=camera.m2C;
  linked.erase(&camera);sTownAtmosphereTask::Update(p);assert(randomCalls==before && p->m8_colorPhase==phase);
  linked[&camera]=wrong.getTask();sTownAtmosphereTask::Update(p);assert(randomCalls==before);
  linked[&camera]=camera.getTask();camera.task.finished=true;sTownAtmosphereTask::Update(p);camera.task.finished=false;assert(randomCalls==before);
  camera.task.deleting=true;sTownAtmosphereTask::Update(p);camera.task.deleting=false;assert(randomCalls==before);
  cameraTaskPtr=nullptr;sTownAtmosphereTask::Update(p);cameraTaskPtr=&camera;assert(randomCalls==before&&camera.m2C==range);
  townVar0=&replacement;sTownAtmosphereTask::Update(p);assert(p->task.finished&&randomCalls==before);
  linked.erase(p);dispose(p);townVar0=&owner;
  registered=nullptr;owner.task.finished=true;lagiCreateTownAtmosphere(0);owner.task.finished=false;assert(!registered);
  owner.task.deleting=true;lagiCreateTownAtmosphere(0);owner.task.deleting=false;assert(!registered);
  linked.erase(&owner);lagiCreateTownAtmosphere(0);assert(!registered);linked[&owner]=owner.getTask();
 }
 std::cout<<"PASS generated atmosphere 360 frames, RGB/range, phase/RNG and owner guards\n";
}
'''
    record_cpp = 'const std::array<uint8_t,40> records[] = {'+','.join('{'+','.join(map(str,record))+'}' for record in records)+'};\n'
    (root/'test.cpp').write_text(pre+table+'\nfixedPoint getSin(u32 x){return CosSinTable[x&0xfff];}\n'+body+record_cpp+post)
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-no-pie',str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test')],check=True)
