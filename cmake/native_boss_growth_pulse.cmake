function(lagi_replace_growth_pulse_anchor anchor replacement)
 string(REPLACE "${anchor}" "" removed "${source_text}")
 string(LENGTH "${source_text}" before)
 string(LENGTH "${removed}" after)
 string(LENGTH "${anchor}" length)
 math(EXPR count "(${before}-${after})/${length}")
 if(NOT count EQUAL 1)
  message(FATAL_ERROR "Native growth pulse boundary changed: ${anchor}")
 endif()
 string(REPLACE "${anchor}" "${replacement}" source_text "${source_text}")
 set(source_text "${source_text}" PARENT_SCOPE)
endfunction()
string(PREPEND source_text "#include \"lagi/garil_boss_growth_pulse.h\"\n")
lagi_replace_growth_pulse_anchor([=[                    case 3:
                        assert(0);]=] [=[                    case 3:
                        pThis->m210 = lagi::bossGrowthPulseReturnTicks(static_cast<u8>(pThis->m244[3]));
                        break;]=])
lagi_replace_growth_pulse_anchor([=[        const sVec3_FP start = pThis->m20C ? effectColor : grid->m1F0;
        const sVec3_FP finish = pThis->m20C ? grid->m1F0 : effectColor;]=] [=[        // The growth channel follows 0609F0FC/0609F12E. Leave the
        // existing ordinary status-light envelope unchanged.
        const bool effectFirst = currentIndex==3 ? lagi::bossGrowthPulseEffectFirst(pThis->m20C) : pThis->m20C!=0;
        const sVec3_FP start = effectFirst ? effectColor : grid->m1F0;
        const sVec3_FP finish = effectFirst ? grid->m1F0 : effectColor;]=])
