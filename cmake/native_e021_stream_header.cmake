# Apply after playback and close transforms. The header bytes are still in
# disc order at the state2 parser entry; wait before endian conversion.
function(lagi_adapt_e021_stream_header input_text output_var)
  set(source "${input_text}")
  set(anchor [=[        if (executeCutsceneCommandsSub0(psParm1) != 0)
            goto  LAB_0600eb14;]=])
  lagi_e021_hook("${source}" "${anchor}" [=[        const bool e021=e021OwnsStream(psParm1);
        if(e021){
            const auto header=lagi::checkE021StreamHeader(psParm1->m0_buffer,psParm1->m4_bufferSize,
                psParm1->m28.m24_currentPositionInFile,psParm1->m198.m18_fileSize);
            if(header==lagi::E021HeaderState::Waiting)return;
            if(header!=lagi::E021HeaderState::Ready||!psParm1->m194||
                reinterpret_cast<const u8*>(psParm1->m194)!=psParm1->m0_buffer){
                lagi::e021NativePlayback.error(psParm1);psParm1->m28.m0=-1;return;
            }
        }
        if (executeCutsceneCommandsSub0(psParm1) != 0){
            if(e021){lagi::e021NativePlayback.error(psParm1);psParm1->m28.m0=-1;return;}
            goto  LAB_0600eb14;
        }]=] 1 source)
  set(anchor [=[            psVar2->m28.m0 = 2;
        }
    }
    return psVar2;]=])
  lagi_e021_hook("${source}" "${anchor}" [=[            psVar2->m28.m0 = 2;
        }else GFS_Close(dVar1); // failed Init must release the opened handle
    }
    return psVar2;]=] 1 source)
  set(anchor "s32 townStartCutscenePlayback()\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 townStartCutscenePlayback()
{
    if(e021TownCurrent()&&(!gCutsceneTask||!lagi::tasks::find_linked_work_area_task(gCutsceneTask)||
        !gCutsceneTask->m0||!e021OwnsStream(gCutsceneTask->m0)||gCutsceneTask->m0->m28.m0<0||gCutsceneTask->m0->m28.m0==5)){
        lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.captureForChild());return -1;
    }]=] 1 source)
  set(${output_var} "#include \"lagi/e021_stream_header.h\"\n${source}" PARENT_SCOPE)
endfunction()
