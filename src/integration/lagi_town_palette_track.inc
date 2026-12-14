// Shared town palette track. Included in generated townCutscene.cpp so
// the existing native EPK clock, task owner and VDP2 DMA service are used.
#include "lagi/native_palette_track.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_town_palette_track.h"

struct s_lagiTownPaletteTrack : public s_workAreaTemplate<s_lagiTownPaletteTrack> {
    static const TypedTaskDefinition* getTypedTaskDefinition() {
        static const TypedTaskDefinition definition={nullptr,nullptr,&Draw,nullptr};
        return &definition;
    }
    sSaturnMemoryFile* file=nullptr;
    p_workArea owner=nullptr;
    lagi::NativePaletteTrack track;
    lagi::NativePaletteCursor cursor;
    lagi::NativePaletteClock clock;
    bool cutsceneClock=false;
    static void Draw(s_lagiTownPaletteTrack* pThis) {
        // A subscene can change without changing the overlay file.
        auto* parent=pThis->owner && pThis->owner==townVar0
            ? lagi::tasks::find_linked_work_area_task(pThis->owner):nullptr;
        if(pThis->file!=gCurrentTownOverlay || !parent || parent->isFinished() || parent->isDeleting()) {
            pThis->getTask()->markFinished();
            return;
        }
        std::uint32_t ticks=1;
        if(pThis->cutsceneClock) {
            const bool done=townIsCutsceneDone()!=0;
            ticks=pThis->clock.ticks(done,done?0:townGetCutsceneHalfPosition());
        }
        if(pThis->cursor.advance(ticks,pThis->track,[&](std::uint32_t source,std::uint32_t offset,std::uint32_t bytes){
            asyncDmaCopy(pThis->file->getSaturnPtr(source),getVdp2Cram(offset),bytes,0);
        }))pThis->getTask()->markFinished();
    }
};

s32 lagiStartTownPaletteTrack(s32 address,bool cutsceneClock) {
    if(cutsceneClock && townIsCutsceneDone()!=0)return 0;
    auto* file=static_cast<sSaturnMemoryFile*>(gCurrentTownOverlay);
    auto* parent=townVar0?lagi::tasks::find_linked_work_area_task(townVar0):nullptr;
    if(!file || !parent || parent->isFinished() || parent->isDeleting())return 0;
    auto valid=[&](std::uint32_t a,std::uint32_t n){
        if(a<file->m_base)return false;
        const auto offset=a-file->m_base;
        return offset<=file->m_dataSize && n<=file->m_dataSize-offset;
    };
    lagi::NativePaletteTrack track;
    if(!lagi::read_native_palette_track(static_cast<std::uint32_t>(address),
        [&](std::uint32_t a){return readSaturnU16(file->getSaturnPtr(a));},
        [&](std::uint32_t a){return readSaturnU32(file->getSaturnPtr(a));},
        [&](std::uint32_t a){return readSaturnU8(file->getSaturnPtr(a));},valid,track))return 0;
    auto* task=createSubTask<s_lagiTownPaletteTrack>(townVar0);
    task->file=file;
    task->owner=townVar0;
    task->track=std::move(track);
    task->cutsceneClock=cutsceneClock;
    if(cutsceneClock)task->clock.start(townGetCutsceneHalfPosition());
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<s_lagiTownPaletteTrack*>(area);});
    return 0;
}
