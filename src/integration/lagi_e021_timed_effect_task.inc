// Original 060581DC allocates the scheduler under currentResTask (06052650).
// The actual effect children are instead owned by resource slot2.
#include "lagi/e021_timed_effects.h"
#include "lagi/e021_native_playback.h"
namespace {
struct E021TimedEffectTask;
E021TimedEffectTask* e021TimedEffects{};
struct E021TimedEffectTask final:s_workAreaTemplate<E021TimedEffectTask>{
    sTownOverlay* overlay{};s_workArea* owner{};npcFileDeleter* resource{};sCutsceneTask* stream{};
    lagi::E021SceneToken token{};
    std::vector<lagi::E021TimedEffect> rows;lagi::E021TimedEffectCursor cursor;bool faulted{},clockStarted{};
    static void Update(E021TimedEffectTask* self){
        if(!e021SceneLive(self->owner,self->overlay)||currentResTask!=self->owner||
           e021EffectResourceOwner()!=self->resource||(gCutsceneTask&&gCutsceneTask!=self->stream)){
            lagi::e021NativePlayback.reportUnexpectedChildLoss(self->token);
            self->getTask()->markFinished();return;
        }
        const bool done=!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0;
        if(done){
            if(self->cursor.index!=self->rows.size())lagi::e021NativePlayback.reportChildFault(self->token);
            self->getTask()->markFinished();return;
        }
        if(self->faulted)return; // retain failed receipt; never advance or replay children
        // State2 reads the header, state3 primes the command ring. The legacy
        // query returns a large sentinel (or zero before metadata is present).
        // Neither is elapsed playback. Wait for the actual state4 transition.
        const auto* stream=self->stream->m0;
        const auto state=stream?stream->m28.m0:-1;
        if(!self->clockStarted&&(state==2||state==3))return;
        if(state!=4||!stream->m194||!self->cursor.update(self->rows,false,townGetCutsceneHalfPosition(),[&](const auto& row){
            if(row.factory==0x060582b2)return lagiCreateE021SpriteEffect(self->overlay,row.descriptor)!=nullptr;
            if(row.factory==0x060583fa)return lagiCreateE021ModelEffect(self->overlay,row.descriptor)!=nullptr;
            return false;
        })){
            self->faulted=true;
            lagi::e021NativePlayback.reportChildFault(self->token);
            lagi::platform::logging::writef("[E021] timed effect dispatch rejected at row %u\n",unsigned(self->cursor.index));
            return;
        }
        self->clockStarted=true;
        if(self->cursor.finished)self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,nullptr,nullptr};return &def;}
};
s32 e021StartTimedEffects(s32 address){
    auto* overlay=gCurrentTownOverlay;auto* resource=e021EffectResourceOwner();
    if(e021TimedEffects||!e021SceneLive(currentResTask,overlay)||!resource||!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0||dramAllocatorEnd[2].m4_fileSize!=5824)return -1;
    const lagi::E021Bytes prg{overlay->m_data,overlay->m_dataSize,overlay->m_base};
    std::vector<lagi::E021TimedEffect> rows;
    if(!lagi::decodeE021TimedEffects(prg,address,rows))return -1;
    const auto* raw=resource->m0_fileBundle->getRawBuffer();if(!raw)return -1;
    const std::vector<u8> mcb(raw,raw+5824);
    // Admission validates all child descriptors before a single timed effect
    // is scheduled. Each native child still validates its live resource owner.
    for(const auto& row:rows){
        if(row.factory==0x060582b2){lagi::E021SpritePlan p;if(!lagi::decodeE021Sprite(prg,row.descriptor,e021EffectTextureBytes,p))return -1;}
        else{lagi::E021ModelEffectPlan p;if(!lagi::decodeE021ModelEffect(prg,row.descriptor,p)||!lagi::preflightE021EffectModel(mcb,e021EffectTextureBytes,p))return -1;}
    }
    auto* task=createSubTask<E021TimedEffectTask>(currentResTask);
    if(!task)return -1;
    task->token=lagi::e021NativePlayback.captureForChild();
    task->overlay=overlay;task->owner=currentResTask;task->resource=resource;task->stream=gCutsceneTask;task->rows=std::move(rows);
    e021TimedEffects=task;
    lagi::tasks::register_work_area_disposer(task,[](void* area){auto* t=static_cast<E021TimedEffectTask*>(area);if(e021TimedEffects==t)e021TimedEffects=nullptr;delete t;});
    return 0;
}
}
void lagiBindE021TimedEffectScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_oneArg[0x060581dc]={&e021StartTimedEffects,"E021 timed effects"};
}
