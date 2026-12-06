# Apply after the existing native PCM, actor, font and timer transforms.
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
    message(FATAL_ERROR "E021 playback hook changed: ${anchor} (found ${found}, expected ${count})")
  endif()
  string(REPLACE "${anchor}" "${replacement}" result "${input}")
  set(${output_var} "${result}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_playback input_text output_var)
  set(source "${input_text}")
  set(anchor "void stopPCMStreaming(sStreamingFile* pStreamingFile)\n{")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n    lagi::e021NativePlayback.beforeStop(pStreamingFile);" 1 source)
  set(anchor "        stopPCMStreaming(psParm1);\n        return;")
  lagi_e021_hook("${source}" "${anchor}" [=[        // Observe the actual parser/clock endpoint, before stop rewrites it.
        lagi::e021NativePlayback.naturalEnd(psParm1,psParm1->m28.m0,
            psParm1->m198.m18_fileSize,psParm1->m194->m10_totalFrames,
            psParm1->m28.m28,psParm1->m28.m88,psParm1->m28.m84_frameIndex);
        stopPCMStreaming(psParm1);
        return;]=] 1 source)
  set(anchor "            stopPCMStreaming(iParm1);")
  lagi_e021_hook("${source}" "${anchor}" "            lagi::e021NativePlayback.error(iParm1);\n${anchor}" 2 source)
  set(anchor "        stopPCMStreaming(stream);\n        return -1;")
  lagi_e021_hook("${source}" "${anchor}" "        lagi::e021NativePlayback.error(stream);\n${anchor}" 1 source)
  set(anchor "    if(size<16 || !stream->m194)return -1;")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(size<16 || !stream->m194){
        lagi::e021NativePlayback.error(stream);return -1;
    }]=] 1 source)
  set(anchor "            iVar1 = cutsceneCommandDefault(psParm1);")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n            if(iVar1!=0)lagi::e021NativePlayback.error(psParm1);" 1 source)
  set(anchor "    executeCutsceneCommands(psParm1);\n    syncCutsceneTimer(psParm1);")
  lagi_e021_hook("${source}" "${anchor}" [=[    executeCutsceneCommands(psParm1);
    if(psParm1->m28.m0<0)lagi::e021NativePlayback.error(psParm1);
    syncCutsceneTimer(psParm1);]=] 1 source)
  set(anchor "    cutsceneDrawSub0(pThis, 7);")
  lagi_e021_hook("${source}" "${anchor}" "    if(npcData0.mF0!=0)lagi::e021NativePlayback.skip(pThis->m0);\n${anchor}" 1 source)
  set(anchor [=[s32 createEPKPlayer(s32 arg)
{
    npcData0.mF4 = 1;
    npcData0.mF0 = 0;
    gCutsceneTask = createSubTaskWithArg<sCutsceneTask>(twnMainLogicTask, arg);
    return 0;
}]=])
  lagi_e021_hook("${source}" "${anchor}" [=[s32 createEPKPlayer(s32 arg)
{
    const bool e021=gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG";
    if(e021&&!lagi::e021NativePlayback.requestAttach(townDebugTask2))return -1;
    npcData0.mF4 = 1;
    npcData0.mF0 = 0;
    gCutsceneTask = createSubTaskWithArg<sCutsceneTask>(twnMainLogicTask, arg);
    if(e021){
        auto* stream=gCutsceneTask?gCutsceneTask->m0:nullptr;
        if(!lagi::e021NativePlayback.attach(townDebugTask2,stream,stream?stream->m28.m0:-1))return -1;
    }
    return 0;
}]=] 1 source)
  set(${output_var} "#include \"lagi/e021_native_playback.h\"\n${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_termination input_text output_var)
  set(source "${input_text}")
  set(anchor "s32 terminateTown()\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 terminateTown()
{
    // The E021 owner will consume this receipt and order teardown. Do not
    // call shared closeAllOpenFiles while its scene children still borrow it.
    if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG")
        return lagi::e021NativePlayback.acceptScript(townDebugTask2)?0:-1;]=] 1 source)
  set(${output_var} "#include \"lagi/e021_native_playback.h\"\n${source}" PARENT_SCOPE)
endfunction()
