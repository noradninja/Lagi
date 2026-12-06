# Add a typed, scene-scoped receipt at the existing EPK actor boundary.
function(lagi_adapt_e021_stream_actor input_text output_var)
  set(source "${input_text}")
  set(anchor "    static void Draw(sCutsceneCommandDefaultTask* pThis)\n    {")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 stream actor draw boundary changed")
  endif()
  string(REPLACE "${anchor}" "${anchor}\n        if (lagiE021StreamDrawClaimed(pThis)) return;" source "${source}")
  set(anchor "    static void Delete(sCutsceneCommandDefaultTask* pThis)\n    {")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 stream actor delete boundary changed")
  endif()
  string(REPLACE "${anchor}" "${anchor}\n        lagiForgetE021StreamActor(pThis);" source "${source}")
  # EPK packet total includes the 16-byte command header. The original
  # upstream subtraction from MCB length overreads the next packet by 16.
  # Keep this correction E021-scoped pending cross-scene stream regression.
  set(anchor "    u8* local_r13_28 = (psParm1->m28).m34_pBufferRead;")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 stream packet header boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[    u8* local_r13_28 = (psParm1->m28).m34_pBufferRead;
    const bool e021 = gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG";
    const u32 packetBytes = READ_BE_U32(local_r13_28), split = READ_BE_U32(local_r13_28+8);
    if (e021 && (split < 16 || split > packetBytes)) return -1;]=] source "${source}")
  set(anchor "    u32 iVar5 = READ_BE_U32(local_r13_28) - iVar6;")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 stream texture length boundary changed")
  endif()
  string(REPLACE "${anchor}" "    u32 iVar5 = e021 ? packetBytes - split : READ_BE_U32(local_r13_28) - iVar6;" source "${source}")
  set(anchor "    init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0);")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 stream actor construction boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[    if (init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0) && piVar2->m0 && piVar2->m4)
        lagiPublishE021StreamActor(psParm1, READ_BE_U32(local_r13_28+4)-0x10, piVar2,
            &piVar2->m8, piVar2->m0->getRawBuffer(), iVar6, iVar5, piVar2->m4->m4_vdp1Memory);]=] source "${source}")
  set(${output_var} "#include \"lagi/native_e021_stream_actor.h\"\n${source}" PARENT_SCOPE)
endfunction()
