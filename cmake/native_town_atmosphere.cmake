# The six Disc 1 town overlays share the same atmosphere task. Move the
# pinned CARA implementation into the existing common camera services.
function(lagi_atmosphere_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native atmosphere anchor changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_town_atmosphere relative input cara output)
 set(text "${input}")
 string(FIND "${cara}" "struct sCaraAtmosphereTask :" first)
 string(FIND "${cara}" "// 0606e8a8\nstatic s32 enableBackgroundWithTimer" last)
 if(first LESS 0 OR last LESS first)
  message(FATAL_ERROR "Native atmosphere task boundary changed")
 endif()
 math(EXPR length "${last}-${first}")
 string(SUBSTRING "${cara}" ${first} ${length} original)
 if(relative STREQUAL "town/cara/twn_cara.cpp")
  lagi_atmosphere_replace(text "${original}" "s32 lagiCreateTownAtmosphere(s32 param_1);\n\n")
  lagi_atmosphere_replace(text "&createCaraSubTask," "&lagiCreateTownAtmosphere,")
 elseif(relative STREQUAL "town/townCamera.cpp")
  set(body "${original}")
  string(REPLACE "sCaraAtmosphereTask" "sTownAtmosphereTask" body "${body}")
  lagi_atmosphere_replace(body "    s32 m4;" "    p_workArea m_owner; // Host-only borrowed subscene owner.")
  lagi_atmosphere_replace(body "        u32 random = randomNumber();" [=[        auto* owner = pThis->m_owner == townVar0 && townVar0
            ? lagi::tasks::find_linked_work_area_task(townVar0) : nullptr;
        if (!owner || owner->isFinished() || owner->isDeleting()) {
            pThis->getTask()->markFinished();
            return;
        }
        auto* task = cameraTaskPtr ? lagi::tasks::find_linked_work_area_task(cameraTaskPtr) : nullptr;
        if (!task || task->isFinished() || task->isDeleting())
            return;
        auto* camera = dynamic_cast<sCameraTask*>(task->getWorkArea());
        if (!camera || camera != cameraTaskPtr)
            return;
        u32 random = randomNumber();]=])
  string(REPLACE "cameraTaskPtr->" "camera->" body "${body}")
  lagi_atmosphere_replace(body "static s32 createCaraSubTask(s32 param_1) {" [=[s32 lagiCreateTownAtmosphere(s32 param_1) {
    auto* owner = townVar0 ? lagi::tasks::find_linked_work_area_task(townVar0) : nullptr;
    if (!gCurrentTownOverlay || !owner || owner->isFinished() || owner->isDeleting())
        return 0;]=])
  lagi_atmosphere_replace(body "    pTask->m0_config = sSaturnPtr::createFromRaw(param_1, gCurrentTownOverlay);" [=[    pTask->m0_config = sSaturnPtr::createFromRaw(param_1, gCurrentTownOverlay);
    pTask->m_owner = townVar0;
    pTask->m8_colorPhase = pTask->mC_colorPhaseJitter = 0;
    pTask->m10_pointLightPhase = pTask->m14_pointLightPhaseJitter = pTask->m18_pointLightAmplitudeJitter = 0;
    lagi::tasks::register_work_area_disposer(pTask, [](void* area) {
        delete static_cast<sTownAtmosphereTask*>(area);
    });]=])
  string(PREPEND text "#include \"lagi/native_task_disposal.h\"\n")
  string(APPEND text "\n${body}")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
