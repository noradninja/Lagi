// BTL_A3 06070E9C: synchronous frame340 text-layer followup, not a task.
#include "lagi/garil_boss_growth_followup.h"
#include "battle/battleGenericData.h"
#include "commonOverlay.h"

namespace {
bool drawSpecialGrowthFollowup(s_workArea* owner,sBattleOverlayTask& overlay){
    auto* linked=lagi::tasks::find_linked_work_area_task(owner);
    if(!owner || owner!=activeBossGrowthParent || !linked || linked->isFinished() ||
       !growthEngineLive(overlay) || !g_BTL_GenericData || !gCommonFile ||
       gBattleManager->m2_currentBattleOverlayId!=0x11 || gBattleManager->m6_subBattleId!=0)return false;
    auto* parent=static_cast<LagiBossGrowthParent*>(owner);
    if(parent->overlay!=&overlay || !parent->liveReplacement() ||
       parent->timeline.phase!=3 || parent->timeline.subphase!=10 ||
       parent->timeline.frame!=340 || parent->timeline.followupDone || parent->timeline.fault)return false;
    lagi::GrowthFollowupData data;
    const auto& b=*g_BTL_GenericData;const auto& c=*gCommonFile;
    if(!lagi::decodeGrowthFollowup({b.m_data,b.m_dataSize,b.m_base},{c.m_data,c.m_dataSize,c.m_base},data))return false;
    // The original item renderer uses font-map palette selection and the
    // same two-row glyph encoding as Azel's large-font routine. Keep the
    // debug print cursor/palette private to this synchronous operation.
    const auto saved=vdp2PrintStatus;
    clearVdp2TextMemory(); // original frame340 clears the preceding text
    lagi::drawGrowthFollowup(data,[](unsigned x,unsigned y,unsigned palette,const char* text){
        vdp2PrintStatus.m10_palette=static_cast<u16>(palette<<12);
        vdp2DebugPrintSetPosition(x,y);vdp2PrintfLargeFont("%s",text);
    },[](unsigned x,unsigned y,unsigned icon){displayObjectIcon(0,x,y,icon);});
    vdp2PrintStatus=saved;
    return true;
}
}
void lagiBindBossGrowthFollowupServices(LagiBossGrowthServices& services){services.specialResultFollowup=&drawSpecialGrowthFollowup;}
