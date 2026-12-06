function(lagi_adapt_e021_stream_font input_text output_var)
  set(source "${input_text}")
  set(anchor "s32 cutsceneCommand2(sStreamingFile* psParm1)\n{")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 font command boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[s32 cutsceneCommand2(sStreamingFile* psParm1)
{
    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG") {
        auto reject=[&](){
            lagi::platform::logging::writef("[E021] font packet or owner rejected\n");
            psParm1->m28.m0=-1;return -1;
        };
        const auto& state=psParm1->m28;
        // E021 has one initial font command. Do not append a second font,
        // or displace a font installed by another owner during playback.
        if (state.m28!=24 || !pVdp2StringControl || pVdp2StringControl->pNext ||
            state.m20_vdp2StringIndex<0 || pVdp2StringControl->m0_index!=static_cast<u32>(state.m20_vdp2StringIndex) ||
            !state.m3C || !state.m38 || !state.m34_pBufferRead || state.m38<=state.m3C ||
            state.m34_pBufferRead<state.m3C || state.m34_pBufferRead>=state.m38) return reject();
        lagi::E021FontWords font{};
        if (!lagi::decodeE021FontPacket(state.m3C,static_cast<size_t>(state.m38-state.m3C),
            static_cast<size_t>(state.m34_pBufferRead-state.m3C),font)) return reject();
        auto* payload=static_cast<u16*>(allocateHeap(lagi::e021FontPayloadBytes));
        if (!payload) return reject();
        std::copy(font.begin(),font.end(),payload);
        const auto index=resetVdp2StringsSub1(payload);
        if (index<0) {freeHeap(payload);return reject();}
        // Native06024F88 leaves m15=0: the stream-close loop unloads
        // the font node and then frees its borrowed heap payload once.
        return 0;
    }]=] source "${source}")
  set(${output_var} "#include \"lagi/e021_stream_font.h\"\n#include <algorithm>\n${source}" PARENT_SCOPE)
endfunction()
