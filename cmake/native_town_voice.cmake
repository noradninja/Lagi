# The raw PCM path owns a mounted file and a queue independently of EPK
# command parsing. Close both before publishing completed playback.
function(lagi_voice_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native town voice boundary changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_native_town_voice input output)
 set(text "${input}")
 lagi_voice_replace(text "void stopPCMStreaming(sStreamingFile* pStreamingFile)\n{" [=[static void lagiCloseRawPCM(sStreamingFile* stream)
{
    lagiStopCutscenePCM(stream);
    if(stream->m198.m0_gfsHandle.fHandle){
        GFS_Close(stream->m198.m0_gfsHandle);
        stream->m198.m0_gfsHandle={};
    }
    stream->m198.m8_readIsPending=0;
    stream->m28.m50=0;
    stream->m28.m0=5;
}

void stopPCMStreaming(sStreamingFile* pStreamingFile)
{]=])
 lagi_voice_replace(text "    sPCMStreamMetadata* pMetadata = pStreamingFile->m194;" [=[    if(!pStreamingFile)return;
    if(!pStreamingFile->m194 ||
       (pStreamingFile->m18_audioBuffer && pStreamingFile->m194 ==
        reinterpret_cast<sPCMStreamMetadata*>(pStreamingFile->m18_audioBuffer))){
        if(pStreamingFile->m194)
            pStreamingFile->m28.m84_frameIndex=pStreamingFile->m194->m10_totalFrames;
        lagiCloseRawPCM(pStreamingFile);
        return;
    }
    sPCMStreamMetadata* pMetadata = pStreamingFile->m194;]=])
 lagi_voice_replace(text [=[    updateStreamingFileRead(stream);
    if (stream->m28.m0 == 2)]=] [=[    updateStreamingFileRead(stream);
    if(stream->m28.m0 < 0 || stream->m28.m0 == 5)return;
    if (stream->m28.m0 == 2)]=])
 lagi_voice_replace(text [=[        stream->m28.m84_frameIndex = stream->m194->m10_totalFrames;
        stream->m28.m0 = 5;]=] [=[        stream->m28.m84_frameIndex = stream->m194->m10_totalFrames;
        lagiCloseRawPCM(stream);]=])
 lagi_voice_replace(text [=[    if (scriptFunction_605861eSub0Sub0(pThis->m0) == 5)]=] [=[    const s32 state = scriptFunction_605861eSub0Sub0(pThis->m0);
    if (state == 5 || state < 0)]=])
 lagi_voice_replace(text [=[    stopPCMStreaming(pThis->m0);
    if (pThis->m1D4)]=] [=[    if(pThis->m0){
        stopPCMStreaming(pThis->m0);
        pThis->m0=nullptr;
    }
    if (pThis->m1D4)]=])
 lagi_voice_replace(text [=[    gCutsceneTask = nullptr;
}

sCutsceneTask* gCutsceneTask = nullptr;]=] [=[    if(gCutsceneTask==pThis)gCutsceneTask=nullptr;
}

sCutsceneTask* gCutsceneTask = nullptr;]=])
 # Native speech has its own Draw callback (CARA060713C8). It uses
 # input parameter 4, observes the VM skip flag, and never sets EPK skip.
 lagi_voice_replace(text "void sCutsceneTask::Draw(sCutsceneTask* pThis)\n{" [=[void sCutsceneTask::Draw(sCutsceneTask* pThis)
{
    if(!pThis->m0){pThis->getTask()->markFinished();return;}
    if(pThis->m0->m18_audioBuffer && lagiIsRawTownPCM(pThis->m0)){
        // Native speech skip is not an EPK command. Do not submit another
        // read or PCM packet after the interpreter cancels/supersedes us.
        if(gCutsceneTask!=pThis || npcData0.mF0!=0){
            lagi::platform::logging::writef("[TownPCM] interrupt skip=%d owner=%u\n",
                int(npcData0.mF0!=0),unsigned(gCutsceneTask==pThis));
            stopPCMStreaming(pThis->m0);
            pThis->getTask()->markFinished();
            return;
        }
        cutsceneDrawSub0(pThis,4);
        lagiUpdateRawTownPCM(pThis->m0);
        const s32 state=scriptFunction_605861eSub0Sub0(pThis->m0);
        if(state==5 || state<0)
            pThis->getTask()->markFinished();
        return;
    }]=])
 # CARA060715FA and its siblings do not set the EPK control flags.
 # Preserve the caller's skip/confirm state for ordinary voiced dialogue.
 lagi_voice_replace(text [=[s32 townCreateCutscene(s32 arg)
{
    if (npcData0.mF0 != 0) {
        gCutsceneTask = nullptr;
        return 0;
    }
    npcData0.mF4 = 1;
    npcData0.mF0 = 0;]=] [=[s32 townCreateCutscene(s32 arg)
{
    if (npcData0.mF0 != 0) {
        gCutsceneTask = nullptr;
        return 0;
    }]=])
 set(${output} "${text}" PARENT_SCOPE)
endfunction()

# MAIN0600CEF8..0600CF04 clears the delay and subtitle-wait flag using
# R13=0, then stores R3=1 at NPC data +F0. The reconstructed upstream
# wrote zero there, defeating opcode46's authored speech-skip branch.
function(lagi_adapt_native_town_voice_script input output)
 set(text "${input}")
 lagi_voice_replace(text [=[            npcData0.m100 = 0;
            npcData0.mF8 = 0;
            npcData0.mF0 = 0;]=] [=[            npcData0.m100 = 0;
            npcData0.mF8 = 0;
            npcData0.mF0 = 1; // Native MAIN0600CF04; mF4 gate remains unchanged.
]=])
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
