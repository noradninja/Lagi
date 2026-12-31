#include "lagi/lagi_azel_upstream_prelude.h"
#include "lagi/battle_startup.h"
#include "lagi/native_boss_growth_parent.h"
#include "lagi/battle_loading_cover.h"
#include "lagi/platform.h"
#include "lagi/disc_image.h"
#include "battle/battleManager.h"
#include "battle/battleOverlay.h"
#include "lagi/native_task_disposal.h"
#include "task.h"
#include "battle/battleGenericData.h"
#include "battle/BTL_A3/BTL_A3.h"
#include "battle/BTL_A3_2/BTL_A3_2.h"
#include "battle/BTL_A5/BTL_A5.h"
#include "battle/BTL_A5/BTL_A5_2.h"
#include "battle/BTL_A5/BTL_A5_3.h"
#include "battle/BTL_T0/BTL_T0.h"
#include "commonOverlay.h"
#if LAGI_FORBIDDEN_ZONE
#include "battle/BTL_A7/BTL_A7.h"
#if LAGI_CENTER_BATTLE
#include "battle/BTL_A7/BTL_A7_2.h"
#include "battle/BTL_X0/BTL_X0.h"
#endif
#endif

namespace {
std::string startupError;
int genericDisc=-1;
lagi::NativeVdp1OwnerRegistration vdp1Owner;
lagi::NativeVdp1Retention vdp1Retention;
bool linkedLive(const void* area) {
    auto* task=area?lagi::tasks::find_linked_work_area_task(area):nullptr;
    return task && !task->isFinished();
}
// This is the existing authored integration's readiness predicate, NOT
// an admission rule for the generic service or the renderer.
bool bossGrowthOwnerReady(const void* owner){
    if(!gBattleManager || !linkedLive(gBattleManager) || gBattleManager->m0_status!=3 ||
       gBattleManager->m2_currentBattleOverlayId!=0x11 || gBattleManager->m6_subBattleId!=0)
        return false;
    auto* overlay=gBattleManager->m10_battleOverlay;
    return overlay && static_cast<const void*>(overlay)==owner &&
           linkedLive(overlay) && linkedLive(overlay->m4_battleEngine);
}
bool reject(const std::string& error)
{
    if(startupError!=error){
        lagi::platform::logging::writef("[BattleStartup] waiting: %s\n",error.c_str());
        startupError=error;
    }
    return false;
}

// A successful preflight and native dispatch must agree on which linked
// factories are admitted. Source files alone are not a readiness declaration.
// Keep incomplete overlays out of this table until their native dependencies
// have been integrated and tested.
using NativeBattleFactory = decltype(&overlayStart_BTL_A3);
NativeBattleFactory nativeBattleFactory(const std::string& name)
{
    if(name=="BTL_A3.PRG") return &overlayStart_BTL_A3;
    if(name=="BTL_A3_2.PRG") return &overlayStart_BTL_A3_2;
    if(name=="BTL_T0.PRG") return &overlayStart_BTL_T0;
    if(name=="BTL_A5.PRG") return &overlayStart_BTL_A5;
    if(name=="BTL_A5_2.PRG") return &overlayStart_BTL_A5_2;
    if(name=="BTL_A5_3.PRG") return &overlayStart_BTL_A5_3;
#if LAGI_FORBIDDEN_ZONE
    if(name=="BTL_A7.PRG") return &overlayStart_BTL_A7;
#if LAGI_CENTER_BATTLE
    if(name=="BTL_X0.PRG") return &overlayStart_BTL_X0;
    if(name=="BTL_A7_2.PRG") return &overlayStart_BTL_A7_2;
#endif
#endif
    return nullptr;
}
}

#if LAGI_CENTER_BATTLE
static bool centerBattleReady(const std::string& name, int overlay, int sub)
{
    if (name == "BTL_X0.PRG") {
        if (overlay != 0x0e || sub != 0)
            return reject("unsupported X0 encounter selection");
        return getFileSize(name.c_str()) >= 446076u || reject("X0 battle overlay missing or truncated");
    }
    if (name != "BTL_A7_2.PRG") return true;
    if (overlay != 0x13 || sub != 0)
        return reject("invalid center encounter selection");
    if (getFileSize(name.c_str()) < 370416u)
        return reject("center battle overlay missing or truncated");
    return true;
}
#endif

bool lagiPrepareNativeA3Battle()
{
    const auto& fade=g_fadeControls.m0_fade0;
    const bool startingCoveredLoad=lagi::battleLoadingCover.active && !lagi::battleLoadingCover.loading;
    if(!lagi::battleLoadingCover.allowLoad(fade.m20_stopped,
        fade.m0_color[0].getInteger(),fade.m0_color[1].getInteger(),fade.m0_color[2].getInteger()))
        return false; // Keep publishing the outgoing scene while Azel fades it.
    if(startingCoveredLoad)
        lagi::platform::logging::writef("[BattleLoadingCover] loadUnderWhite=1\n");
    if(!gBattleManager || !gCommonFile)return reject("native manager/COMMON unavailable");
    const int overlay=gBattleManager->m2_currentBattleOverlayId;
    const int sub=gBattleManager->m6_subBattleId;
    // Capture the authored secondary rider selection before A5 initializes.
    // Type 2 is Gash/Gush; zero means the save does not request a passenger.
    static int lastRiderOverlay=-1, lastRiderSub=-1;
    if(overlay!=lastRiderOverlay || sub!=lastRiderSub) {
        lastRiderOverlay=overlay;
        lastRiderSub=sub;
        lagi::platform::logging::writef(
            "[GarilBattleRiders] overlay=%d sub=%d rider1=%u rider2=%u\n",
            overlay,sub,unsigned(mainGameState.gameStats.m2_rider1),
            unsigned(mainGameState.gameStats.m3_rider2));
    }
    if(overlay<0 || static_cast<std::size_t>(overlay)>=gCommonFile->battleOverlaySetup.size())
        return reject("overlay index outside COMMON table");
    const auto& entry=gCommonFile->battleOverlaySetup[overlay];
    const bool desertOverlay = entry.m4_prg=="BTL_A5.PRG" ||
        entry.m4_prg=="BTL_A5_2.PRG" || entry.m4_prg=="BTL_A5_3.PRG";
#if LAGI_FORBIDDEN_ZONE
    const bool zone=entry.m4_prg=="BTL_A7.PRG";
    if(zone && (overlay!=2 || sub<0 || sub>=9 || getFileSize("BTL_A7.PRG")<391532u))
        return reject("invalid Forbidden Zone battle or truncated overlay");
#endif
#if LAGI_CENTER_BATTLE
    if (!centerBattleReady(entry.m4_prg, overlay, gBattleManager->m6_subBattleId)) return false;
#endif
    if(!nativeBattleFactory(entry.m4_prg))
        return reject("overlay not integrated: "+entry.m4_prg);
    if(desertOverlay && getFileSize(entry.m4_prg.c_str())==0u)
        return reject("desert battle overlay missing: "+entry.m4_prg);
    if(sub<0 || static_cast<unsigned>(sub)>=entry.mC_numSubBattles)
        return reject("subbattle index outside authored overlay");
    if(entry.m4_prg=="BTL_T0.PRG" && getFileSize("BTL_T0.PRG")<392928u)
        return reject("BTL_T0.PRG missing/truncated");
    const int disc=lagi::disc::selected_disc();
    if(g_BTL_GenericData && genericDisc>=0 && disc!=genericDisc)
        return reject("disc changed; generic-data cache lifecycle needs restoration");
    if(!g_BTL_GenericData){
        if(getFileSize("BTL_A3.PRG")<lagi::battle_generic_minimum_bytes)
            return reject("BTL_A3.PRG missing/truncated");
        BTL_GenericData::staticInit();
        if(!g_BTL_GenericData || !g_BTL_GenericData->m_data ||
            g_BTL_GenericData->m_dataSize<lagi::battle_generic_minimum_bytes){
            if(g_BTL_GenericData){delete[] g_BTL_GenericData->m_data;delete g_BTL_GenericData;g_BTL_GenericData=nullptr;}
            return reject("BTL_A3.PRG read failed");
        }
        genericDisc=disc;
        lagi::platform::logging::writef("[BattleStartup] generic data ready disc=%d bytes=%u\n",disc,g_BTL_GenericData->m_dataSize);
    }
    return true;
}

bool lagiEnterNativeA3Battle(s_workArea* parent)
{
    // Native entry owns overlay data, current-overlay selection and creation
    // of the music/wait/engine task. No substitute scene or debug stats.
    if(!gBattleManager || !gCommonFile || !parent)
        return reject("native entry manager/COMMON/parent unavailable");
    const int overlay=gBattleManager->m2_currentBattleOverlayId;
    if(overlay<0 || static_cast<std::size_t>(overlay)>=gCommonFile->battleOverlaySetup.size())
        return reject("entry overlay index outside COMMON table");
    const auto& entry=gCommonFile->battleOverlaySetup[overlay];
    const auto& name=entry.m4_prg;
#if LAGI_CENTER_BATTLE
    if (!centerBattleReady(entry.m4_prg, overlay, gBattleManager->m6_subBattleId)) return false;
#endif
    const auto factory=nativeBattleFactory(name);
    if(!factory) return reject("overlay entry not integrated: "+name);
    const int sub=gBattleManager->m6_subBattleId;
    if(sub<0 || static_cast<unsigned>(sub)>=entry.mC_numSubBattles)
        return reject("entry subbattle index outside authored overlay");
    s_workArea* task=factory(parent);
    if(!task)
        return reject("native battle main-task allocation failed: "+name);
    const bool authoredGrowth=name=="BTL_A5_2.PRG" &&
        gBattleManager->m2_currentBattleOverlayId==0x11 && gBattleManager->m6_subBattleId==0;
    lagiRegisterNativeVdp1Owner(authoredGrowth?parent:nullptr,
        authoredGrowth?&bossGrowthOwnerReady:nullptr);
    lagi::platform::logging::writef("[BattleStartup] enter %s overlay=%d sub=%d parent=%p\n",name.c_str(),
        int(gBattleManager->m2_currentBattleOverlayId),int(gBattleManager->m6_subBattleId),static_cast<void*>(parent));
    startupError.clear();
    return true;
}

void lagiRegisterNativeVdp1Owner(const void* owner,lagi::NativeVdp1OwnerRegistration::Ready ready)
{
    vdp1Retention.reset();
    vdp1Owner.enter(owner,ready);
}
void lagiRetireNativeVdp1Owner(const void* owner)
{
    if(vdp1Owner.retire(owner))vdp1Retention.reset();
}
void lagiRetireNativeVdp1Overlay(const s_workArea* owner)
{
    lagiRetireNativeVdp1Owner(owner);
}

lagi::NativeVdp1Control lagiCaptureNativeVdp1Control()
{
    const auto epoch=vdp1Owner.readyEpoch();
    if(!epoch)return {};
    // Capture original bytes, not inferred screen state. No global graphics
    // flag clearing: request acknowledgement belongs to the real consumer.
    return {epoch,static_cast<std::uint8_t>(graphicEngineStatus.m4),
        static_cast<std::uint8_t>(graphicEngineStatus.m5_isTildeDown),vdp1Retention.pending(epoch)};
}

std::uint64_t lagiRequestNativeVdp1Retention()
{
    const auto control=lagiCaptureNativeVdp1Control();
    return vdp1Retention.request(control.epoch);
}
std::uint64_t lagiRequestNativeVdp1RetentionFor(const void* owner)
{
    return owner && owner==vdp1Owner.owner()?lagiRequestNativeVdp1Retention():0;
}
void lagiCompleteNativeVdp1Retention(const lagi::NativeVdp1RetentionReceipt& receipt)
{
    vdp1Retention.complete(receipt);
}
bool lagiTakeNativeVdp1Retention(std::uint64_t serial)
{
    return vdp1Retention.take(serial);
}
void lagiCancelNativeVdp1Retention(std::uint64_t serial)
{
    vdp1Retention.cancel(serial);
}

void lagiBindBossGrowthFrameServices(LagiBossGrowthServices& services)
{
    services.requestFrameRetention=[](s_dragonState&) {
        return lagiRequestNativeVdp1Retention();
    };
    services.takeFrameRetention=&lagiTakeNativeVdp1Retention;
    services.cancelFrameRetention=&lagiCancelNativeVdp1Retention;
}
