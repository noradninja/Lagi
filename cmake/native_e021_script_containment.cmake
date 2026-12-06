# E021 must yield the shared interpreter immediately after a latched fault.
# Preserve the authored cursor; do not invent a replacement script or status.
function(lagi_adapt_e021_script_containment input_text output_var)
  set(source "${input_text}")
  set(anchor "        u8 r0_opcode = readSaturnU8(r14++);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG"){
            const auto phase=lagi::e021NativePlayback.phase();
            using S=lagi::E021ScenePhase;
            if(phase==S::idle||phase==S::accepted||phase==S::failed||phase==S::cancelled||
               lagi::e021NativePlayback.hasChildFault(lagi::e021NativePlayback.tokenForOwner(townDebugTask2)))return r14;
        }
        u8 r0_opcode = readSaturnU8(r14++);]=] 1 source)
  set(anchor [=[    if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG")
        return lagi::e021NativePlayback.acceptScript(townDebugTask2)?0:-1;]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG"){
        if(lagi::e021NativePlayback.acceptScript(townDebugTask2))return 0;
        lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.tokenForOwner(townDebugTask2));return -1;
    }]=] 1 source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_npc_fault input_text output_var)
  set(source "${input_text}")
  set(anchor "    npcFileDeleter* r13 = createSubTask<npcFileDeleter>(r4);")
  lagi_e021_hook("${source}" "${anchor}" [=[    const auto e021Token=lagi::e021NativePlayback.captureForChild();
    auto* e021Root=lagi::tasks::find_linked_work_area_task(e021Token.owner);
    const bool e021Owned=e021Root&&(r4==e021Token.owner||lagi::tasks::findLinkedWorkArea(e021Root->m4_pSubTask,r4));
    npcFileDeleter* r13 = createSubTask<npcFileDeleter>(r4);
    if(e021Owned&&r13)lagi::tasks::register_work_area_disposer(r13,[](void* area){
        auto* npc=static_cast<npcFileDeleter*>(area);npc->~npcFileDeleter();s_workArea::operator delete(npc);
    });]=] 2 source)
  set(anchor "        r14_vdp1Memory = vdp1Allocate(vramFileSize);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(!e021Owned||lagi::e021CanAllocateTexture(vdp1AllocatorHead,vramFileSize))
            r14_vdp1Memory = vdp1Allocate(vramFileSize);
        if(e021Owned&&!r14_vdp1Memory)lagi::e021NativePlayback.reportChildFault(e021Token);]=] 1 source)
  set(anchor "        loadFile(vramFileName.c_str(), getVdp1Pointer((r14_vdp1Memory->m4_vdp1Memory << 3) + 0x25C00000), 0);")
  lagi_e021_hook("${source}" "${anchor}" [=[        const auto loaded=loadFile(vramFileName.c_str(), getVdp1Pointer((r14_vdp1Memory->m4_vdp1Memory << 3) + 0x25C00000), 0);
        if(e021Owned&&loaded!=0)lagi::e021NativePlayback.reportChildFault(e021Token);]=] 1 source)
  set(${output_var} "#include \"lagi/e021_actor_admission.h\"\n${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_grid_admission input_text output_var)
  set(source "${input_text}")
  set(anchor "s32 initNPC(s32 arg)\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 initNPC(s32 arg)
{
    const bool e021=gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG";
    const auto token=lagi::e021NativePlayback.tokenForOwner(townDebugTask2);
    auto reject=[&](){lagi::e021NativePlayback.reportChildFault(token);return -1;};
    if(e021&&(!token.owner||arg!=0||!npcData0.m60_townSetup||npcData0.m60_townSetup->size()!=1||
        !(*npcData0.m60_townSetup)[0]||(*npcData0.m60_townSetup)[0]->m0!=2||
        !(*npcData0.m60_townSetup)[0]->m4_gridSetup||dramAllocatorEnd.size()<4))return reject();]=] 1 source)
  set(anchor "    npcData0.m5E = arg;")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021){
        auto* resource=dramAllocatorEnd[2].mC_fileBundle;
        auto* task=lagi::tasks::find_linked_work_area_task(resource);
        if(lagi::e021NativePlayback.hasChildFault(token)||!task||task->isFinished()||!resource->m0_fileBundle||
           !resource->m0_fileBundle->getRawBuffer()||!resource->m4_vd1Allocation||
           unsigned(resource->m4_vd1Allocation->m6_size)*8u<51616)return reject();
    }
    npcData0.m5E = arg;]=] 1 source)
  set(${output_var} "#include \"lagi/e021_native_playback.h\"\n#include \"lagi/native_task_disposal.h\"\n${source}" PARENT_SCOPE)
endfunction()
