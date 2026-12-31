#include "lagi/battle_startup.h"
#include "lagi/battle_loading_cover.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
using u8=std::uint8_t;
struct s_workArea{};
struct Manager{int m2_currentBattleOverlayId=0,m6_subBattleId=0;}manager;
Manager* gBattleManager=nullptr;
struct Entry{std::string m4_prg;unsigned mC_numSubBattles;std::string m8_fnt="A3.FNT";};
struct Common{std::vector<Entry> battleOverlaySetup;}common;
Common* gCommonFile=nullptr;
int selectedDisc=1,initializations=0,entries=0,reports=0;
bool loadSucceeds=true,allocationSucceeds=true;
struct FadeValue{int value=255;int getInteger()const{return value;}};
struct {struct {bool m20_stopped=true;FadeValue m0_color[3];}m0_fade0;}g_fadeControls;
unsigned resourceBytes=lagi::battle_generic_minimum_bytes;
unsigned tutorialBytes=392928;
unsigned x0Bytes=446076;
int x0Entries=0;
unsigned centerBytes=370416;
int centerEntries=0;
unsigned zoneBytes=391532;
unsigned getFileSize(const char* name){
    if (std::string(name)=="BTL_X0.PRG") return x0Bytes;
    if (std::string(name)=="BTL_A7_2.PRG") return centerBytes;
    if (std::string(name)=="BTL_A7.PRG") return zoneBytes;
    if (std::string(name).find("BTL_A5")==0) return 1;
    if(std::string(name)=="BTL_T0.PRG")return tutorialBytes;assert(std::string(name)=="BTL_A3.PRG");return resourceBytes;}
struct BTL_GenericData{u8* m_data=nullptr;unsigned m_dataSize=0;static void staticInit();};
BTL_GenericData* g_BTL_GenericData=nullptr;
void BTL_GenericData::staticInit(){
    assert(!g_BTL_GenericData);++initializations;g_BTL_GenericData=new BTL_GenericData;
    if(loadSucceeds){g_BTL_GenericData->m_data=new u8[1];g_BTL_GenericData->m_dataSize=resourceBytes;}
}
namespace lagi::disc {int selected_disc(){return selectedDisc;}}
namespace lagi::platform::logging {template<class... T>void writef(const char*,T...){++reports;}}
s_workArea* expectedParent=nullptr;
s_workArea* overlayStart_BTL_A3(s_workArea* parent){assert(parent==expectedParent);++entries;return allocationSucceeds?parent:nullptr;}
int bossEntries=0;
int tutorialEntries=0;
s_workArea* overlayStart_BTL_T0(s_workArea* parent){assert(parent==expectedParent);++tutorialEntries;return allocationSucceeds?parent:nullptr;}
s_workArea* overlayStart_BTL_A3_2(s_workArea* parent){assert(parent==expectedParent);++bossEntries;return allocationSucceeds?parent:nullptr;}
s_workArea* overlayStart_BTL_X0(s_workArea* parent){
    assert(parent==expectedParent);++x0Entries;return allocationSucceeds?parent:nullptr;
}
s_workArea* overlayStart_BTL_A7_2(s_workArea* parent){
    assert(parent==expectedParent);++centerEntries;return allocationSucceeds?parent:nullptr;
}
int zoneEntries=0,desertEntries=0;
s_workArea* overlayStart_BTL_A7(s_workArea* parent){
    assert(parent==expectedParent);++zoneEntries;return allocationSucceeds?parent:nullptr;
}
s_workArea* overlayStart_BTL_A5(s_workArea* parent){++desertEntries;return parent;}
s_workArea* overlayStart_BTL_A5_2(s_workArea* parent){++desertEntries;return parent;}
s_workArea* overlayStart_BTL_A5_3(s_workArea* parent){++desertEntries;return parent;}
struct {struct {u8 m2_rider1=1,m3_rider2=2;} gameStats;} mainGameState;
std::string startupError;
int genericDisc=-1;
bool bossGrowthOwnerReady(const void*){return false;}
void lagiRegisterNativeVdp1Owner(const void*,lagi::NativeVdp1OwnerRegistration::Ready){}
#include "service.inc"
struct sBattleOverlayTask:s_workArea {int m0=1,m2_numLoadedFnt=0;};
struct {int m4=0;}graphicEngineStatus;
std::string sBattleOverlayName;int fontLoads=0;
void loadFnt(const char*){assert(g_BTL_GenericData);++fontLoads;}
#include "overlay.inc"
int main(){
    s_workArea invalidParent;
    assert(!lagiEnterNativeA3Battle(&invalidParent));
    assert(!lagiPrepareNativeA3Battle() && initializations==0);
    const int firstError=reports;assert(!lagiPrepareNativeA3Battle() && reports==firstError);
    gBattleManager=&manager;gCommonFile=&common;
    assert(!lagiPrepareNativeA3Battle());
    common.battleOverlaySetup={{"BTL_A3.PRG",10},{"BTL_A3_2.PRG",2},{"BTL_A7_2.PRG",1},{"BTL_T0.PRG",6}};
    manager.m2_currentBattleOverlayId=-1;assert(!lagiPrepareNativeA3Battle());
    assert(!lagiEnterNativeA3Battle(&invalidParent));
    manager.m2_currentBattleOverlayId=4;assert(!lagiEnterNativeA3Battle(&invalidParent));
    manager.m2_currentBattleOverlayId=2;assert(!lagiPrepareNativeA3Battle() && initializations==0);
    assert(!lagiEnterNativeA3Battle(&invalidParent) && !entries && !bossEntries && !zoneEntries && !tutorialEntries && !desertEntries);
    manager.m2_currentBattleOverlayId=0;manager.m6_subBattleId=10;assert(!lagiPrepareNativeA3Battle());
    manager.m6_subBattleId=-1;assert(!lagiPrepareNativeA3Battle());
    assert(!lagiEnterNativeA3Battle(&invalidParent));
    manager.m6_subBattleId=10;assert(!lagiEnterNativeA3Battle(&invalidParent));
    manager.m6_subBattleId=0;assert(!lagiEnterNativeA3Battle(nullptr));
    assert(!entries && !bossEntries && !zoneEntries && !tutorialEntries && !desertEntries);
    manager.m6_subBattleId=3;resourceBytes=0;assert(!lagiPrepareNativeA3Battle() && initializations==0);
    resourceBytes=lagi::battle_generic_minimum_bytes;loadSucceeds=false;
    assert(!lagiPrepareNativeA3Battle() && initializations==1 && !g_BTL_GenericData);
    loadSucceeds=true;assert(lagiPrepareNativeA3Battle() && initializations==2 && g_BTL_GenericData);
    assert(lagiPrepareNativeA3Battle() && initializations==2);
    s_workArea parent;expectedParent=&parent;allocationSucceeds=false;
    assert(!lagiEnterNativeA3Battle(&parent) && entries==1);
    const auto allocationError=reports;
    assert(lagiPrepareNativeA3Battle());assert(!lagiEnterNativeA3Battle(&parent) && reports==allocationError);
    allocationSucceeds=true;assert(lagiEnterNativeA3Battle(&parent) && entries==3);
    ++selectedDisc;assert(!lagiPrepareNativeA3Battle() && initializations==2);
    --selectedDisc;
    sBattleOverlayTask task;expectedParent=&task;allocationSucceeds=false;
    lagi::battleLoadingCover.begin();g_fadeControls.m0_fade0.m20_stopped=false;
    const int entriesBeforeCover=entries;
    for(int i=0;i<60;++i){
        battleOverlayTask_Draw(&task);
        assert(task.m0==1 && fontLoads==0 && entries==entriesBeforeCover);
        assert(lagi::battleLoadingCover.retainPreviousScene(12)); // Old outgoing geometry cannot release cover.
    }
    g_fadeControls.m0_fade0.m20_stopped=true;
    g_fadeControls.m0_fade0.m0_color[1].value=254;
    battleOverlayTask_Draw(&task);assert(fontLoads==0);
    g_fadeControls.m0_fade0.m0_color[1].value=255;
    battleOverlayTask_Draw(&task);assert(task.m0==1 && fontLoads==2);
    assert(lagi::battleLoadingCover.retainPreviousScene(0));
    battleOverlayTask_Draw(&task);assert(task.m0==1 && fontLoads==2);
    allocationSucceeds=true;battleOverlayTask_Draw(&task);
    assert(task.m0==2 && fontLoads==2);const int started=entries;
    assert(!lagi::battleLoadingCover.retainPreviousScene(1));
    battleOverlayTask_Draw(&task);assert(entries==started && task.m0==2);
    manager.m2_currentBattleOverlayId=1;manager.m6_subBattleId=0;expectedParent=&parent;
    assert(lagiEnterNativeA3Battle(&parent) && bossEntries==1 && entries==started);
    manager.m2_currentBattleOverlayId=3;
    for(int lesson=0;lesson<6;++lesson){manager.m6_subBattleId=lesson;assert(lagiPrepareNativeA3Battle());assert(lagiEnterNativeA3Battle(&parent));}
    assert(tutorialEntries==6 && entries==started && bossEntries==1);
    manager.m6_subBattleId=6;assert(!lagiPrepareNativeA3Battle());
    manager.m6_subBattleId=-1;assert(!lagiPrepareNativeA3Battle());
    manager.m6_subBattleId=0;tutorialBytes=392927;assert(!lagiPrepareNativeA3Battle());tutorialBytes=392928;
    allocationSucceeds=false;assert(!lagiEnterNativeA3Battle(&parent));allocationSucceeds=true;
    manager.m2_currentBattleOverlayId=2;assert(!lagiEnterNativeA3Battle(&parent) && tutorialEntries==7 && entries==started);
    sBattleOverlayTask blocked;expectedParent=&blocked;
    battleOverlayTask_Draw(&blocked);
    assert(blocked.m0==1 && !blocked.m2_numLoadedFnt);
    common.battleOverlaySetup[2]={"BTL_A7.PRG",9,"BTL_A7.FNT"};
#if LAGI_FORBIDDEN_ZONE
    zoneBytes=391531;
    battleOverlayTask_Draw(&blocked);
    assert(blocked.m0==1 && !blocked.m2_numLoadedFnt && !zoneEntries);
    zoneBytes=391532;
    manager.m6_subBattleId=9;
    battleOverlayTask_Draw(&blocked);
    assert(blocked.m0==1 && !blocked.m2_numLoadedFnt && !zoneEntries);
    for(int sub=0;sub<9;++sub){
        manager.m6_subBattleId=sub;
        sBattleOverlayTask a7;expectedParent=&a7;
        lagi::battleLoadingCover.begin();
        const int before=fontLoads;
        allocationSucceeds=false;
        battleOverlayTask_Draw(&a7);
        assert(a7.m0==1 && zoneEntries==2*sub+1 && fontLoads==before+2);
        allocationSucceeds=true;
        battleOverlayTask_Draw(&a7);
        assert(a7.m0==2 && zoneEntries==2*sub+2 && fontLoads==before+2);
        battleOverlayTask_Draw(&a7);
        assert(zoneEntries==2*sub+2 && entries==started);
        // E.6B continued publishing 119 field submissions without an engine.
        assert(lagi::battleLoadingCover.retainPreviousScene(119,false));
        assert(lagi::battleLoadingCover.retainPreviousScene(0,true));
        assert(!lagi::battleLoadingCover.retainPreviousScene(1,true));
    }
#else
    battleOverlayTask_Draw(&blocked);
    assert(blocked.m0==1 && !blocked.m2_numLoadedFnt && !zoneEntries);
#endif
    manager.m6_subBattleId=0;
    for(auto name:{"BTL_A5.PRG","BTL_A5_2.PRG","BTL_A5_3.PRG"}){
        common.battleOverlaySetup[2]={name,1};
        sBattleOverlayTask desert;
        battleOverlayTask_Draw(&desert);
        assert(desert.m0==2);
    }
    assert(desertEntries==3 && !centerEntries);
    common.battleOverlaySetup.resize(20);
    common.battleOverlaySetup[19]={"BTL_A7_2.PRG",1};
    manager.m2_currentBattleOverlayId=19;
    sBattleOverlayTask center;expectedParent=&center;
    lagi::battleLoadingCover.begin();
#if LAGI_CENTER_BATTLE
    --centerBytes;
    assert(!lagiPrepareNativeA3Battle() && !lagiEnterNativeA3Battle(&center));
    battleOverlayTask_Draw(&center);
    assert(center.m0==1 && !center.m2_numLoadedFnt && !centerEntries);
    ++centerBytes;
    manager.m6_subBattleId=1;
    assert(!lagiPrepareNativeA3Battle() && !lagiEnterNativeA3Battle(&center));
    manager.m6_subBattleId=0;
    allocationSucceeds=false;
    battleOverlayTask_Draw(&center);
    assert(center.m0==1 && centerEntries==1);
    allocationSucceeds=true;
    battleOverlayTask_Draw(&center);
    battleOverlayTask_Draw(&center);
    assert(center.m0==2 && centerEntries==2);
#else
    battleOverlayTask_Draw(&center);
    assert(center.m0==1 && !centerEntries);
#endif
    common.battleOverlaySetup[14]={"BTL_X0.PRG",3,"BTL_X0.FNT"};
    sBattleOverlayTask x0;expectedParent=&x0;
    lagi::battleLoadingCover.begin();
    common.battleOverlaySetup[19]=common.battleOverlaySetup[14];
    assert(!lagiEnterNativeA3Battle(&x0));
    manager.m2_currentBattleOverlayId=14;
    for(int sub:{1,2}){
        manager.m6_subBattleId=sub;
        assert(!lagiPrepareNativeA3Battle() && !lagiEnterNativeA3Battle(&x0));
    }
    manager.m6_subBattleId=0;
    --x0Bytes;
    battleOverlayTask_Draw(&x0);
    assert(!x0Entries && !x0.m2_numLoadedFnt && !lagiEnterNativeA3Battle(&x0));
    ++x0Bytes;
#if LAGI_CENTER_BATTLE
    allocationSucceeds=false;
    battleOverlayTask_Draw(&x0);
    assert(x0.m0==1 && x0Entries==1);
    allocationSucceeds=true;
    battleOverlayTask_Draw(&x0);
    battleOverlayTask_Draw(&x0);
    assert(x0.m0==2 && x0Entries==2 && centerEntries==2);
#else
    battleOverlayTask_Draw(&x0);
    assert(x0.m0==1 && !x0Entries);
#endif
    delete[] g_BTL_GenericData->m_data;delete g_BTL_GenericData;g_BTL_GenericData=nullptr;
    puts("PASS: generated overlay Draw, production preflight and dispatch, mocked factories, fade and retry");
}
