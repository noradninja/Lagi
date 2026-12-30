# Block unresolved guest callback addresses before target publication and again
# before consuming an active target. Do not clear the original callback or
# report an interaction as successful, grant rewards, or synthesize a handler.
# Match exactly one anchor: replacing every copy after a source refactor
# could silently guard the wrong registration or mutate multiple call paths.
function(lagi_field_callback_replace_exact input_text old_text new_text location output_var)
 if(old_text STREQUAL "")
  message(FATAL_ERROR "Field callback ${location} boundary empty")
 endif()
 string(FIND "${input_text}" "${old_text}" found)
 if(found LESS 0)
  message(FATAL_ERROR "Field callback ${location} boundary missing")
 endif()
 math(EXPR after "${found} + 1")
 string(SUBSTRING "${input_text}" ${after} -1 suffix)
 string(FIND "${suffix}" "${old_text}" duplicate)
 if(NOT duplicate LESS 0)
  message(FATAL_ERROR "Field callback ${location} boundary ambiguous")
 endif()
 string(REPLACE "${old_text}" "${new_text}" src "${input_text}")
 set(${output_var} "${src}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_field_callback_boundary relative_path input_text output_var)
 set(src "${input_text}")
 if(relative_path STREQUAL "LCS.cpp")
  set(register_old [=[    r4->m4_callback = r6;]=])
  set(register_new [=[    const auto registration = lagi::field_callback::prepare_registration(r6);
    r4->m4_callback = registration.callback;
    if (registration.result == lagi::field_callback::BindingResult::unavailable)
        lagi::platform::logging::writef("[FieldCallbackBoundary] stage=register owner=lcs guest=%08X disposition=unavailable\n",
            unsigned(reinterpret_cast<std::uintptr_t>(r6)));]=])
  set(publish_old [=[    r14->m18_diableFlags &= ~4;
    if (r14->m18_diableFlags & 1)]=])
  set(publish_new [=[    r14->m18_diableFlags &= ~4;
    if (lagi::field_callback::unresolved_guest_callback(r14->m4_callback))
        return;
    if (r14->m18_diableFlags & 1)]=])
  set(dispatch_old [=[            sLCSTarget* r14 = r13->m8;
            r14->m19 |= 2;]=])
  set(dispatch_new [=[            sLCSTarget* r14 = r13->m8;
            if (lagi::field_callback::unresolved_guest_callback(r14->m4_callback)) {
                lagi::platform::logging::writef("[FieldCallbackBoundary] stage=dispatch guest=%08X disposition=rejected\n",
                    unsigned(reinterpret_cast<std::uintptr_t>(r14->m4_callback)));
                auto* next = r13->m4_next;
                removeLCSTarget(r4, r13);
                r13->m14 &= ~1;
                r13 = next;
                continue;
            }
            r14->m19 |= 2;]=])
  set(lock_old [=[void LCSTaskDrawSub1Sub2Sub2Sub1(s_LCSTask* r4, sLCSTarget* r5)
{
    if (r5 == nullptr)
        return;]=])
  set(lock_new [=[void LCSTaskDrawSub1Sub2Sub2Sub1(s_LCSTask* r4, sLCSTarget* r5)
{
    if (r5 == nullptr)
        return;
    // A previously published target may have changed owner/callback.
    if (lagi::field_callback::unresolved_guest_callback(r5->m4_callback)) {
        lagi::platform::logging::writef("[FieldCallbackBoundary] stage=lock guest=%08X disposition=rejected\n",
            unsigned(reinterpret_cast<std::uintptr_t>(r5->m4_callback)));
        return;
    }]=])
  set(list_old [=[    s_LCSTask* r13 = getFieldTaskPtr()->m8_pSubFieldData->m340_pLCS;

    r14->m19 &= ~0x30;]=])
  set(list_new [=[    s_LCSTask* r13 = lagi::field_callback::publication_list(getFieldTaskPtr());
    if (!r14 || !r13) return;

    r14->m19 &= ~0x30;]=])
  set(sites register list publish lock dispatch)
 elseif(relative_path STREQUAL "field/fieldModelRender.cpp")
  set(register_old [=[    pCtx->m4_initCallback = callback;]=])
  set(register_new [=[    const auto registration = lagi::field_callback::prepare_registration(callback);
    pCtx->m4_initCallback = registration.callback;
    if (registration.result == lagi::field_callback::BindingResult::unavailable) {
        static std::uintptr_t seen[64]{};
        const auto guest=reinterpret_cast<std::uintptr_t>(callback);
        for (auto& entry:seen) {
            if(entry==guest) break;
            if(!entry) {
                entry=guest;
                lagi::platform::logging::writef("[FieldCallbackBoundary] stage=register owner=model guest=%08X disposition=unavailable\n",unsigned(guest));
                break;
            }
        }
    }]=])
  set(publish_old [=[    pCtx->m18_visibilityFlags &= ~4;

    if ((pCtx->m18_visibilityFlags & 1) == 0)]=])
  set(publish_new [=[    pCtx->m18_visibilityFlags &= ~4;

    if (lagi::field_callback::unresolved_guest_callback(pCtx->m4_initCallback))
        return;
    if ((pCtx->m18_visibilityFlags & 1) == 0)]=])
  set(list_old [=[    s_LCSTask* pLCS = getFieldTaskPtr()->m8_pSubFieldData->m340_pLCS;

    pCtx->m19_drawFlags &= 0xCF;]=])
  set(list_new [=[    s_LCSTask* pLCSTask = lagi::field_callback::publication_list(getFieldTaskPtr());
    if (!pCtx || !pLCSTask) return;

    pCtx->m19_drawFlags &= 0xCF;]=])
  set(list_again_old [=[        s_LCSTask* pLCSTask = getFieldTaskPtr()->m8_pSubFieldData->m340_pLCS;
        pLCSTask->m10++;
        if (pLCSTask != nullptr && pLCSTask->mC < 0x100)]=])
  set(list_again_new [=[        pLCSTask->m10++;
        if (pLCSTask->mC < 0x100)]=])
  set(sites register list publish list_again)
 else()
  message(FATAL_ERROR "Unexpected field callback source: ${relative_path}")
 endif()
 foreach(site IN LISTS sites)
  lagi_field_callback_replace_exact("${src}" "${${site}_old}"
   "${${site}_new}" "${relative_path}/${site}" src)
 endforeach()
 if(relative_path STREQUAL "field/fieldModelRender.cpp")
  string(APPEND src "\n#include \"lagi/native_field_context_contract.h\"\n")
  string(APPEND src "static_assert(lagi::field_callback::native_context_storage_contract<sFieldModelRenderContext, sLCSTarget, p_workArea>());\n")
 endif()
 set(${output_var} "#include \"lagi/field_callback_boundary.h\"\n#include \"lagi/platform.h\"\n${src}" PARENT_SCOPE)
endfunction()

# The four existing A5 native callbacks have the same erased registration ABI
# as the two A7 callbacks already adapted in E.6H.18. Keep the pinned owner and
# handler, changing only how they are exposed to the common dispatcher.
function(lagi_adapt_existing_a5_model_registration relative_path input_text output_var)
 if(relative_path STREQUAL "field/field_a5/a5_exitTriggerEntity.cpp")
  set(context m34_modelCtx)
  set(owner sA5ExitTriggerEntity)
  set(task pThis)
  set(handler a5ExitTrigger_contextCallback)
  set(old [=[initFieldModelRenderContext(
        &pThis->m34_modelCtx,
        pThis,
        (void*)&a5ExitTrigger_contextCallback,]=])
 elseif(relative_path STREQUAL "field/field_a5/a5_sandfallEntity.cpp")
  set(context m14_modelCtx)
  set(owner sA5SandfallEntity)
  set(task p)
  set(handler a5SandfallEntity_discoveryCallback)
  set(old [=[initFieldModelRenderContext(&p->m14_modelCtx, p, (void*)&a5SandfallEntity_discoveryCallback,]=])
 elseif(relative_path STREQUAL "field/field_a5/a5_sandWorm.cpp")
  set(context m10C_modelCtx)
  set(owner sA5SandWorm)
  set(task pThis)
  set(handler a5_sandWorm_renderContextHook)
  set(old [=[initFieldModelRenderContext(
        &pThis->m10C_modelCtx,
        pThis,
        reinterpret_cast<void*>(&a5_sandWorm_renderContextHook),]=])
 elseif(relative_path STREQUAL "field/field_a5/a5_sceneryEntity.cpp")
  set(context m24_modelCtx)
  set(owner sA5SceneryEntity)
  set(task pThis)
  set(handler a5SceneryEntity_contextCallback)
  set(old [=[initFieldModelRenderContext(
        &pThis->m24_modelCtx,
        pThis,
        (void*)&a5SceneryEntity_contextCallback,]=])
 else()
  message(FATAL_ERROR "Unexpected existing native model registration: ${relative_path}")
 endif()
 set(new "initFieldModelRenderContext(&${task}->${context}, static_cast<p_workArea>(${task}),
        reinterpret_cast<void*>(lagi::field_callback::NativeModelThunk<s_workArea, sLCSTarget, ${owner}, sFieldModelRenderContext, &${handler}>::callback()),")
 lagi_field_callback_replace_exact("${input_text}" "${old}" "${new}"
    "${relative_path}/native-registration" src)
 set(${output_var} "#include \"lagi/native_model_callback.h\"\n${src}" PARENT_SCOPE)
endfunction()
