# E022 is held until the owner can consume the authored exit receipt.
function(lagi_adapt_e022_script_containment input_text output_var)
  set(source "${input_text}")
  set(anchor "        u8 r0_opcode = readSaturnU8(r14++);")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG"&&
            !lagiE022ScriptAllows(r14.m_file,r14.m_offset))return r14;
        u8 r0_opcode = readSaturnU8(r14++);]=] 1 source)
  set(anchor "    sSaturnPtr functionEA = readSaturnEA(r14);")
  lagi_e021_hook("${source}" "${anchor}" [=[    sSaturnPtr functionEA = readSaturnEA(r14);
    const bool e022=gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG";
    if(e022&&functionEA.m_offset==0x0603011e){
        // Kernel-first dispatch: intercept only the original zero-arg call.
        if(numArguments!=0){lagiE022ScriptFault();r4_pThis->m118_currentResult=-1;return r14;}
        r4_pThis->m118_currentResult=lagiE022ScriptExit(r14.m_file,r14.m_offset);
        return r14+4;
    }]=] 1 source)
  set(anchor "    return r14 + (numArguments + 1) * 4;")
  lagi_e021_hook("${source}" "${anchor}" "    if(e022)lagiE022ScriptResult(r4_pThis->m118_currentResult);\n${anchor}" 1 source)
  set(anchor "s32 terminateTown()\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 terminateTown()
{
    // A direct kernel call is not the authenticated authored script exit.
    if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG"){
        lagiE022ScriptFault();return -1;
    }]=] 1 source)
  set(${output_var} "#include \"lagi/native_e022_script.h\"\n${source}" PARENT_SCOPE)
endfunction()
