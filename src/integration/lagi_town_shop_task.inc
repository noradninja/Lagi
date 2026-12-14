// Included after the shared presentation/drawing services in townScript.cpp.
#include "lagi/native_shop_owner.h"
#include "commonOverlay.h"
#include "lagi/platform.h"

namespace lagi::shop {
struct ShopTask;
static ShopTask* activeShop=nullptr;
static OwnerContext context(){return {townDebugTask2,currentResTask,townVar0,gCurrentTownOverlay};}
static auto lookup=[](const void* area){return lagi::tasks::find_linked_work_area_task(area);};
static bool live(const void* area){auto* t=lookup(area);return t&&!t->isFinished()&&!t->isDeleting();}
struct ShopTask : s_workAreaTemplate<ShopTask> {
    OwnerContext opened{};
    ScriptLease<s_task> lease;
    Session session;
    Presentation presentation;
    TextPublisher text;
    CursorBindings cursors;
    Indicators indicators{};
    bool pal=false,admitted=false;
    static const TypedTaskDefinition* getTypedTaskDefinition(){
        static const TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};
        return &definition;
    }
    bool valid()const{return admitted&&activeShop==this&&lease.valid(context(),lookup);}
    bool sameTown()const{
        const auto now=context();
        return now.root==opened.root&&now.overlay==opened.overlay&&now.script==opened.script&&
            now.subscene==opened.subscene&&live(opened.root)&&live(opened.script)&&live(opened.subscene);
    }
    void release(){
        // Restore video BEFORE releasing the script's scheduler pause.
        cursors.retire();
        const bool restore=sameTown();
        presentation.retire(restore);
        if(admitted&&restore)session.retire(mainGameState);
        lease.release(context(),lookup);
        if(activeShop==this)activeShop=nullptr;
        admitted=false;
    }
    static void Update(ShopTask* self){
        if(!self->valid()){self->getTask()->markFinished();return;}
        const auto& input=graphicEngineStatus.m4514.m0_inputDevices[0].m0_current;
        const auto sound=self->session.update(mainGameState,{input.m8_newButtonDown,input.mC_newButtonDown2});
        if(sound>=0)playSystemSoundEffect(sound);
        if(self->session.navigation.stage==Stage::Retired)self->getTask()->markFinished();
    }
    static void Draw(ShopTask* self){
        // Lagi's scheduler calls Draw even if Update just marked finished.
        if(self->getTask()->isFinished()||!self->valid())return;
        const auto plan=snapshot(self->session,mainGameState);
        if(!self->text.publish(self->presentation,plan)){
            self->getTask()->markFinished();return;
        }
        self->cursors.select(plan);
        draw_indicators(self->indicators,self->session.navigation,self->pal);
    }
    static void Delete(ShopTask* self){
        const bool wasAdmitted=self->admitted;
        self->release();
        if(wasAdmitted)lagi::platform::logging::writef("[TownShop] retired\n");
    }
};
} // namespace lagi::shop

// Only the confirmed Caravan callback is registered. The task body itself
// is shared and derives all data from the caller's original overlay.
s32 lagiOpenNativeTownShop(s32 descriptor,s32 mode){
    using namespace lagi::shop;
    auto reject=[](const char* reason){
        lagi::platform::logging::writef("[TownShop] rejected reason=%s\n",reason);return 0;
    };
    if(activeShop&&lookup(activeShop))return reject("already-active");
    activeShop=nullptr;
    const auto owner=context();
    if(!live(owner.root)||!live(owner.script)||!live(owner.subscene)||!owner.overlay||
       !gCommonFile||graphicEngineStatus.m40AC.m0_menuId||
       (lookup(currentResTask)&&lookup(currentResTask)->isPaused()))
        return reject("owner-or-menu");
    auto* file=gCurrentTownOverlay;
    if(file->m_name!="TWN_CARA.PRG"||mode<0||mode>1)return reject("overlay-or-mode");
    constexpr u32 entry=0x06077C80;
    OverlayView overlay{file->m_base,file->m_data,file->m_dataSize};
    OverlayView common{gCommonFile->m_base,gCommonFile->m_data,gCommonFile->m_dataSize};
    auto ov=[&](u32 a,unsigned n){return overlay.contains(a,n);};
    auto cv=[&](u32 a,unsigned n){return common.contains(a,n);};
    Session staged;
    Indicators indicators;
    if(!staged.load(static_cast<u32>(descriptor),static_cast<unsigned>(mode),
         [&](u32 a){return overlay.u16(a);},[&](u32 a){return overlay.u32(a);},ov,
         [&](u32 a){return common.u16(a);},[&](u32 a){return common.u32(a);},cv)||
       !read_indicators(overlay,entry,indicators))return reject("catalog");
    // Native creator appends a sibling of the interpreter, never a child
    // of the paused script. Scheduler disposal follows child Delete.
    auto* self=createSiblingTask<ShopTask>(currentResTask);
    lagi::tasks::register_work_area_disposer(self,[](void* p){delete static_cast<ShopTask*>(p);});
    self->opened=owner;self->session=std::move(staged);self->indicators=indicators;
    self->pal=vdp2Controls.m4_pendingVdp2Regs&&(vdp2Controls.m4_pendingVdp2Regs->m4_TVSTAT&1);
    if(!self->presentation.prepare(overlay,entry)||!self->presentation.acquire()||
       !self->cursors.attach(self,self->presentation.descriptor(),self->pal)||
       !self->lease.acquire(owner,lookup)){
        self->release();self->getTask()->markFinished();return reject("presentation-or-lease");
    }
    self->admitted=true;activeShop=self;
    lagi::platform::logging::writef("[TownShop] opened descriptor=%08X mode=%d items=%u guns=%u\n",
        unsigned(descriptor),int(mode),unsigned(self->session.buy.items.size()),unsigned(self->session.buy.gunParts.size()));
    return 0;
}

static bool lagiShopOwnsScriptPause(){
    auto* shop=lagi::shop::activeShop;
    return shop&&lagi::shop::live(shop)&&shop->valid();
}
