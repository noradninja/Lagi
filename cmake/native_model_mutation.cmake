# Guard exact upstream mutation sites, including the two normal overloads.
function(lagi_native_model_mutation_replace input_text anchor replacement expected output_var)
  set(rest "${input_text}")
  set(count 0)
  string(LENGTH "${anchor}" length)
  while(1)
    string(FIND "${rest}" "${anchor}" found)
    if(found LESS 0)
      break()
    endif()
    math(EXPR count "${count}+1")
    math(EXPR next "${found}+${length}")
    string(SUBSTRING "${rest}" ${next} -1 rest)
  endwhile()
  if(NOT count EQUAL expected)
    message(FATAL_ERROR "Native model mutation site changed: ${anchor} (${count}, expected ${expected})")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source "${input_text}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()

# Azel mutates canonical body and shadow nodes in place, even when the menu
# cursor is stationary. Detect actual changed values at the existing writes;
# do not skip native pose/palette work or scan the geometry a second time.
function(lagi_adapt_native_model_mutation input_text output_var)
  set(source "${input_text}")
  foreach(type IN ITEMS sVec3_S16_12_4 sProcessed3dModel::sQuadExtra)
    set(signature "static void morphDragonNormals(std::vector<${type}>& pDst, const std::vector<${type}>& pA, const std::vector<${type}>& pB, const std::vector<${type}>& pC, s32 count)")
    string(REPLACE "s32 count)" "s32 count, bool& changed)" replacement "${signature}")
    lagi_native_model_mutation_replace("${source}" "${signature}" "${replacement}" 1 source)
  endforeach()
  # Compare the final stored integer, not an intermediate blend or cursor.
  set(anchor "pDst[i][j] = (s16)(result >> 14);")
  lagi_native_model_mutation_replace("${source}" "${anchor}"
    "changed |= pDst[i][j] != (s16)(result >> 14);\n            ${anchor}" 1 source)
  set(anchor "pDst[i].m0_normals[j] = (s16)(result >> 14);")
  lagi_native_model_mutation_replace("${source}" "${anchor}"
    "changed |= pDst[i].m0_normals[j] != (s16)(result >> 14);\n                ${anchor}" 2 source)
  set(anchor "pDst[i].m6_colors[j] = (s16)(result >> 14);")
  lagi_native_model_mutation_replace("${source}" "${anchor}"
    "changed |= pDst[i].m6_colors[j] != (u16)(s16)(result >> 14);\n                    ${anchor}" 1 source)
  set(anchor "    pDst->m0_radius = (u32)(s32)blendedScale;")
  lagi_native_model_mutation_replace("${source}" "${anchor}"
    "    bool changed = (s32)pDst->m0_radius != (s32)blendedScale;\n${anchor}" 1 source)
  set(anchor "morphDragonNormals(pDst->m8_vertices, pA->m8_vertices, pB->m8_vertices, pC->m8_vertices, pDst->m4_numVertices * 3);")
  string(REPLACE " * 3);" " * 3, changed);" replacement "${anchor}")
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  foreach(count IN ITEMS 4 8 1)
    set(anchor "morphDragonNormals(pCmdDst->m14_extraData, pCmdA->m14_extraData, pCmdB->m14_extraData, pCmdC->m14_extraData, ${count});")
    string(REPLACE "${count});" "${count}, changed);" replacement "${anchor}")
    lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  endforeach()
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
    if (changed)
        lagi::azel_bridge::retire_native_model(pDst);
}

// 0600c0c4
static void morphDragonTraverseHierarchy]=])
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  # Compare final native RGB555 words against canonical VRAM, not cursor state.
  # Preserve every native store and publish the entire corrected byte range
  # whenever any word differs (including bit 15 or the last palette word).
  set(anchor [=[void morphDragonTexture(u16* dest, u16* pA, u16* pB, u16* pC, s32 count)
{
    for (int i = 0; i < count * 16; i++) {]=])
  set(replacement [=[static bool morphDragonTextureChanged(u16* dest, u16* pA, u16* pB, u16* pC, s32 count)
{
    bool paletteChanged = false;
    for (int i = 0; i < count * 16; i++) {]=])
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  set(anchor [=[        WRITE_BE_U16(&dest[i], ((blue >> 16) & 0x7c00) | ((green >> 16) & 0x3e0) | ((red >> 16) & 0x1f) | 0x8000);
    }
}]=])
  set(replacement [=[        const u16 next = ((blue >> 16) & 0x7c00) | ((green >> 16) & 0x3e0) | ((red >> 16) & 0x1f) | 0x8000;
        paletteChanged |= READ_BE_U16(&dest[i]) != next;
        WRITE_BE_U16(&dest[i], next);
    }
    return paletteChanged;
}]=])
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  set(anchor [=[    morphDragonTexture(
]=])
  set(replacement [=[    const bool paletteChanged = morphDragonTextureChanged(
]=])
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  set(anchor [=[    invalidateVdp1TextureRange(0x25C12000 + pOutput->m6_textureOffset * 8, pDragonData3->m0_numMCBEntries * 16);]=])
  set(replacement [=[    if (paletteChanged)
        invalidateVdp1TextureRange(0x25C12000 + pOutput->m6_textureOffset * 8, pDragonData3->m0_numMCBEntries * 16 * sizeof(u16));]=])
  lagi_native_model_mutation_replace("${source}" "${anchor}" "${replacement}" 1 source)
  set(${output_var} "#include \"lagi/lagi_render_bridge.h\"\n${source}" PARENT_SCOPE)
endfunction()
