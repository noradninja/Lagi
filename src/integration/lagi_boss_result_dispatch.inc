#include "lagi/native_boss_result_dispatch.h"
#include "lagi/native_boss_growth_engine.h"
#include "items.h"

bool lagiDispatchGarilBossGrowth(s_workArea* result){
    if(!growthEngineLinked(result) || !growthEngineLinked(gBattleManager) ||
       gBattleManager->m0_status!=3 || gBattleManager->m2_currentBattleOverlayId!=0x11 ||
       gBattleManager->m6_subBattleId!=0)return false;
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!growthEngineLinked(overlay) || !growthEngineLive(*overlay) ||
       !growthEngineLinked(overlay->m18_dragon) || !g_BTL_GenericData || !gCommonFile)return false;
    // Validate the same authored award records the followup will display.
    // No inventory/text/flag mutation if admission or task creation fails.
    const auto& b=*g_BTL_GenericData;const auto& c=*gCommonFile;
    lagi::GrowthFollowupData data;
    if(!lagi::decodeGrowthFollowup({b.m_data,b.m_dataSize,b.m_base},{c.m_data,c.m_dataSize,c.m_base},data))return false;
    LagiBossGrowthServices services;
    lagiBindBossGrowthEngineServices(services);
    lagiBindBossGrowthFrameServices(services);
    lagiBindBossGrowthPulseServices(services);
    lagiBindBossGrowthEffectServices(services);
    lagiBindBossGrowthReplacementServices(services);
    lagiBindBossGrowthFollowupServices(services);
    if(!services.complete() || !lagiCreateBossGrowthParent(result,services))return false;
    // Original 06061372..0606150E: sibling first, clear text, refresh
    // animation and set (not increment) each authored unlock count.
    clearVdp2TextMemory();
    overlay->m18_dragon->m1C4|=0x40u;
    for(const auto& item:data.items)mainGameState.setItemCount(static_cast<eItems>(item.id),1);
    return true;
}
