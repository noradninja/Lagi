# Event-only instrumentation for the five Gigra/Gigralyph COMMON meter rows.
# Preserve the original lifetime, projection, color and packet ordering.
function(lagi_adapt_garil_meter_trace input_text output_var)
 set(text "${input_text}")
 set(refresh [=[        if (pThis->m31 & 2)
        {
            pThis->m20 = FP_Div(fixedPoint::fromInteger(*pThis->m24) - pThis->m1C, fixedPoint::fromInteger(24));]=])
 set(refresh_new [=[        if (pThis->m31 & 2)
        {
            if (pThis->m2C_entryIndex >= 23 && pThis->m2C_entryIndex <= 27)
                lagi::platform::logging::writef("[GarilMeter] refresh entry=%d hp=%d displayed=%d flags=%02X\n",
                    int(pThis->m2C_entryIndex), int(*pThis->m24), int(pThis->m1C.toInteger()), unsigned(pThis->m31));
            pThis->m20 = FP_Div(fixedPoint::fromInteger(*pThis->m24) - pThis->m1C, fixedPoint::fromInteger(24));]=])
 set(draw [=[        int tempValue = pThis->m1C.toInteger();]=])
 set(draw_new [=[        if (pThis->m30 == 0 && pThis->m2A == 29 && pThis->m2C_entryIndex >= 23 && pThis->m2C_entryIndex <= 27)
            lagi::platform::logging::writef("[GarilMeter] draw entry=%d xy=%d,%d z=%d width=%d displayed=%d mode=%u flags=%02X\n",
                int(pThis->m2C_entryIndex), int(projectedPosition[0].asS32()), int(projectedPosition[1].asS32()),
                int(projectedPosition[2].asS32()), int(pThis->m2E_width), int(pThis->m1C.toInteger()),
                unsigned(pThis->m30), unsigned(pThis->m31));
        int tempValue = pThis->m1C.toInteger();]=])
 set(factory [=[    return pNewTask;
}]=])
 set(factory_new [=[    if (pNewTask->m2C_entryIndex >= 23 && pNewTask->m2C_entryIndex <= 27)
        lagi::platform::logging::writef("[GarilMeter] create entry=%d hp=%d width=%d timer=%d\n",
            int(pNewTask->m2C_entryIndex), int(*arg2), int(pNewTask->m2E_width), int(pNewTask->m2A));
    return pNewTask;
}]=])
 foreach(site refresh draw factory)
  string(FIND "${text}" "${${site}}" found)
  if(found LESS 0)
   message(FATAL_ERROR "Garil meter trace ${site} boundary changed")
  endif()
  string(REPLACE "${${site}}" "${${site}_new}" text "${text}")
 endforeach()
 set(${output_var} "#include \"lagi/platform.h\"\n${text}" PARENT_SCOPE)
endfunction()
