// 0605796E creates a palette child under the current town grid owner (06052654).
#include "lagi/e021_palette_sequence.h"
#include "lagi/e021_native_playback.h"
namespace {
struct E021PaletteTask final:s_workAreaTemplate<E021PaletteTask>{
    sTownOverlay* overlay{};
    s_workArea* owner{};
    lagi::E021SceneToken token{};
    lagi::E021PaletteSequence plan;
    lagi::E021PaletteSequenceState state;
    static void Draw(E021PaletteTask* self){
        if(self->getTask()->isFinished())return;
        if(!e021SceneLive(self->owner,self->overlay)||townVar0!=self->owner){
            lagi::e021NativePlayback.reportUnexpectedChildLoss(self->token);self->getTask()->markFinished();return;
        }
        // A retired stream must not be dereferenced by the shared query.
        const bool done=!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0;
        if(!self->state.update(self->plan,done,done?0:townGetCutsceneHalfPosition(),[&](u32 src,u32 dst,u32 size){
            asyncDmaCopy(self->overlay->getSaturnPtr(src),getVdp2Cram(dst),size,0);
        })){
            lagi::e021NativePlayback.reportChildFault(self->token);
            lagi::platform::logging::writef("[E021] palette sequence clock rejected\n");self->getTask()->markFinished();return;
        }
        if(self->state.finished)self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,nullptr,&Draw,nullptr};return &def;}
};
s32 e021StartPaletteSequence(s32 address){
    auto* overlay=gCurrentTownOverlay;
    if(!e021SceneLive(townVar0,overlay)||!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0){
        lagi::e021NativePlayback.reportUnexpectedChildLoss(lagi::e021NativePlayback.captureForChild());return 0;
    }
    lagi::E021PaletteSequence plan;
    if(!lagi::decodeE021PaletteSequence({overlay->m_data,overlay->m_dataSize,overlay->m_base},static_cast<u32>(address),plan))return -1;
    lagi::E021PaletteSequenceState state;
    if(!state.start(townGetCutsceneHalfPosition()))return -1;
    auto* task=createSubTask<E021PaletteTask>(townVar0);
    if(!task)return -1;
    task->token=lagi::e021NativePlayback.captureForChild();
    task->overlay=overlay;task->owner=townVar0;task->plan=std::move(plan);task->state=state;
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<E021PaletteTask*>(area);});
    return 0; // original returns task pointer; authored caller ignores it
}
}
void lagiBindE021PaletteScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_oneArg[0x0605796e]={&e021StartPaletteSequence,"E021 palette sequence"};
}
