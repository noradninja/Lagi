#pragma once
#include <cstdint>
#include "lagi/native_boss_growth_model.h"
struct s_workArea;
struct sBattleOverlayTask;
struct s_dragonState;

// Remaining authored services are REQUIRED, not optional no-ops. The
// result dispatcher must not call the factory until every service is real.
// Callbacks run synchronously on the battle scheduler thread.
struct LagiBossGrowthServices {
    bool (*prepareCamera)(sBattleOverlayTask&){}; // retire previous result camera if needed
    bool (*beginEngineGrowth)(sBattleOverlayTask&){}; // 0606BA44, after camera start
    // Original graphics+5 request is a presentation service, not a CRAM write.
    std::uint64_t (*requestFrameRetention)(s_dragonState&){};
    bool (*takeFrameRetention)(std::uint64_t){};
    void (*cancelFrameRetention)(std::uint64_t){};
    bool (*triggerDragonEffect)(sBattleOverlayTask&){};
    // Return the newly linked, live direct child owned by the growth task.
    // Its subtree may borrow the current model until the scheduler unlinks it.
    s_workArea* (*beginGrowthEffect)(s_workArea*){};
    bool (*clearDragonChangeFlag)(sBattleOverlayTask&){};
    // Preflight replacement before releasing the old model context. On
    // success install the new linked gDragonState and consume model (null).
    bool (*commitDragon)(sBattleOverlayTask&,unsigned,const lagi::BossGrowthResources&,LagiBossGrowthModelContext*&){};
    bool (*specialResultFollowup)(s_workArea*,sBattleOverlayTask&){};
    bool (*restoreCamera)(sBattleOverlayTask&){}; // original frame346 handoff
    // Must not publish completion or start a new result task on failure.
    // ownsCamera permits restoring only the growth camera, not a successor.
    void (*containFault)(sBattleOverlayTask&,bool ownsCamera){};
    bool complete() const {
        return prepareCamera && beginEngineGrowth && requestFrameRetention &&
            takeFrameRetention && cancelFrameRetention && triggerDragonEffect &&
            beginGrowthEffect && clearDragonChangeFlag && commitDragon && specialResultFollowup &&
            restoreCamera && containFault;
    }
};
// Creates a SIBLING of the result task, which retires on its next update.
// Initially scoped to Gigralyph 11/0 and transition-capable dragon levels.
// No live callers until remaining services and dispatcher are integrated.
s_workArea* lagiCreateBossGrowthParent(s_workArea* resultTask,const LagiBossGrowthServices& services);

// Install the scoped request/receipt service; no live dispatcher activation.
void lagiBindBossGrowthFrameServices(LagiBossGrowthServices& services);

// Install the original visual emitter and native line-particle service.
void lagiBindBossGrowthEffectServices(LagiBossGrowthServices& services);

// Install the checked canonical model/texture/stat replacement service.
void lagiBindBossGrowthReplacementServices(LagiBossGrowthServices& services);

// Install the authored frame340 VDP2 message and berserk item display.
void lagiBindBossGrowthFollowupServices(LagiBossGrowthServices& services);
