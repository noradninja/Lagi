# Trace the shared camera task; valid waypoint behavior is unchanged.
function(lagi_adapt_camera_audit input_text output_var)
 set(src "${input_text}")
 set(key [=[    m34 = &(*m4)[m30];]=])
 set(key_new [=[    if (!m4 || m30 < 0 || static_cast<size_t>(m30) >= m4->size() || !m14) {
        lagi::platform::logging::writef("[FieldCamera] task=%p stage=invalid-key index=%d\n", static_cast<void*>(this), int(m30));
        return -1;
    }
    m34 = &(*m4)[m30];
    lagi::platform::logging::writef("[FieldCamera] task=%p stage=key index=%d ticks=%u\n",
        static_cast<void*>(this), int(m30), unsigned(m34->m0));]=])
 set(first [=[        pThis->m2C = pThis->UpdateSub0();
        if (pThis->m18)]=])
 set(first_new [=[        pThis->m2C = pThis->UpdateSub0();
        if (pThis->m2C < 0) return;
        lagi::platform::logging::writef("[FieldCamera] task=%p stage=tracking target=%p\n",
            static_cast<void*>(pThis), static_cast<void*>(pThis->m18 ? pThis->m18 : pThis->m14));
        if (pThis->m18)]=])
 set(finish [=[            endCutsceneTask(pThis);]=])
 set(finish_new [=[            lagi::platform::logging::writef("[FieldCamera] task=%p stage=end ticks=%d index=%d\n",
                static_cast<void*>(pThis), int(pThis->m4C), int(pThis->m30));
            endCutsceneTask(pThis);]=])
 set(draw [=[    s_scriptData2* pData = &(*pThis->m4)[pThis->m30];]=])
 set(draw_new [=[    if (!pThis->m4 || pThis->m30 < 0 || static_cast<size_t>(pThis->m30) >= pThis->m4->size()) return;
    s_scriptData2* pData = &(*pThis->m4)[pThis->m30];]=])
 set(request [=[    r14->m80 = r4;]=])
 set(request_new [=[    lagi::platform::logging::writef("[FieldCamera] stage=request keys=%u target=%p tracking=%p existing=%p storage=%p\n",
        unsigned(r11.size()), static_cast<void*>(r7), static_cast<void*>(r14->m78),
        static_cast<void*>(r14->m48_cutsceneTask), static_cast<void*>(r14->m8C));
    r14->m80 = r4;]=])
 set(reuse [=[        startCutsceneCameraTracking(&r14->m78->m3C, r7);]=])
 set(reuse_new [=[        if(!r7) {
            lagi::platform::logging::writef("[FieldCamera] stage=rejected reason=missing-reuse-target\n");
            return;
        }
        lagi::platform::logging::writef("[FieldCamera] stage=reuse task=%p\n", static_cast<void*>(r14->m78));
        startCutsceneCameraTracking(&r14->m78->m3C, r7);]=])
 set(path [=[    if (r11.size() == 0)
        return;

    copyCameraWaypoints(r11, *r14->m8C);

    if (r7 == NULL)
        return;]=])
 set(path_new [=[    if (r11.size() == 0) {
        lagi::platform::logging::writef("[FieldCamera] stage=rejected reason=empty-path\n");
        return;
    }
    if (!r14->m8C) {
        lagi::platform::logging::writef("[FieldCamera] stage=rejected reason=missing-storage\n");
        return;
    }
    copyCameraWaypoints(r11, *r14->m8C);
    if (r7 == NULL) {
        lagi::platform::logging::writef("[FieldCamera] stage=rejected reason=missing-target\n");
        return;
    }]=])
 set(create [=[    s_cutsceneTask3* pNewTask = createSiblingTask<s_cutsceneTask3>(r4);]=])
 set(create_new [=[    s_cutsceneTask3* pNewTask = createSiblingTask<s_cutsceneTask3>(r4);
    if (!pNewTask) {
        lagi::platform::logging::writef("[FieldCamera] stage=rejected reason=allocation\n");
        return;
    }
    lagi::platform::logging::writef("[FieldCamera] task=%p stage=create keys=%u\n",
        static_cast<void*>(pNewTask), unsigned(r11.size()));]=])
 foreach(site key first finish draw request reuse path create)
    string(FIND "${src}" "${${site}}" found)
    if(found LESS 0)
      message(FATAL_ERROR "Shared camera audit ${site} boundary changed")
    endif()
    string(REPLACE "${${site}}" "${${site}_new}" src "${src}")
 endforeach()
 set(${output_var} "#include \"lagi/platform.h\"\n${src}" PARENT_SCOPE)
endfunction()
