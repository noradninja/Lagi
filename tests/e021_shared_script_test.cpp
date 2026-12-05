#include "lagi/e021_scene_preflight.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using s32=std::int32_t;using s8=std::int8_t;using u16=std::uint16_t;
using u32=std::uint32_t;
template<class T>struct Named{T func;const char* name;};
struct sKernelScriptFunctions{
    std::map<u32,Named<s32(*)()>> m_zeroArg;
    std::map<u32,Named<s32(*)(s32)>> m_oneArg;
    std::map<u32,Named<s32(*)(s32,s32,s32)>> m_threeArg;
};
static s32 townStartCutscenePlayback(){return 11;}static s32 townIsCutsceneDone(){return 12;}
static s32 townGetCutsceneHalfPosition(){return 13;}static s32 townDeleteCutscene(){return 14;}
static s32 disableMainLogic(){return 15;}static s32 enableMainLogic(){return 16;}
static s32 createEPKPlayer(s32 arg){return arg;}
struct Channel{u32 m0_color;};
struct FadeControls{Channel m0_fade0{0xaaaa},m24_fade1{0xbbbb};std::uint8_t m_4C{},m_4D{};}g_fadeControls;
struct Register{u16 m112_CLOFSL{};};
struct Controls{Register m20_registers[2];bool m_isDirty{};}vdp2Controls;
struct Request{Channel* channel;u32 from,to,steps;};
static std::vector<Request> requests;
static u32 convertColorToU32ForFade(u32 color){return color;}
static s32 fadePalette(Channel* c,u32 from,u32 to,u32 steps){requests.push_back({c,from,to,steps});return 0;}
#include "../src/integration/lagi_e021_shared_script.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    std::vector<lagi::E021ScriptRecord> records;assert(lagi::decodeE021Script({bytes.data(),bytes.size(),0x06054000},0x06054174,records));
    sKernelScriptFunctions funcs;lagiBindE021SharedScriptFunctions(funcs);
    assert(funcs.m_zeroArg.size()==6&&funcs.m_oneArg.size()==2&&funcs.m_threeArg.size()==1);
    assert(funcs.m_zeroArg.at(0x06057d54).func()==11&&funcs.m_zeroArg.at(0x06057d76).func()==12);
    assert(funcs.m_zeroArg.at(0x06057db4).func()==13&&funcs.m_zeroArg.at(0x06057dec).func()==14);
    assert(funcs.m_zeroArg.at(0x06057294).func()==15&&funcs.m_zeroArg.at(0x060572a2).func()==16);
    assert(funcs.m_oneArg.at(0x06057d2c).func(0x06054ba5)==0x06054ba5);
    unsigned fades=0,writes=0;
    for(const auto& r:records)if(r.opcode==7&&r.target==0x06058d5c){
        requests.clear();assert(funcs.m_threeArg.at(r.target).func(r.arguments[0],r.arguments[1],r.arguments[2])==0);
        assert(requests.size()==unsigned(bool(r.arguments[2]&1))+unsigned(bool(r.arguments[2]&2)));
        for(auto& req:requests){assert(req.to==r.arguments[0]&&req.steps==r.arguments[1]);assert(req.from==req.channel->m0_color);}
        if(r.arguments[2]==3)assert(requests[0].channel==&g_fadeControls.m0_fade0&&requests[1].channel==&g_fadeControls.m24_fade1);
        ++fades;writes+=requests.size();
    }
    assert(fades==46&&writes==84);
    for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
        g_fadeControls.m_4C=a;g_fadeControls.m_4D=b;vdp2Controls={};
        vdp2Controls.m20_registers[0].m112_CLOFSL=0x11;vdp2Controls.m20_registers[1].m112_CLOFSL=0x22;
        funcs.m_oneArg.at(0x06058d08).func(0);
        const bool allowed=static_cast<s8>(b)>=static_cast<s8>(a);
        assert(vdp2Controls.m_isDirty==allowed&&vdp2Controls.m20_registers[0].m112_CLOFSL==(allowed?0:0x11)&&vdp2Controls.m20_registers[1].m112_CLOFSL==(allowed?0:0x22));
    }
    requests.clear();funcs.m_threeArg.at(0x06058d5c).func(0xffff,1,2);assert(requests.size()==1&&requests[0].channel==&g_fadeControls.m24_fade1);
    requests.clear();funcs.m_threeArg.at(0x06058d5c).func(0xffff,1,0);assert(requests.empty());
}
