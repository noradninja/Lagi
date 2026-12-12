# Azel mutates the canonical body and shadow nodes in place. Its desktop
# vertex-buffer dirty bit is not the Vita immutable snapshot lifetime signal.
function(lagi_adapt_native_model_mutation input_text output_var)
  set(anchor [=[        pCmdDst++;
        pCmdA++;
        pCmdB++;
        pCmdC++;
    }
}

// 0600c0c4
static void morphDragonTraverseHierarchy]=])
  set(replacement [=[        pCmdDst++;
        pCmdA++;
        pCmdB++;
        pCmdC++;
    }
    // Mutation is complete. Retire only the producer's cached lookup;
    // already published immutable geometry retains its own lifetime.
    lagi::azel_bridge::retire_native_model(pDst);
}

// 0600c0c4
static void morphDragonTraverseHierarchy]=])
  string(FIND "${input_text}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Native dragon node mutation boundary changed")
  endif()
  string(LENGTH "${anchor}" length)
  math(EXPR next "${found}+${length}")
  string(SUBSTRING "${input_text}" ${next} -1 rest)
  string(FIND "${rest}" "${anchor}" duplicate)
  if(NOT duplicate LESS 0)
    message(FATAL_ERROR "Native dragon node mutation boundary duplicated")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source "${input_text}")
  set(${output_var} "#include \"lagi/lagi_render_bridge.h\"\n${source}" PARENT_SCOPE)
endfunction()
