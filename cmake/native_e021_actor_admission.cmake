function(lagi_adapt_e021_actor_admission input_text output_var)
  set(source "${input_text}")
  set(anchor "    if (e021 && (split < 16 || split > packetBytes)) return -1;")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021){
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
        auto* resource=root?lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,currentResTask):nullptr;
        if(!e021OwnsStream(psParm1)||!resource||resource->isFinished()||!lagi::e021ActorPacket(entity,packetBytes,split,
            READ_BE_U16(local_r13_28+12),READ_BE_U16(local_r13_28+14))||
            psParm1->mC8_cutsceneEntities[entity].m0_compressionType||
            psParm1->mC8_cutsceneEntities[entity].m4_pOwner||
            psParm1->mC8_cutsceneEntities[entity].m8_p3dModel||
            !lagi::e021CanAllocateTexture(vdp1AllocatorHead,packetBytes-split))return -1;
    }]=] 1 source)
  set(anchor "    setupCutsceneDragonSub0(psParm1, READ_BE_U32(local_r13_28 + 4) + -0x10, 1, piVar2, &piVar2->m8);")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021){
        if(!piVar2)return -1;
        piVar2->m0=nullptr;piVar2->m4=nullptr;
        lagi::tasks::register_work_area_disposer(piVar2,[](void* area){
            auto* actor=static_cast<sCutsceneCommandDefaultTask*>(area);
            actor->~sCutsceneCommandDefaultTask();s_workArea::operator delete(actor);
        });
    }else setupCutsceneDragonSub0(psParm1, READ_BE_U32(local_r13_28 + 4) + -0x10, 1, piVar2, &piVar2->m8);
    auto reject=[&](){piVar2->getTask()->markFinished();return -1;};]=] 1 source)
  set(anchor "    cutsceneCommandDefaultSub0(piVar2, iVar6, iVar5);")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021){
        auto* raw=dramAllocate(iVar6);
        if(!raw)return reject();
        piVar2->m0=new(std::nothrow) s_fileBundle(raw);
        if(!piVar2->m0){dramFree(raw);return reject();}
        piVar2->m4=vdp1Allocate(iVar5);
        if(!piVar2->m4)return reject();
    }else cutsceneCommandDefaultSub0(piVar2, iVar6, iVar5);]=] 1 source)
  set(anchor "    sModelHierarchy* pHierarchy = piVar2->m0->getModelHierarchy(modelIndex);")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021){
        unsigned bones=0;
        if(!lagi::e021EpkModel({piVar2->m0->getRawBuffer(),iVar6,0},modelIndex,
            READ_BE_U16(local_r13_28+14),iVar5,bones)||!bones)return reject();
    }
    sModelHierarchy* pHierarchy = piVar2->m0->getModelHierarchy(modelIndex);
    if(e021&&!pHierarchy)return reject();]=] 1 source)
  set(anchor "    sStaticPoseData* pStaticPose = piVar2->m0->getStaticPose(READ_BE_U16(local_r13_28 + 0xe), pHierarchy->countNumberOfBones());")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n    if(e021&&!pStaticPose)return reject();" 1 source)
  set(anchor [=[    if (init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0) && piVar2->m0 && piVar2->m4)
        lagiPublishE021StreamActor(psParm1, READ_BE_U32(local_r13_28+4)-0x10, piVar2,
            &piVar2->m8, piVar2->m0->getRawBuffer(), iVar6, iVar5, piVar2->m4->m4_vdp1Memory);]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    const bool initialized=init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0);
    if(e021){
        if(!initialized||!piVar2->m8.m18_drawFunction)return reject();
        const auto entity=READ_BE_U32(local_r13_28+4)-0x10;
        setupCutsceneDragonSub0(psParm1,entity,1,piVar2,&piVar2->m8);
        if(entity<2&&!lagiPublishE021StreamActor(psParm1,entity,piVar2,&piVar2->m8,
                piVar2->m0->getRawBuffer(),iVar6,iVar5,piVar2->m4->m4_vdp1Memory)){
            psParm1->mC8_cutsceneEntities[entity]={};return reject();
        }
    }]=] 1 source)
  set(anchor "            if(iVar1!=0)lagi::e021NativePlayback.error(psParm1);")
  lagi_e021_hook("${source}" "${anchor}" [=[            if(iVar1!=0){
                lagi::e021NativePlayback.error(psParm1);
                if(e021OwnsStream(psParm1))psParm1->m28.m0=-1;
            }]=] 1 source)
  set(${output_var} "#include \"lagi/e021_actor_admission.h\"\n#include \"lagi/e021_epk_preflight.h\"\n#include <new>\n${source}" PARENT_SCOPE)
endfunction()
