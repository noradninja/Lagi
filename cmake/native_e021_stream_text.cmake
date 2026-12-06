function(lagi_adapt_e021_stream_text input_text output_var)
  set(source "${input_text}")
  set(anchor "                    VDP2DrawString((char*)local_r11_140);")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 subtitle boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[                    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG") {
                        lagi::E021Subtitle text{};
                        const u32 length=READ_BE_U32(local_r0_130);
                        if (length<8 || !lagi::copyE021Subtitle(local_r11_140,length-8,text)) {
                            lagi::platform::logging::writef("[E021] invalid subtitle payload\n");
                            param_1->m28.m0=-1;
                            return -1;
                        }
                        VDP2DrawString(text.data());
                    } else VDP2DrawString((char*)local_r11_140);]=] source "${source}")
  set(${output_var} "#include \"lagi/e021_stream_boundary.h\"\n${source}" PARENT_SCOPE)
endfunction()

# Apply only after the existing native 30 Hz timer replacement.
function(lagi_adapt_e021_stream_clock input_text output_var)
  set(source "${input_text}")
  set(anchor "    const u32 frameRate =")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 native stream clock boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG" &&
        (!psParm1->m194 || !lagi::e021ClockMayAdvance(psParm1->m28.m84_frameIndex,psParm1->m28.m88,
            psParm1->m28.m28,psParm1->m198.m18_fileSize,psParm1->m194->m10_totalFrames))) return;

    const u32 frameRate =]=] source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
