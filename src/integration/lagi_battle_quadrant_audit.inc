// Included after the respective shared battle declarations. This is an
// optional read-only audit, not a source of quadrant or target decisions.
#include "lagi/platform.h"
#include "lagi/native_quadrant_observation.h"
#include "lagi/native_weak_marker_visibility.h"

static void lagiAuditRadar(s_battleEngine* engine, const char* event,
    unsigned before, unsigned request, int priorQuadrant)
{
    static unsigned remaining = 768;
    const unsigned status = engine->m1E0_quadrantBitStatus;
    const int q = engine->m22C_dragonCurrentQuadrant;
    if (!remaining || (before == status && priorQuadrant == q)) return;
    --remaining;
    const auto radar = lagi::observeNativeRadar(status, unsigned(q));
    lagi::platform::logging::writef(
        "[NativeQuadrant] event=%s engine=%p overlay=%d sub=%d priorQ=%d q=%d before=%04x status=%04x request=%x safe=%x danger=%x attack=%x radarBit=%x targetBit=%08x angle=%d\n",
        event, static_cast<void*>(engine), int(gBattleManager->m2_currentBattleOverlayId),
        int(engine->m3B0_subBattleId), priorQuadrant, q, before, status, request,
        unsigned(radar.safe), unsigned(radar.danger), unsigned(radar.attack),
        unsigned(radar.quadrantBit), unsigned(lagi::nativeTargetQuadrantBit(unsigned(q))),
        engine->m440_battleDirectionAngle.asS32());
}

// Store only diagnostic values (never dereference a cached pointer).
// The overlay init resets the cache even if the engine allocator reuses
// an address. Record the real live registry after its existing update.
struct LagiTargetObservation {
    const void* target = nullptr;
    unsigned flags = 0;
    int quadrant = -1;
    bool selectable = false;
};
static std::array<LagiTargetObservation, 0x80> lagiTargetObservations{};
static unsigned lagiTargetAuditRemaining = 2048;
static void lagiResetTargetAudit() { lagiTargetObservations.fill({}); }

static void lagiAuditTargetEpoch(s_battleEngine* engine)
{
    if (!lagiTargetAuditRemaining) return;
    const int q = engine->m22C_dragonCurrentQuadrant;
    for (unsigned i = 0; i < engine->m49C_enemies.size(); ++i) {
        auto& slot = engine->m49C_enemies[i];
        auto& last = lagiTargetObservations[i];
        if (slot.m0_isActive == -1 || !slot.m4_targetable) {
            last = {};
            continue;
        }
        const auto* t = slot.m4_targetable;
        const unsigned flags = t->m50_flags;
        // Ignore transient visual/damage bits for deduplication, but log the
        // complete flags when any observed eligibility input changes.
        constexpr unsigned relevant = 0xf0340001u;
        const bool selectable = t->m5A > 0;
        if (last.target == t && last.flags == (flags & relevant)
            && last.quadrant == q && last.selectable == selectable) continue;
        last = {t, flags & relevant, q, selectable};
        if (!lagiTargetAuditRemaining) break;
        --lagiTargetAuditRemaining;
        lagi::platform::logging::writef(
            "[NativeTargetQuadrant] engine=%p overlay=%d sub=%d slot=%u target=%p owner=%p q=%d status=%04x flags=%08x index=%d active=%d eligible=%u selectedWeakGate=%u\n",
            static_cast<void*>(engine), int(gBattleManager->m2_currentBattleOverlayId),
            int(engine->m3B0_subBattleId), i, static_cast<const void*>(t),
            static_cast<const void*>(t->m0), q,
            unsigned(engine->m1E0_quadrantBitStatus), flags, int(t->m5A),
            int(slot.m0_isActive),
            unsigned(lagi::nativeTargetQuadrantEligible(flags, t->m5A, unsigned(q))),
            unsigned(lagi::nativeWeakMarkerVisible(flags, t->m5A, unsigned(q))));
    }
}
