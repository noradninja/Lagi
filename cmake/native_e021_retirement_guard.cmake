# Final stream lifetime checks after the native close/header transformations.
function(lagi_adapt_e021_retirement_guard input_text output_var)
  set(source "${input_text}")
  set(anchor "        pThis->getTask()->markFinished();return;\n    }\n    cutsceneDrawSub0(pThis, 7);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(e021StreamRetirementReady())pThis->getTask()->markFinished();
        return;
    }
    cutsceneDrawSub0(pThis, 7);]=] 1 source)
  set(anchor [=[    if (scriptFunction_605861eSub0Sub0(pThis->m0) == 5)
    {
        pThis->getTask()->markFinished();
    }]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    if (scriptFunction_605861eSub0Sub0(pThis->m0) == 5)
    {
        if(!e021TownCurrent()||e021StreamRetirementReady())pThis->getTask()->markFinished();
    }]=] 1 source)
  set(anchor "            if(pTask->m0)stopPCMStreaming(pTask->m0);\n            task->markFinished();return 0;")
  lagi_e021_hook("${source}" "${anchor}" [=[            if(pTask->m0)stopPCMStreaming(pTask->m0);
            if(!e021StreamRetirementReady())return -1;
            task->markFinished();return 0;]=] 1 source)
  set(anchor "s32 townIsCutsceneDone()\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 townIsCutsceneDone()
{
    if(e021TownCurrent()&&(!gCutsceneTask||!lagi::tasks::find_linked_work_area_task(gCutsceneTask)||
        !gCutsceneTask->m0||!e021OwnsStream(gCutsceneTask->m0))){
        if(lagi::e021NativePlayback.hasAttachedStream())
            lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.tokenForOwner(townDebugTask2));
        return 1;
    }]=] 1 source)
  # The generic Vita PCM adaptation already initializes a safe embedded
  # negative-state sentinel on allocation failure. Verify that exact earlier
  # boundary; never reintroduce the upstream 0x20000 allocation path.
  set(anchor [=[    pThis->m0 = nullptr;
    pThis->m4 = sStreamingFile{};
    pThis->m1D4 = dramAllocate(0x28000);
    if (!pThis->m1D4)
    {
        lagi::platform::logging::writef("[AzelCutscene] stream allocation failed\n");
        pThis->m4.m28.m0 = -1;
        pThis->m0 = &pThis->m4;
        return;
    }]=])
  lagi_e021_hook("${source}" "${anchor}" "${anchor}" 1 source)
  set(anchor "        auto* stream=gCutsceneTask?gCutsceneTask->m0:nullptr;")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(gCutsceneTask)lagi::tasks::register_work_area_disposer(gCutsceneTask,[](void* area){
            auto* task=static_cast<sCutsceneTask*>(area);
            task->~sCutsceneTask();s_workArea::operator delete(task);
        });
        auto* stream=gCutsceneTask?gCutsceneTask->m0:nullptr;]=] 1 source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
