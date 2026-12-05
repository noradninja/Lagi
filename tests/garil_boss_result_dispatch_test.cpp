#include <cassert>
#include <array>
#include <fstream>
#include <iterator>
#include <vector>
#include "lagi/native_boss_growth_parent.h"
#include "lagi/garil_boss_growth_followup.h"
using u8=std::uint8_t;using u32=std::uint32_t;
struct s_workArea{};
struct sBattleResultScreen:s_workArea{int m72=6,m4=90;};
struct Dragon:s_workArea{unsigned m1C4=0x200;};
struct sBattleOverlayTask:s_workArea{Dragon* m18_dragon{};};
struct Manager:s_workArea{int m0_status=3,m2_currentBattleOverlayId=0x11,m6_subBattleId=0;sBattleOverlayTask* m10_battleOverlay{};};
static Manager manager;static Manager* gBattleManager=&manager;
struct File{u8* m_data{};u32 m_dataSize{},m_base{};};
static File b,c;static File *g_BTL_GenericData=&b,*gCommonFile=&c;
static const void* dead{};static bool live=true,created=false,failCreate=false,omitFollowup=false;
static unsigned creates{},clears{},ends{},resets{},unsupported{},logs{};
static Dragon dragon;static sBattleOverlayTask overlay;static s_workArea growth;
static bool growthEngineLinked(const void* p){return p&&p!=dead;}
static bool growthEngineLive(sBattleOverlayTask& o){return live&& &o==&overlay;}
enum eItems:std::int16_t{Dummy=0,Last=0xff};
struct Game{std::vector<unsigned> ids;std::array<int,256> counts{};void setItemCount(eItems id,int count){assert(created&&clears&&dragon.m1C4==0x240&&count==1);ids.push_back(id);counts.at(id)=count;}}mainGameState;
static void clearVdp2TextMemory(){assert(created&&dragon.m1C4==0x200);++clears;}
void lagiBindBossGrowthEngineServices(LagiBossGrowthServices& s){s.prepareCamera=s.beginEngineGrowth=s.restoreCamera=[](sBattleOverlayTask&){return true;};s.containFault=[](sBattleOverlayTask&,bool){};}
void lagiBindBossGrowthFrameServices(LagiBossGrowthServices& s){s.requestFrameRetention=[](s_dragonState&)->std::uint64_t{return 1;};s.takeFrameRetention=[](std::uint64_t){return true;};s.cancelFrameRetention=[](std::uint64_t){};}
void lagiBindBossGrowthPulseServices(LagiBossGrowthServices& s){s.triggerDragonEffect=s.clearDragonChangeFlag=[](sBattleOverlayTask&){return true;};}
void lagiBindBossGrowthEffectServices(LagiBossGrowthServices& s){s.beginGrowthEffect=[](s_workArea*)->s_workArea*{return &growth;};}
void lagiBindBossGrowthReplacementServices(LagiBossGrowthServices& s){s.commitDragon=[](sBattleOverlayTask&,unsigned,const lagi::BossGrowthResources&,LagiBossGrowthModelContext*&){return true;};}
void lagiBindBossGrowthFollowupServices(LagiBossGrowthServices& s){if(!omitFollowup)s.specialResultFollowup=[](s_workArea*,sBattleOverlayTask&){return true;};}
s_workArea* lagiCreateBossGrowthParent(s_workArea*,const LagiBossGrowthServices& s){assert(s.complete());++creates;if(created||failCreate)return nullptr;created=true;return &growth;}
#include "../src/integration/lagi_boss_result_dispatch.inc"
static bool isCurrentBattleID(int a,int b){return manager.m2_currentBattleOverlayId==a&&manager.m6_subBattleId==b;}
static void createBattleEndTask(s_workArea*,int arg){assert(!arg);++ends;}
static void battleEngine_resetBattleCameraPreset(){++resets;}
static void Unimplemented(){++unsupported;}
static void PDS_Log(const char*,...){++logs;}
struct Buttons{unsigned m6_buttonDown{};};
struct Device{Buttons m0_current;};
struct Devices{Device m0_inputDevices[1];};
struct Input{Devices m4514;}graphicEngineStatus;
#include "result_dispatch.inc"
static std::vector<u8> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto battle=read(argv[1]),common=read(argv[2]);b={battle.data(),u32(battle.size()),0x6054000};c={common.data(),u32(common.size()),0x200000};
    manager.m10_battleOverlay=&overlay;overlay.m18_dragon=&dragon;sBattleResultScreen result;
    auto reject=[&]{assert(!lagiDispatchGarilBossGrowth(&result)&&!clears&&mainGameState.ids.empty()&&dragon.m1C4==0x200);};
    dead=&result;reject();dead=&manager;reject();dead=&overlay;reject();dead=&dragon;reject();dead=nullptr;
    live=false;reject();live=true;manager.m0_status=4;reject();manager.m0_status=3;manager.m6_subBattleId=1;reject();manager.m6_subBattleId=0;
    auto size=b.m_dataSize;b.m_dataSize=16;reject();b.m_dataSize=size;omitFollowup=true;reject();omitFollowup=false;failCreate=true;reject();
    assert(creates==1);graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown=6;result.m4=0;tickResult(&result);assert(result.m72==6&&result.m4==90&&logs==1&&!clears);failCreate=false;
    // Same tick timeout and button: one handoff, no duplicate award.
    result.m4=0;tickResult(&result);assert(result.m72==7&&creates==3&&clears==1&&ends==0&&resets==0);
    assert((mainGameState.ids==std::vector<unsigned>{0xb2,0x9a,0xae,0xb0,0xaf}));assert(!lagiDispatchGarilBossGrowth(&result)&&clears==1&&mainGameState.ids.size()==5);
    // Existing ordinary and unsupported special paths use generated body.
    for(auto pair:std::array<std::array<int,2>,2>{{{{1,15}},{{0x12,0}}}}){manager.m2_currentBattleOverlayId=pair[0];manager.m6_subBattleId=pair[1];result.m72=6;result.m4=0;tickResult(&result);assert(result.m72==7);}
    assert(ends==2&&resets==2);
    manager.m2_currentBattleOverlayId=4;manager.m6_subBattleId=0;result.m72=6;result.m4=0;tickResult(&result);assert(result.m72==6&&unsupported==1&&ends==2);
}
