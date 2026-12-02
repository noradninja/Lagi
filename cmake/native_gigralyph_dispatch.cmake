# Only the authored formation factory changes; the independent arena
# factory 060629FC must retain its existing environment implementation.
set(gigralyph_factory_old [=[    case 0x06054078:
        Unimplemented(); // BTL_A5_2_createFormation - creates 0x100 formation task + palette + enemy/env sub-tasks
        break;]=])
set(gigralyph_factory_new [=[    case 0x06054078:
        if (!lagiCreateGigralyphFormation(pParent,arg0,arg1))
            PDS_Log("[GarilGigralyph] formation allocation failed\n");
        break;]=])
string(REPLACE "${gigralyph_factory_old}" "" gigralyph_removed "${source_text}")
string(LENGTH "${source_text}" gigralyph_before)
string(LENGTH "${gigralyph_removed}" gigralyph_after)
string(LENGTH "${gigralyph_factory_old}" gigralyph_anchor_length)
math(EXPR gigralyph_count "(${gigralyph_before}-${gigralyph_after})/${gigralyph_anchor_length}")
if(NOT gigralyph_count EQUAL 1)
 message(FATAL_ERROR "Native Gigralyph factory boundary changed")
endif()
string(FIND "${source_text}" "case 0x060629fc:\n        Create_BTL_A5_2_env(pParent);" gigralyph_arena)
if(gigralyph_arena LESS 0)
 message(FATAL_ERROR "Native Gigralyph arena boundary changed")
endif()
string(PREPEND source_text "#include \"lagi/garil_gigralyph_factory.h\"\n")
string(REPLACE "${gigralyph_factory_old}" "${gigralyph_factory_new}" source_text "${source_text}")
