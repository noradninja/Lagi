// Generated into native townCutscene.cpp. The primary E021 stream alone uses
// these hooks; ordinary streamed voice and town paths keep their lifecycle.
namespace {
struct E021FontOwner {
    sStreamingFile* stream{};
    sVdp2StringControl* node{};
    u16* payload{};
};
E021FontOwner e021FontOwner;
bool e021TownCurrent(){
    return gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG"&&
        lagi::e021NativePlayback.tokenForOwner(townDebugTask2).owner;
}
bool e021OwnsStream(sStreamingFile* stream){
    if(!stream||!e021TownCurrent()||!gCutsceneTask)return false;
    auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
    return root&&lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,gCutsceneTask)&&gCutsceneTask->m0==stream;
}
bool e021RecordFont(sStreamingFile* stream,u16* payload,int index){
    if(!e021OwnsStream(stream)||e021FontOwner.stream)return false;
    // Retain the actual node/payload even if publication is inconsistent.
    // A later closure must not claim success by releasing another font.
    e021FontOwner={stream,pVdp2StringControl,payload};
    return pVdp2StringControl&&pVdp2StringControl->m8==payload&&
        pVdp2StringControl->m0_index==static_cast<u32>(index)&&
        index==stream->m28.m20_vdp2StringIndex+1&&
        pVdp2StringControl->pPrevious&&!pVdp2StringControl->pNext&&!(pVdp2StringControl->m15&1);
}
bool e021ReleaseFont(sStreamingFile* stream){
    if(!e021FontOwner.stream)return true;
    if(e021FontOwner.stream!=stream||!pVdp2StringControl||pVdp2StringControl!=e021FontOwner.node||
        pVdp2StringControl->m8!=e021FontOwner.payload||pVdp2StringControl->pNext||
        !pVdp2StringControl->pPrevious||pVdp2StringControl->m0_index!=static_cast<u32>(stream->m28.m20_vdp2StringIndex+1)||
        (pVdp2StringControl->m15&1))return false;
    auto* payload=e021FontOwner.payload;
    unloadFnt();freeHeap(payload);e021FontOwner={};return true;
}
bool e021StreamRetirementReady(){
    return !e021FontOwner.stream&&!lagi::e021NativePlayback.hasAttachedStream();
}
bool e021StopOwnedStream(sStreamingFile* stream){
    if(!e021OwnsStream(stream))return false;
    // No parsed metadata access here: state2 or failed Init may not have any
    // header, and the command ring may already have been retired. Preserve
    // the actual observed clock, rather than manufacture the final frame.
    lagiStopCutscenePCM(stream);
    if(stream->m28.m1C){clearVdp2TextArea();stream->m28.m1C=0;}
    if(!e021ReleaseFont(stream))lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.tokenForOwner(townDebugTask2));
    lagi::e021NativePlayback.beforeStop(stream);
    auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
    for(auto& entity:stream->mC8_cutsceneEntities){
        if(entity.m0_compressionType==1&&root)
            if(auto* task=lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,entity.m4_pOwner))task->markFinished();
        entity={};
    }
    if(stream->m198.m0_gfsHandle.fHandle){
        GFS_Close(stream->m198.m0_gfsHandle);stream->m198.m0_gfsHandle={};
    }
    stream->m198.m8_readIsPending=0;stream->m28.m50=0;stream->m28.m0=5;
    return true;
}
}
// Called by the live town owner BEFORE recursively retiring children. A
// foreign stream or unresolved font blocks cleanup instead of guessing.
bool lagiQuiesceE021Cutscene(s_workArea* parent){
    if(!e021TownCurrent()||parent!=townDebugTask2)return false;
    auto* root=lagi::tasks::find_linked_work_area_task(parent);
    if(!root)return false;
    if(gCutsceneTask){
        if(!lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,gCutsceneTask))return false;
        if(gCutsceneTask->m0&&!e021StopOwnedStream(gCutsceneTask->m0))return false;
    }
    return e021StreamRetirementReady();
}
