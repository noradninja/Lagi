// E021060582B2/060581FC/060582A2. Resource-copy child of the scene's
// slot2 NPC file owner. The future dispatcher must admit that owner first.
#include "lagi/e021_effect_sprite.h"
#include "lagi/e021_native_playback.h"
#include "kernel/graphicalObject.h"
#include "kernel/vdp1Allocator.h"
namespace {
constexpr std::size_t e021EffectTextureBytes=51616;
npcFileDeleter* e021EffectResourceOwner(){
    if(dramAllocatorEnd.size()<4||dramAllocatorEnd[2].mFileName!="EVT021MP.MCB"||
       dramAllocatorEnd[3].mFileName!="EVT021MP.CGB"||dramAllocatorEnd[3].m4_fileSize!=e021EffectTextureBytes)return nullptr;
    auto* owner=dramAllocatorEnd[2].mC_fileBundle;
    if(!e021Linked(owner)||owner->m8>=0||owner->mA>=0||!owner->m0_fileBundle||!owner->m4_vd1Allocation||
       unsigned(owner->m4_vd1Allocation->m6_size)*8u<e021EffectTextureBytes)return nullptr;
    return owner;
}
struct E021SpriteTask final:s_workAreaTemplateWithCopy<E021SpriteTask>{
    sTownOverlay* overlay{};
    npcFileDeleter* owner{};
    sCutsceneTask* stream{};
    lagi::E021SceneToken token{};
    lagi::E021SpritePlan plan;
    lagi::E021SpriteClock clock;
    static bool live(E021SpriteTask* self){
        if(e021SceneLive(self->owner,self->overlay)&&e021EffectResourceOwner()==self->owner&&
           self->m0_fileBundle==self->owner->m0_fileBundle&&self->m4_vd1Allocation==self->owner->m4_vd1Allocation&&
           (!gCutsceneTask||gCutsceneTask==self->stream))return true;
        lagi::e021NativePlayback.reportUnexpectedChildLoss(self->token);
        self->getTask()->markFinished();return false;
    }
    static void Update(E021SpriteTask* self){
        if(!live(self))return;
        bool done=!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0;
        if(!self->clock.update(self->plan,done,done?0:townGetCutsceneHalfPosition())){
            lagi::e021NativePlayback.reportChildFault(self->token);self->getTask()->markFinished();return;
        }
        if(self->clock.finished)self->getTask()->markFinished();
    }
    static void Draw(E021SpriteTask* self){
        if(self->getTask()->isFinished()||!live(self)||!self->clock.phase)return;
        const auto& f=self->plan.frames[self->clock.index];
        sVec3_FP world,view;for(unsigned i=0;i<3;++i)world[i]=self->plan.position[i];
        transformAndAddVecByCurrentMatrix(&world,&view);
        const auto& c=graphicEngineStatus.m405C;const auto z=view[2].asS32();
        if(z<=c.m10_nearClipDistance.asS32()||z>=c.m14_farClipDistance.asS32())return;
        const auto invZ=FP_Div(0x10000,view[2]);
        const auto add=[](s32 a,s32 b){return lagi::e021EffectS32(u32(a)+u32(b));};
        const auto x=MTH_Mul_5_6(c.m18_widthScale,fixedPoint(add(view[0].asS32(),f.geometry[2])),invZ).asS32();
        const auto y=MTH_Mul_5_6(c.m1C_heightScale,fixedPoint(add(view[1].asS32(),f.geometry[3])),invZ).asS32();
        const auto w=MTH_Mul_5_6(c.m18_widthScale,fixedPoint(f.geometry[0]),invZ).asS32();
        const auto h=MTH_Mul_5_6(c.m1C_heightScale,fixedPoint(f.geometry[1]),invZ).asS32();
        std::array<s32,4> xy{x,y,add(x,w),lagi::e021EffectS32(u32(y)-u32(h))};
        if(!lagi::e021ClipSprite(xy,{c.mC,c.mE,c.mA,c.m8,c.m4,c.m6,c.m2,c.m0}))return;
        auto& ctx=graphicEngineStatus.m14_vdp1Context[0];
        if(ctx.mC>=1018||ctx.m1C>=1024||ctx.m0_currentVdp1WriteEA==mainContextVdp1[0].end()||
           !ctx.m20_pCurrentVdp1Packet||ctx.m20_pCurrentVdp1Packet>=ctx.m24_vdp1Packets+1024)return;
        const unsigned base=self->m4_vd1Allocation->m4_vdp1Memory;
        if(base+f.src>0xffff||(((f.pmod&0x38)==8)&&base+f.color>0xffff))return;
        auto& cmd=*ctx.m0_currentVdp1WriteEA;cmd={};
        cmd.m0_CMDCTRL=f.ctrl;cmd.m4_CMDPMOD=f.pmod|0x400;
        cmd.m6_CMDCOLR=(f.pmod&0x38)==8?base+f.color:f.color;
        cmd.m8_CMDSRCA=base+f.src;cmd.mA_CMDSIZE=f.size;
        cmd.mC_CMDXA=static_cast<s16>(xy[0]);cmd.mE_CMDYA=static_cast<s16>(-std::int64_t(xy[1]));
        cmd.m14_CMDXC=static_cast<s16>(xy[2]);cmd.m16_CMDYC=static_cast<s16>(-std::int64_t(xy[3]));
        ctx.m20_pCurrentVdp1Packet->m4_bucketTypes=lagi::e021SpriteBucket(z,c.m38_oneOverFarClip.asS32());
        ctx.m20_pCurrentVdp1Packet->m6_vdp1EA=&cmd;
        // This is a projected scene sprite, not foreground town UI. Preserve
        // its real view Z just like the shared field/battle particle emitter.
        const float sceneZ=static_cast<float>(z)/65536.0f;
        const float viewZ[4]={sceneZ,sceneZ,sceneZ,sceneZ};
        lagiRecordVdp1WorldDepth(&cmd,viewZ);
        ++ctx.m20_pCurrentVdp1Packet;++ctx.m0_currentVdp1WriteEA;++ctx.m1C;++ctx.mC;
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,&Draw,nullptr};return &def;}
};
}
s_workArea* lagiCreateE021SpriteEffect(sTownOverlay* overlay,u32 address){
    auto* owner=e021EffectResourceOwner();
    if(!e021SceneLive(owner,overlay)||!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0)return nullptr;
    lagi::E021SpritePlan plan;
    if(!lagi::decodeE021Sprite(lagi::E021Bytes{overlay->m_data,overlay->m_dataSize,overlay->m_base},address,e021EffectTextureBytes,plan))return nullptr;
    lagi::E021SpriteClock clock;if(!clock.start(townGetCutsceneHalfPosition(),plan.repeat))return nullptr;
    auto* task=createSubTaskWithCopy<E021SpriteTask>(owner);
    if(!task)return nullptr;
    task->token=lagi::e021NativePlayback.captureForChild();
    task->owner=owner;task->overlay=overlay;task->stream=gCutsceneTask;task->plan=std::move(plan);task->clock=clock;
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<E021SpriteTask*>(area);});
    return task;
}
