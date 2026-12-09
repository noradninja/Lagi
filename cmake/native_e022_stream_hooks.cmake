# Compile the existing E022 stream/control/dragon adapters into the native
# stream TU, after the E021 and E022 frame/actor adaptations. No dispatcher.
function(lagi_adapt_e022_stream_hooks input_text output_var)
  set(source "${input_text}")
  set(services "")
  foreach(name control dragon_task stream)
    file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/integration/lagi_e022_${name}.inc" adapter)
    string(APPEND services "\n${adapter}\n")
  endforeach()
  set(anchor "void stopPCMStreaming(sStreamingFile* pStreamingFile)\n{\n    if(!pStreamingFile)return;")
  lagi_e021_hook("${source}" "${anchor}" "${services}\n${anchor}\n    if(lagiE022StopOwnedStream(pStreamingFile))return;" 1 source)
  set(anchor "        stopPCMStreaming(psParm1);\n        return;")
  lagi_e021_hook("${source}" "${anchor}" "        if(e022NativeCurrent())lagiE022StreamNaturalEnd(psParm1);\n${anchor}" 1 source)
  set(anchor "s32 cutsceneCommand2(sStreamingFile* psParm1)\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 cutsceneCommand2(sStreamingFile* psParm1)
{
    if(e022NativeCurrent()){
        auto reject=[&](){psParm1->m28.m0=-1;return -1;};
        const auto& state=psParm1->m28;
        if(!e022NativeOwns(psParm1)||state.m28!=24||!pVdp2StringControl||pVdp2StringControl->pNext||
            state.m20_vdp2StringIndex<0||pVdp2StringControl->m0_index!=static_cast<u32>(state.m20_vdp2StringIndex))return reject();
        lagi::E022PacketView view;std::array<u8,lagi::e022FontPacketBytes> packet{};lagi::E022FontWords font{};
        if(!e022FrameView(psParm1,view)||view.bytes!=packet.size()||!view.copy(0,packet.data(),packet.size())||
            !lagi::decodeE022FontPacket({packet.data(),packet.size(),0},font))return reject();
        auto* payload=static_cast<u16*>(allocateHeap(sizeof(font)));
        if(!payload)return reject();
        std::copy(font.begin(),font.end(),payload);
        const auto index=resetVdp2StringsSub1(payload);
        if(index<0){freeHeap(payload);return reject();}
        if(!lagiE022RecordFont(psParm1,payload,index))return reject();
        return 0;
    }]=] 1 source)
  set(anchor "    if(npcData0.mF0!=0)lagi::e021NativePlayback.skip(pThis->m0);")
  lagi_e021_hook("${source}" "${anchor}" [=[    if(e022NativeCurrent()){
        if(!pThis->m0||!e022NativeOwns(pThis->m0))return;
        if(npcData0.mF0||pThis->m0->m28.m0<0){stopPCMStreaming(pThis->m0);return;}
        if(pThis->m0->m28.m0==5)return; // retain task for authored close
    }
    if(npcData0.mF0!=0)lagi::e021NativePlayback.skip(pThis->m0);]=] 1 source)
  set(anchor "        if(!e021TownCurrent()||e021StreamRetirementReady())pThis->getTask()->markFinished();")
  lagi_e021_hook("${source}" "${anchor}" "        if(!e022NativeCurrent()&&(!e021TownCurrent()||e021StreamRetirementReady()))pThis->getTask()->markFinished();" 1 source)
  set(anchor "s32 townDeleteCutscene()\n{")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n    if(e022NativeCurrent())return -1; // use authored E022 close or owner quiesce" 1 source)
  set(anchor "npcData0.m70_npcPointerArray[8].workArea!=e.m4_pOwner)return false;")
  lagi_e021_hook("${source}" "${anchor}" "npcData0.m70_npcPointerArray[8].workArea!=e.m4_pOwner||!lagiE022DragonCanDecode(s,384))return false;" 1 source)
  # The borrowed dragon cue uses the existing native system sound API.
  set(anchor "#include \"lagi/lagi_azel_upstream_prelude.h\"")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n#include \"audio/systemSounds.h\"" 1 source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
