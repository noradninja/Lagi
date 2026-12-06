# The native mounted-disc open path stores a LagiGfsHandle in the legacy FILE*
# field. Match that ownership in close, in every native town build.
function(lagi_adapt_native_gfs_close input_text output_var)
  set(source "${input_text}")
  set(anchor [=[void GFS_Close(GfsHn handle)
{
    if (handle.fHandle)
    {
        fclose(handle.fHandle);
    }
}]=])
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0 OR NOT source MATCHES "struct LagiGfsHandle")
    message(FATAL_ERROR "Native mounted GFS close boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[void GFS_Close(GfsHn handle)
{
    if(auto* stream=lagiGfsHandle(handle)){
        lagi::disc::close_file(stream->file);
        delete stream;
    }
}]=] source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()

# Apply after the playback and font adaptations. Use exact source anchors;
# ordinary scene stop semantics are retained except for null safety.
function(lagi_adapt_e021_stream_close input_text output_var)
  set(source "${input_text}")
  file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/integration/lagi_e021_stream_close.inc" close_adapter)
  set(anchor "void stopPCMStreaming(sStreamingFile* pStreamingFile)\n{\n    lagi::e021NativePlayback.beforeStop(pStreamingFile);")
  lagi_e021_hook("${source}" "${anchor}" "${close_adapter}\nvoid stopPCMStreaming(sStreamingFile* pStreamingFile)\n{\n    if(!pStreamingFile)return;\n    if(e021StopOwnedStream(pStreamingFile))return;\n    lagi::e021NativePlayback.beforeStop(pStreamingFile);" 1 source)
  set(anchor "        // Native06024F88 leaves m15=0: the stream-close loop unloads")
  lagi_e021_hook("${source}" "${anchor}" "        if(!e021RecordFont(psParm1,payload,index))return reject();\n${anchor}" 1 source)
  set(anchor "    cutsceneDrawSub0(pThis, 7);")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e021TownCurrent()&&(!pThis->m0||pThis->m0->m28.m0<0||pThis->m0->m28.m0==5)){
        if(pThis->m0)stopPCMStreaming(pThis->m0);
        pThis->getTask()->markFinished();return;
    }
    cutsceneDrawSub0(pThis, 7);]=] 1 source)
  set(anchor "        sCutsceneTask::Delete(pTask);\n        pTask->getTask()->markFinished();")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(e021TownCurrent()){
            auto* task=lagi::tasks::find_linked_work_area_task(pTask);
            if(!task)return -1;
            if(pTask->m0)stopPCMStreaming(pTask->m0);
            task->markFinished();return 0;
        }
        sCutsceneTask::Delete(pTask);
        pTask->getTask()->markFinished();]=] 1 source)
  set(anchor "s32 townGetCutsceneHalfPosition()\n{")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n    if(e021TownCurrent()&&gCutsceneTask&&(!lagi::tasks::find_linked_work_area_task(gCutsceneTask)||!gCutsceneTask->m0||!gCutsceneTask->m0->m194||gCutsceneTask->m0->m28.m0==5||gCutsceneTask->m0->m28.m0<0))return 0;" 1 source)
  set(${output_var} "#include \"lagi/native_e021_stream_close.h\"\n#include \"lagi/native_task_disposal.h\"\n#include \"lagi/native_linked_task_lookup.h\"\n${source}" PARENT_SCOPE)
endfunction()
