#include <cassert>
#include <array>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
#include <map>
#include <iostream>
using s32=std::int32_t;using s8=std::int8_t;using u32=std::uint32_t;using u8=std::uint8_t;
struct Overlay;struct sSaturnPtr{Overlay* m_file{};u32 m_offset{};sSaturnPtr operator+(unsigned i)const{return {m_file,m_offset+i};}};
struct Overlay{std::string m_name="TWN_E022.PRG";u8* m_data{};std::size_t m_dataSize{};u32 m_base=0x6054000;sSaturnPtr getSaturnPtr(u32 a){return {this,a};}} overlay;
Overlay* gCurrentTownOverlay=&overlay;
struct RGB{u32 packed{};u32 toU32()const{return packed;}};
s32 readSaturnS32(sSaturnPtr p){auto* b=p.m_file->m_data+(p.m_offset-p.m_file->m_base);return static_cast<s32>((u32(b[0])<<24)|(u32(b[1])<<16)|(u32(b[2])<<8)|b[3]);}
RGB readSaturnRGB8(sSaturnPtr p){auto* b=p.m_file->m_data+(p.m_offset-p.m_file->m_base);return {u32(b[0])|(u32(b[1])<<8)|(u32(b[2])<<16)};}
struct sCameraTask{sSaturnPtr m8_colorData;std::array<s32,3> m14;RGB m10;u32 m30_colorIntensity;void(*m_UpdateMethod)(sCameraTask*);void(*m_DrawMethod)(sCameraTask*);u8 m2{},m0_colorMode{};} camera;
sCameraTask* cameraTaskPtr=&camera;
int manager{},owner{},foreign{};int* gModuleManager=&manager;int* townDebugTask2=&owner;
struct s_task{bool finished{};s_task* m4_pSubTask{};s_task* m0_pNextTask{};bool isFinished(){return finished;}} task,root{false,&task,nullptr};
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){return p==&camera?&task:p==&owner?&root:nullptr;}}
struct sMatrix4x3{s32 m[3][4]{};};unsigned stage{},resets{},fadeIn{},fadeOut{},lights{};
void initMatrixToIdentity(sMatrix4x3* m){*m={};stage=1;}
void rotateMatrixShiftedY(s32 y,sMatrix4x3*){assert(stage==1&&y==0x0d60b60b);stage=2;}
void rotateMatrixShiftedX(s32 x,sMatrix4x3* m){assert(stage==2&&x==0x02888888);stage=3;for(int i=0;i<3;++i){m->m[i][2]=i+10;m->m[i][3]=999;}}
void generateLightFalloffMap(u32 a,u32 b,u32 c){assert(stage==3&&a==0x020204&&b==0x202020&&c==0x202020);++lights;}
void townCamera_update(sCameraTask*){}void townCamera_draw(sCameraTask*){}
struct {u8 m_4C{},m_4D{};}g_fadeControls;
struct Regs{unsigned m112_CLOFSL{};};struct {Regs m20_registers[2];bool m_isDirty{};}vdp2Controls;
void resetProjectVector(){++resets;}s32 TwnFadeIn(s32 d){assert(d==60);++fadeIn;return 0;}s32 TwnFadeOut(s32 d){assert(d==1||d==60);++fadeOut;return 0;}
template<class T>struct Named{T func;const char* name;};struct sKernelScriptFunctions{std::map<u32,Named<s32(*)(s32)>> m_oneArg;std::map<u32,Named<s32(*)(s32,s32)>> m_twoArg;};
#include "../src/integration/lagi_e022_camera_script.inc"
int main(int argc,char** argv){assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);std::vector<u8> bytes{std::istreambuf_iterator<char>(in),{}};overlay.m_data=bytes.data();overlay.m_dataSize=bytes.size();sKernelScriptFunctions f;lagiBindE022CameraScriptFunctions(f);assert(f.m_oneArg.size()==2&&f.m_twoArg.size()==1);auto setup=f.m_twoArg.at(0x605bbb8).func;auto inFade=f.m_oneArg.at(0x605be20).func;auto outFade=f.m_oneArg.at(0x605be98).func;
 assert(setup(0x605e048,0x605e050)==-1);auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
 assert(inFade(60)==-1);assert(setup(0x605e048,0x605e050)==0);assert((camera.m14==std::array<s32,3>{10,11,12})&&camera.m10.packed==0x191a1a&&camera.m30_colorIntensity==0x8000&&camera.m_UpdateMethod==townCamera_update&&camera.m_DrawMethod==townCamera_draw&&lights==1&&resets==1);assert(vdp2Controls.m_isDirty&&vdp2Controls.m20_registers[0].m112_CLOFSL==16&&vdp2Controls.m20_registers[1].m112_CLOFSL==16);assert(inFade(60)==0&&outFade(1)==0&&outFade(60)==0&&fadeIn==1&&fadeOut==2);assert(inFade(1)==-1&&outFade(0)==-1);
 g_fadeControls.m_4C=1;g_fadeControls.m_4D=255;vdp2Controls={};assert(setup(0x605e048,0x605e050)==0&&!vdp2Controls.m_isDirty);gModuleManager=&foreign;assert(outFade(60)==-1);gModuleManager=&manager;root.m4_pSubTask=nullptr;assert(setup(0x605e048,0x605e050)==-1);root.m4_pSubTask=&task;task.finished=true;assert(inFade(60)==-1);task.finished=false;overlay.m_name="TWN_E021.PRG";assert(outFade(60)==-1);overlay.m_name="TWN_E022.PRG";assert(setup(0,0)==-1);overlay.m_dataSize=16;assert(setup(0x605e048,0x605e050)==-1);std::cout<<"E022 camera callback ownership and original light data: PASS\n";
}
