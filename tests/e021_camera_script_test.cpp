#include "lagi/e021_scene_preflight.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using s32=std::int32_t;using s8=std::int8_t;using u32=std::uint32_t;using u8=std::uint8_t;
struct Overlay;
struct sSaturnPtr{Overlay* m_file{};u32 m_offset{};sSaturnPtr operator+(unsigned i)const{return {m_file,m_offset+i};}};
struct Overlay{std::string m_name="TWN_E021.PRG";u8* m_data{};std::size_t m_dataSize{};u32 m_base{0x6054000};sSaturnPtr getSaturnPtr(u32 a){return {this,a};}};
static Overlay overlay;static Overlay* gCurrentTownOverlay=&overlay;
struct RGB{u32 packed{};u32 toU32()const{return packed;}};
s32 readSaturnS32(sSaturnPtr p){return static_cast<s32>(lagi::E021Bytes{p.m_file->m_data,p.m_file->m_dataSize,p.m_file->m_base}.longword(p.m_offset));}
RGB readSaturnRGB8(sSaturnPtr p){auto* b=p.m_file->m_data+(p.m_offset-p.m_file->m_base);return {u32(b[0])|(u32(b[1])<<8)|(u32(b[2])<<16)};}
struct sCameraTask{sSaturnPtr m8_colorData;std::array<s32,3> m14;RGB m10;u32 m30_colorIntensity;void(*m_UpdateMethod)(sCameraTask*);void(*m_DrawMethod)(sCameraTask*);u8 m2{},m0_colorMode{};};
static sCameraTask camera;static sCameraTask* cameraTaskPtr=&camera;
struct s_task{bool finished{};bool isFinished(){return finished;}};
static s_task task;static bool linked=true;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){return linked&&p==&camera?&task:nullptr;}}
struct sMatrix4x3{s32 m[3][4]{};};
static unsigned matrixStage{},falloffs{},resets{},fadeIn{},fadeOut{};
static std::array<u32,3> falloff;
void initMatrixToIdentity(sMatrix4x3* m){matrixStage=1;*m={};}
void rotateMatrixShiftedY(s32 y,sMatrix4x3*){assert(matrixStage==1&&y==0x04888888);matrixStage=2;}
void rotateMatrixShiftedX(s32 x,sMatrix4x3* m){assert(matrixStage==2&&x==0x03f49f49);matrixStage=3;for(int i=0;i<3;++i){m->m[i][2]=i*123-100;m->m[i][3]=999;}}
void generateLightFalloffMap(u32 a,u32 b,u32 c){assert(matrixStage==3);falloff={a,b,c};++falloffs;}
void townCamera_update(sCameraTask*){}void townCamera_draw(sCameraTask*){}
struct {u8 m_4C{},m_4D{};}g_fadeControls;
struct Regs{unsigned m112_CLOFSL{};};struct{Regs m20_registers[2];bool m_isDirty{};}vdp2Controls;
void resetProjectVector(){++resets;}
s32 TwnFadeIn(s32 d){assert(d==60);++fadeIn;return 0;}
s32 TwnFadeOut(s32 d){assert(d==1||d==60);++fadeOut;return 0;}
template<class T>struct Named{T func;const char* name;};
struct sKernelScriptFunctions{std::map<u32,Named<s32(*)(s32)>> m_oneArg;std::map<u32,Named<s32(*)(s32,s32)>> m_twoArg;};
#include "../src/integration/lagi_e021_camera_script.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<u8> bytes(std::istreambuf_iterator<char>(f),{});
    overlay.m_data=bytes.data();overlay.m_dataSize=bytes.size();
    std::vector<lagi::E021ScriptRecord> records;assert(lagi::decodeE021Script({bytes.data(),bytes.size(),overlay.m_base},0x06054174,records));
    sKernelScriptFunctions funcs;lagiBindE021CameraScriptFunctions(funcs);
    assert(funcs.m_oneArg.size()==2&&funcs.m_twoArg.size()==1);
    unsigned calls=0;
    for(const auto& r:records)if(r.opcode==7){
        if(r.target==0x0605c4a0){assert(funcs.m_twoArg.at(r.target).func(r.arguments[0],r.arguments[1])==0);++calls;}
        else if(r.target==0x0605c708||r.target==0x0605c780){assert(funcs.m_oneArg.at(r.target).func(r.arguments[0])==0);++calls;}
    }
    assert(calls==4&&fadeIn==1&&fadeOut==2&&falloffs==1&&resets==1);
    assert(camera.m8_colorData.m_file==&overlay&&camera.m8_colorData.m_offset==0x06060da8&&camera.m30_colorIntensity==0x8000);
    assert((camera.m14==std::array<s32,3>{-100,23,146}));assert(camera.m10.packed==0x090b0b);
    assert((falloff==std::array<u32,3>{0x080a0a,0xf6f7f8,0x050404}));
    assert(camera.m_UpdateMethod==&townCamera_update&&camera.m_DrawMethod==&townCamera_draw&&!camera.m2&&!camera.m0_colorMode);
    for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){g_fadeControls.m_4C=a;g_fadeControls.m_4D=b;vdp2Controls={};vdp2Controls.m20_registers[0].m112_CLOFSL=1;vdp2Controls.m20_registers[1].m112_CLOFSL=2;
        assert(e021SetupCameraLight(0x06060da0,0x06060da8)==0);const bool allowed=static_cast<s8>(b)>=static_cast<s8>(a);
        assert(vdp2Controls.m_isDirty==allowed&&vdp2Controls.m20_registers[0].m112_CLOFSL==(allowed?16:1)&&vdp2Controls.m20_registers[1].m112_CLOFSL==(allowed?16:2));}
    const auto count=falloffs;linked=false;assert(e021SetupCameraLight(0x06060da0,0x06060da8)==-1&&e021CameraFadeIn(60)==-1);linked=true;task.finished=true;assert(e021CameraFadeOut(60)==-1);task.finished=false;
    overlay.m_name="TWN_E011.PRG";assert(e021SetupCameraLight(0x06060da0,0x06060da8)==-1);overlay.m_name="TWN_E021.PRG";
    assert(e021SetupCameraLight(0,0)==-1);overlay.m_dataSize=16;assert(e021SetupCameraLight(0x06060da0,0x06060da8)==-1);overlay.m_dataSize=bytes.size();
    camera.m0_colorMode=1;assert(e021CameraFadeIn(60)==-1&&falloffs==count&&fadeIn==1&&fadeOut==2);
}
