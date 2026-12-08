cmake_minimum_required(VERSION 3.20)
function(lagi_e021_hook input anchor replacement count output_var)
  set(rest "${input}")
  string(LENGTH "${anchor}" length)
  set(found 0)
  while(TRUE)
    string(FIND "${rest}" "${anchor}" offset)
    if(offset LESS 0)
      break()
    endif()
    math(EXPR found "${found}+1")
    math(EXPR next "${offset}+${length}")
    string(SUBSTRING "${rest}" ${next} -1 rest)
  endwhile()
  if(NOT found EQUAL count)
    message(FATAL_ERROR "hook changed: ${anchor} (found ${found}, expected ${count})")
  endif()
  string(REPLACE "${anchor}" "${replacement}" result "${input}")
  set(${output_var} "${result}" PARENT_SCOPE)
endfunction()
set(source [=[
#include "lagi/lagi_azel_upstream_prelude.h"
    static void Delete(sCutsceneCommandDefaultTask* pThis)
    {
        lagiForgetE021StreamActor(pThis);
        if(pThis->m0)lagi::retireE021DecodedBundle(pThis->m0,false);
    }
s32 cutsceneCommandDefault(sStreamingFile* psParm1)
{
    u8* local_r13_28 = (psParm1->m28).m34_pBufferRead;
    const bool e021 = gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG";
    const u32 packetBytes = READ_BE_U32(local_r13_28), split = READ_BE_U32(local_r13_28+8);
    if(e021){
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
        auto* resource=root?lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,currentResTask):nullptr;
        if(!e021OwnsStream(psParm1)||!resource||resource->isFinished()||!lagi::e021ActorPacket(entity,packetBytes,split,
            READ_BE_U16(local_r13_28+12),READ_BE_U16(local_r13_28+14))||
            psParm1->mC8_cutsceneEntities[entity].m0_compressionType||
            psParm1->mC8_cutsceneEntities[entity].m4_pOwner||
            psParm1->mC8_cutsceneEntities[entity].m8_p3dModel||
            !lagi::e021CanAllocateTexture(vdp1AllocatorHead,packetBytes-split))return -1;
    }
    sCutsceneCommandDefaultTask* piVar2 = createSubTask<sCutsceneCommandDefaultTask>(currentResTask);
    if(e021){
        if(!piVar2)return -1;
        piVar2->m0=nullptr;piVar2->m4=nullptr;
        lagi::tasks::register_work_area_disposer(piVar2,[](void* area){
            auto* actor=static_cast<sCutsceneCommandDefaultTask*>(area);
            actor->~sCutsceneCommandDefaultTask();s_workArea::operator delete(actor);
        });
    }else setupCutsceneDragonSub0(psParm1, READ_BE_U32(local_r13_28 + 4) + -0x10, 1, piVar2, &piVar2->m8);
    auto reject=[&](){piVar2->getTask()->markFinished();return -1;};
    u32 iVar6 = READ_BE_U32(local_r13_28 + 8) + -0x10;
    u32 iVar5 = e021 ? packetBytes - split : READ_BE_U32(local_r13_28) - iVar6;
    if(e021){
        auto* raw=dramAllocate(iVar6);
        if(!raw)return reject();
        piVar2->m0=new(std::nothrow) s_fileBundle(raw);
        if(!piVar2->m0){dramFree(raw);return reject();}
        if(!lagi::registerE021DecodedBundle(piVar2->m0,false))return reject();
        piVar2->m4=vdp1Allocate(iVar5);
        if(!piVar2->m4)return reject();
    }else cutsceneCommandDefaultSub0(piVar2, iVar6, iVar5);
    if(e021){
        unsigned bones=0;
        if(!lagi::e021EpkModel({piVar2->m0->getRawBuffer(),iVar6,0},modelIndex,
            READ_BE_U16(local_r13_28+14),iVar5,bones)||!bones)return reject();
    }
    sModelHierarchy* pHierarchy = piVar2->m0->getModelHierarchy(modelIndex);
    if(e021&&!pHierarchy)return reject();
    sStaticPoseData* pStaticPose = piVar2->m0->getStaticPose(READ_BE_U16(local_r13_28 + 0xe), pHierarchy->countNumberOfBones());
    if(e021&&!pStaticPose)return reject();
    const bool initialized=init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0);
    if(e021){
        if(!initialized||!piVar2->m8.m18_drawFunction)return reject();
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        setupCutsceneDragonSub0(psParm1,entity,1,piVar2,&piVar2->m8);
        if(entity<2&&!lagiPublishE021StreamActor(psParm1,entity,piVar2,&piVar2->m8,
                piVar2->m0->getRawBuffer(),iVar6,iVar5,piVar2->m4->m4_vdp1Memory)){
            psParm1->mC8_cutsceneEntities[entity]={};return reject();
        }
    }
    return 0;
}
s32 cutsceneCommand0(sStreamingFile* param_1)
{
}
        const bool e021=e021OwnsStream(psParm1);
            if(e021){lagi::e021NativePlayback.error(psParm1);psParm1->m28.m0=-1;return;}
        int opcode = READ_BE_U32((psParm1->m28).m34_pBufferRead + 4);
                if(e021OwnsStream(psParm1))psParm1->m28.m0=-1;
    const u32 frameRate =
void stopPCMStreaming(sStreamingFile* pStreamingFile)
{
    if(!pStreamingFile)return;
        stopPCMStreaming(psParm1);
        return;
s32 cutsceneCommand2(sStreamingFile* psParm1)
{
    if(npcData0.mF0!=0)lagi::e021NativePlayback.skip(pThis->m0);
        if(!e021TownCurrent()||e021StreamRetirementReady())pThis->getTask()->markFinished();
s32 townDeleteCutscene()
{
]=])
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/native_e022_frame_decode.cmake")
lagi_adapt_e022_frame_decode("${source}" result)
foreach(needle "const bool checked=e021||e022" "if(e021&&entity<2" "e022Actors.publish" "e022Actors.forget" "e022DecodeNativeFrame(param_1)" "e022ClockMayAdvance" "checkE022Header" "validateE022Outer")
  string(FIND "${result}" "${needle}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "missing ${needle}")
  endif()
endforeach()
message(STATUS "E022 generated native frame/actor transformation anchors: PASS")
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/native_e022_stream_hooks.cmake")
lagi_adapt_e022_stream_hooks("${result}" hooked)
foreach(needle "lagiE022StopOwnedStream(pStreamingFile)" "lagiE022StreamNaturalEnd(psParm1)" "lagiE022RecordFont(psParm1,payload,index)" "lagiE022DragonCanDecode(s,384)" "retain task for authored close")
  string(FIND "${hooked}" "${needle}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "missing ${needle}")
  endif()
endforeach()
message(STATUS "E022 stream lifecycle transformation anchors: PASS")
