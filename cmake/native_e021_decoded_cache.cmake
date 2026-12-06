# Register before any decoder cache miss. Retire at native Delete after
# child Delete callbacks, before raw data or VDP1 allocation is released.
function(lagi_adapt_e021_actor_cache input_text output_var)
  set(source "${input_text}")
  set(anchor "        if(!piVar2->m0){dramFree(raw);return reject();}")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n        if(!lagi::registerE021DecodedBundle(piVar2->m0,false))return reject();" 1 source)
  set(anchor "        lagiForgetE021StreamActor(pThis);")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n        if(pThis->m0)lagi::retireE021DecodedBundle(pThis->m0,false);" 1 source)
  set(anchor "#include \"lagi/lagi_azel_upstream_prelude.h\"")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n#include \"lagi/native_e021_bundle_cache.h\"" 1 source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_npc_cache input_text output_var)
  set(source "${input_text}")
  set(anchor "#include \"lagi/lagi_azel_upstream_prelude.h\"")
  lagi_e021_hook("${source}" "${anchor}" "${anchor}\n#include \"lagi/native_e021_bundle_cache.h\"\n#include \"lagi/e021_native_playback.h\"\n#include \"lagi/native_task_disposal.h\"\n#include \"lagi/native_linked_task_lookup.h\"" 1 source)
  set(anchor "    r13->m0_fileBundle = r12_dramMemory;")
  lagi_e021_hook("${source}" "${anchor}" [=[    const auto token=lagi::e021NativePlayback.captureForChild();
    if(token.owner){
        auto* root=lagi::tasks::find_linked_work_area_task(token.owner);
        if(root&&(r4==token.owner||lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,r4))){
            if(!r12_dramMemory||!lagi::registerE021DecodedBundle(r12_dramMemory,true))
                lagi::e021NativePlayback.reportChildFault(token);
        }
    }
    r13->m0_fileBundle = r12_dramMemory;]=] 2 source)
  set(anchor "        dramFree(pThis->m0_fileBundle->getRawBuffer());")
  lagi_e021_hook("${source}" "${anchor}" [=[        if(!lagi::retireE021DecodedBundle(pThis->m0_fileBundle,true))
            dramFree(pThis->m0_fileBundle->getRawBuffer());]=] 1 source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
