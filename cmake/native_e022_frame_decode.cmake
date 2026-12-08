# Apply after E021 actor admission/cache and native stream lifecycle transforms.
# Scene dispatch remains held. Every runtime branch is restricted to E022.
function(lagi_adapt_e022_frame_decode input_text output_var)
  set(source "${input_text}")
  set(anchor "s32 cutsceneCommandDefault(sStreamingFile* psParm1)\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[namespace {
bool e022NativeCurrent(){return gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG";}
bool e022NativeOwns(sStreamingFile* s){
    if(!s||!e022NativeCurrent()||!lagi::e021DispatchGate.ownsE022(gModuleManager,townDebugTask2))return false;
    auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
    auto* task=lagi::tasks::find_linked_work_area_task(gCutsceneTask);
    return root&&!root->isFinished()&&task&&!task->isFinished()&&
        lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,gCutsceneTask)==task&&gCutsceneTask->m0==s;
}
}
s32 cutsceneCommandDefault(sStreamingFile* psParm1)
{]=] 1 source)
  set(anchor "    const bool e021 = gCurrentTownOverlay && gCurrentTownOverlay->m_name == \"TWN_E021.PRG\";")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n    const bool e022=e022NativeCurrent();\n    const bool checked=e021||e022;" 1 source)
  set(anchor [=[    if(e021){
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
        auto* resource=root?lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,currentResTask):nullptr;
        if(!e021OwnsStream(psParm1)||!resource||resource->isFinished()||!lagi::e021ActorPacket(entity,packetBytes,split,
            READ_BE_U16(local_r13_28+12),READ_BE_U16(local_r13_28+14))||]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    if(checked){
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
        auto* resource=root?lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,currentResTask):nullptr;
        const auto hierarchy=READ_BE_U16(local_r13_28+12),pose=READ_BE_U16(local_r13_28+14);
        const bool valid=e022?(e022NativeOwns(psParm1)&&lagi::e022Actors.available(psParm1,entity)&&lagi::e022ActorPacket(entity,packetBytes,split,hierarchy,pose)):
            (e021OwnsStream(psParm1)&&lagi::e021ActorPacket(entity,packetBytes,split,hierarchy,pose));
        if(!valid||!resource||resource->isFinished()||]=] 1 source)
  # E022 takes the same bounded allocator path and decoded-bundle service.
  set(anchor "    if(e021){\n        if(!piVar2)return -1;")
  lagi_e021_hook("${source}" "${anchor}" "    if(checked){\n        if(!piVar2)return -1;" 1 source)
  set(anchor "u32 iVar5 = e021 ? packetBytes - split :")
  lagi_e021_hook("${source}" "${anchor}" "u32 iVar5 = checked ? packetBytes - split :" 1 source)
  set(anchor "    if(e021){\n        auto* raw=dramAllocate(iVar6);")
  lagi_e021_hook("${source}" "${anchor}" "    if(checked){\n        auto* raw=dramAllocate(iVar6);" 1 source)
  set(anchor "    if(e021){\n        unsigned bones=0;")
  lagi_e021_hook("${source}" "${anchor}" "    if(checked){\n        unsigned bones=0;" 1 source)
  set(anchor "READ_BE_U16(local_r13_28+14),iVar5,bones)||!bones)return reject();")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n        if(e022&&bones!=lagi::e022ActorShapes[READ_BE_U32(local_r13_28+4)-0x11].bones)return reject();" 1 source)
  lagi_e021_hook("${source}" "    if(e021&&!pHierarchy)return reject();" "    if(checked&&!pHierarchy)return reject();" 1 source)
  lagi_e021_hook("${source}" "    if(e021&&!pStaticPose)return reject();" "    if(checked&&!pStaticPose)return reject();" 1 source)
  set(anchor "    if(e021){\n        if(!initialized||!piVar2->m8.m18_drawFunction)return reject();")
  lagi_e021_hook("${source}" "${anchor}" "    if(checked){\n        if(!initialized||!piVar2->m8.m18_drawFunction)return reject();" 1 source)
  set(anchor "        if(entity<2&&!lagiPublishE021StreamActor(psParm1,entity,piVar2,&piVar2->m8,")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(e022&&!lagi::e022Actors.publish(psParm1,entity,piVar2,&piVar2->m8)){
            psParm1->mC8_cutsceneEntities[entity]={};return reject();
        }
        if(e021&&entity<2&&!lagiPublishE021StreamActor(psParm1,entity,piVar2,&piVar2->m8,]=] 1 source)
  set(anchor "        lagiForgetE021StreamActor(pThis);")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n        lagi::e022Actors.forget(pThis);" 1 source)
  set(anchor "s32 cutsceneCommand0(sStreamingFile* param_1)\n{")
  file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/integration/lagi_e022_frame_decode.inc" frame_adapter)
  lagi_e021_hook("${source}" "${anchor}" "${frame_adapter}\n${anchor}\n    if(e022NativeCurrent()){\n        if(!e022NativeOwns(param_1)){param_1->m28.m0=-1;return -1;}\n        return e022DecodeNativeFrame(param_1);\n    }" 1 source)
  set(anchor "        const bool e021=e021OwnsStream(psParm1);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(e022NativeCurrent()){
            const auto status=lagi::checkE022Header(psParm1->m0_buffer,psParm1->m4_bufferSize,
                psParm1->m28.m24_currentPositionInFile,psParm1->m198.m18_fileSize);
            if(status==lagi::E022HeaderState::waiting)return;
            if(status!=lagi::E022HeaderState::ready||!e022NativeOwns(psParm1)||!psParm1->m194||
                reinterpret_cast<const u8*>(psParm1->m194)!=psParm1->m0_buffer){psParm1->m28.m0=-1;return;}
        }
        const bool e021=e021OwnsStream(psParm1);]=] 1 source)
  set(anchor "            if(e021){lagi::e021NativePlayback.error(psParm1);psParm1->m28.m0=-1;return;}")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n            if(e022NativeCurrent()){psParm1->m28.m0=-1;return;}" 1 source)
  set(anchor "        int opcode = READ_BE_U32((psParm1->m28).m34_pBufferRead + 4);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(e022NativeCurrent()){
            lagi::E022PacketView packet;
            if(!e022NativeOwns(psParm1)||!e022FrameView(psParm1,packet)||
                !lagi::validateE022Outer(packet,psParm1->m28.m28)){psParm1->m28.m0=-1;return;}
        }
        int opcode = READ_BE_U32((psParm1->m28).m34_pBufferRead + 4);]=] 1 source)
  set(anchor "    const u32 frameRate =")
  lagi_e021_hook("${source}" "${anchor}" "    if(e022NativeCurrent()&&(!e022NativeOwns(psParm1)||!lagi::e022ClockMayAdvance(psParm1->m28.m84_frameIndex,psParm1->m28.m88,psParm1->m28.m28,lagiCutscenePCMQueued(psParm1))))return;\n${anchor}" 1 source)
  set(anchor "                if(e021OwnsStream(psParm1))psParm1->m28.m0=-1;")
  lagi_e021_hook("${source}" "${anchor}" "                if(e021OwnsStream(psParm1)||e022NativeCurrent())psParm1->m28.m0=-1;" 1 source)
  set(anchor "#include \"lagi/lagi_azel_upstream_prelude.h\"")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n#include \"kernel/moduleManager.h\"" 1 source)
  set(output "#include \"lagi/e022_actor_registry.h\"\n#include \"lagi/e022_live_header.h\"\n#include \"lagi/e022_epk_preflight.h\"\n#include \"lagi/e021_dispatch_gate.h\"\n${source}")
  set(${output_var} "${output}" PARENT_SCOPE)
endfunction()
