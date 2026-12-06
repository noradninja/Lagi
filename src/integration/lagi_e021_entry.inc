#include "lagi/native_e021_entry.h"
#include "lagi/e021_native_playback.h"
#include "lagi/e021_town_grid.h"
namespace {
bool e021DramTableMatches(){
    if(dramAllocatorEnd.size()!=lagi::e021DramNames.size())return false;
    for(unsigned i=0;i<dramAllocatorEnd.size();++i){
        const auto& file=dramAllocatorEnd[i];
        if(file.mFileName!=lagi::e021DramNames[i]||file.m4_fileSize!=static_cast<s32>(lagi::e021DramSizes[i])||
           file.m8_refcount||file.mC_fileBundle)return false;
    }
    return true;
}
}
bool lagiAssembleE021TownEntry(townDebugTask2Function* parent,unsigned arg,lagi::E021TownEntry& state){
    using Stage=lagi::E021EntryStage;
    if(!parent||parent!=townDebugTask2||!e021Linked(parent)||state.token.owner||state.attempted||
       lagi::e021NativePlayback.phase()!=lagi::E021ScenePhase::idle||e021Linked(currentResTask)||
       e021Linked(twnMainLogicTask)||e021Linked(cameraTaskPtr))return false;
    auto* overlay=lagiPrepareE021TownOverlay();
    if(!overlay||overlay->m_name!="TWN_E021.PRG"||overlay->mTownSetups.size()!=1)return false;
    const auto token=lagi::e021NativePlayback.begin(parent);
    if(!token.owner)return false;
    state.token=token;state.overlay=overlay;state.previousOverlay=gCurrentTownOverlay;
    state.previousDram=dramAllocatorHead;state.previousVdp1=vdp1AllocatorHead;
    gCurrentTownOverlay=overlay;
    // Record attempted before calling each legacy service: a failed return
    // may already have allocated a child or installed an allocator root.
    auto run=[&](Stage stage,auto operation){
        const auto bit=lagi::e021EntryBit(stage);state.attempted|=bit;
        if(!operation()){
            lagi::e021NativePlayback.fail(token);return false;
        }
        state.completed|=bit;return true;
    };
    if(!run(Stage::Audio,[&]{return lagiPrepareE021StartupAudio(parent,overlay);}))return false;
    if(!run(Stage::Clip,[&]{
        auto& clip=graphicEngineStatus.m405C;
        clip.m10_nearClipDistance=0x800;
        clip.m30_oneOverNearClip=FP_Div(0x10000,clip.m10_nearClipDistance);
        clip.m14_farClipDistance=0x400000;
        clip.m38_oneOverFarClip=FP_Div(0x8000,clip.m14_farClipDistance);
        clip.m34_oneOverFarClip256=clip.m38_oneOverFarClip<<8;
        return true;
    }))return false;
    if(!run(Stage::Dram,[&]{
        const char* names[lagi::e021DramNames.size()+1]{};
        for(unsigned i=0;i<lagi::e021DramNames.size();++i)names[i]=lagi::e021DramNames[i];
        initDramAllocator(parent,townBuffer,sizeof(townBuffer),names);
        state.dram=dramAllocatorHead;
        return state.dram&&state.dram!=state.previousDram&&e021DramTableMatches();
    }))return false;
    if(!run(Stage::Vdp1,[&]{
        initVdp1Ram(parent,0x25C18800,0x63800);
        state.vdp1=vdp1AllocatorHead;
        return state.vdp1&&state.vdp1!=state.previousVdp1;
    }))return false;
    if(!run(Stage::Register,[&]{
        registerNpcs(overlay->mTownSetups,overlay->getSaturnPtr(0x06054174),arg);return true;
    }))return false;
    if(!run(Stage::Script,[&]{startScriptTask(parent);state.script=currentResTask;return e021Linked(state.script);}))return false;
    if(!run(Stage::Background,[&]{state.background=lagiCreateE021Background(parent,overlay);return e021Linked(state.background);}))return false;
    if(!run(Stage::MainLogic,[&]{state.mainLogic=startMainLogic(parent);return e021Linked(state.mainLogic)&&state.mainLogic==twnMainLogicTask;}))return false;
    if(!run(Stage::Projection,[&]{initVDP1Projection(0x01C71C71,0);return true;}))return false;
    if(!run(Stage::Camera,[&]{state.camera=lagiCreateE021Camera(parent,overlay);return e021Linked(state.camera)&&state.camera==cameraTaskPtr;}))return false;
    return run(Stage::Slot4,[&]{
        if(!e021DramTableMatches())return false;
        state.slot4=allocateNPC(parent,4);
        const auto& file=dramAllocatorEnd[4];
        return e021Linked(state.slot4)&&file.mC_fileBundle==state.slot4&&file.m8_refcount==1&&
            state.slot4->m0_fileBundle&&state.slot4->m0_fileBundle->getRawBuffer()&&!state.slot4->m4_vd1Allocation;
    });
}
