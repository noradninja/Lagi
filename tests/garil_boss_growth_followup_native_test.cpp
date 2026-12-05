// Actual followup adapter and supplied Azel VDP2 text bodies; task/VRAM
// services are controlled host substitutes. See companion Python runner.
#include <array>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;
struct PrintStatus {s32 m0_X,m4_Y,m8_oldX,mC_oldY;u16 m10_palette,m14_oldPalette;};
static PrintStatus vdp2PrintStatus{5,6,7,8,0x9000,0x8000};
constexpr u32 vdp2TextMemoryOffset=0x6000;
static std::array<u16,64*64> tilemap;
static unsigned writes{},clears{};
static void clearVdp2TextMemory(){tilemap.fill(0);++clears;}
static void setVdp2VramU16(u32 address,u16 data){assert(address>=vdp2TextMemoryOffset && !(address&1));tilemap.at((address-vdp2TextMemoryOffset)/2)=data;++writes;}
#include "vdp2_font.inc"
struct s_workArea{};
struct s_task{bool finished{};bool isFinished(){return finished;}};
struct sBattleOverlayTask{};
struct Timeline{int phase=3,subphase=10,frame=340;bool followupDone{},fault{};};
struct LagiBossGrowthParent:s_workArea{sBattleOverlayTask* overlay{};Timeline timeline;bool replacement=true;bool liveReplacement(){return replacement;}};
static LagiBossGrowthParent parent;
static s_workArea* activeBossGrowthParent=&parent;
static s_task task;static bool linked=true,live=true;
namespace lagi::tasks {s_task* find_linked_work_area_task(const void* p){return p==&parent&&linked?&task:nullptr;}}
static bool growthEngineLive(sBattleOverlayTask&){return live;}
struct Manager{unsigned m2_currentBattleOverlayId=0x11,m6_subBattleId=0;} manager;
static Manager* gBattleManager=&manager;
struct File{u8* m_data{};u32 m_dataSize{},m_base{};};
static File b,c;static File *g_BTL_GenericData=&b,*gCommonFile=&c;
struct LagiBossGrowthServices{bool(*specialResultFollowup)(s_workArea*,sBattleOverlayTask&){};};
#include "../src/integration/lagi_boss_growth_followup.inc"
static std::vector<u8> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto battle=read(argv[1]),common=read(argv[2]);b={battle.data(),u32(battle.size()),0x6054000};c={common.data(),u32(common.size()),0x200000};
    sBattleOverlayTask overlay,foreign;parent.overlay=&overlay;
    LagiBossGrowthServices services;lagiBindBossGrowthFollowupServices(services);assert(services.specialResultFollowup);
    auto draw=[&]{return services.specialResultFollowup(&parent,overlay);};
    tilemap.fill(0x1234);const auto before=tilemap;const auto saved=vdp2PrintStatus;
    auto reject=[&]{assert(!draw()&&tilemap==before&&!writes&&!clears);};
    linked=false;reject();linked=true;task.finished=true;reject();task.finished=false;
    live=false;reject();live=true;manager.m2_currentBattleOverlayId=0x12;reject();manager.m2_currentBattleOverlayId=0x11;
    manager.m6_subBattleId=1;reject();manager.m6_subBattleId=0;parent.overlay=&foreign;reject();parent.overlay=&overlay;
    parent.replacement=false;reject();parent.replacement=true;parent.timeline.frame=339;reject();parent.timeline.frame=340;
    parent.timeline.followupDone=true;reject();parent.timeline.followupDone=false;parent.timeline.fault=true;reject();parent.timeline.fault=false;
    auto length=b.m_dataSize;b.m_dataSize=16;reject();b.m_dataSize=length;
    assert(draw());
    std::array<u16,64*64> expected{};unsigned expectedWrites=0;
    auto text=[&](unsigned x,unsigned y,unsigned palette,const char* name){for(;*name;++name,++x){const u16 tile=u16((palette<<12)+0x63+2*(*name-0x20));expected[y*64+x]=tile;expected[(y+1)*64+x]=tile+1;expectedWrites+=2;}};
    text(13,6,13,"TYPE SELECT ability");text(18,8,12,"activated");text(13,13,13,"BERSERK");
    const char* names[]={"Healing Wing","Assault Wing","Berserker Wing","Swift Wing","Protection Wing"};constexpr unsigned icons[]={1,2,1,2,2};
    for(unsigned i=0;i<5;++i){const unsigned y=13+2*i,tile=0x220+4*icons[i];expected[y*64+21]=tile;expected[y*64+22]=tile+1;expected[(y+1)*64+21]=tile+2;expected[(y+1)*64+22]=tile+3;expectedWrites+=4;text(23,y,12,names[i]);}
    assert(tilemap==expected&&writes==expectedWrites&&clears==1);
    assert(vdp2PrintStatus.m0_X==saved.m0_X&&vdp2PrintStatus.m4_Y==saved.m4_Y&&vdp2PrintStatus.m8_oldX==saved.m8_oldX&&vdp2PrintStatus.mC_oldY==saved.mC_oldY&&vdp2PrintStatus.m10_palette==saved.m10_palette&&vdp2PrintStatus.m14_oldPalette==saved.m14_oldPalette);
    parent.timeline.followupDone=true;assert(!draw()&&tilemap==expected&&writes==expectedWrites&&clears==1);
    std::printf("PASS native followup: %u tile writes, 11 preflight/identity rejections, duplicate blocked\n",writes);
}
