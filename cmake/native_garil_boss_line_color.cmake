# Only BTL_A5_2: restore original producer and register writes. Upstream
# sources remain unchanged. The Neptune consumer is a separate checkpoint.
function(garil_line_replace old new)
  string(REPLACE "${old}" "" removed "${source_text}")
  string(LENGTH "${source_text}" before)
  string(LENGTH "${removed}" after)
  string(LENGTH "${old}" length)
  math(EXPR count "(${before}-${after})/${length}")
  if(NOT count EQUAL 1)
    message(FATAL_ERROR "Garil boss line-color anchor changed: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" source_text "${source_text}")
  set(source_text "${source_text}" PARENT_SCOPE)
endfunction()
set(old [=[    s32 count = 0x1A8;
    for (int i = 0; i < 0x1A8; i++)
    {
        if ((s32)table[i] >= 0)
        {
            s32 horizon = 0x143 - (0x1A8 - i);
            if (!alphaTable.isNull())
            {
                for (int j = 0x1A8 - i; j > 0; j--)
                {
                    s8 alpha = readSaturnS8(alphaTable + 0x200 + j - 1);
                    table[i + (0x1A8 - i - j)] = (table[i + (0x1A8 - i - j)] & 0x80FFFFFF) | ((u32)(u8)alpha << 24);
                }
            }
            return horizon;
        }
    }
    return 0x143;]=])
set(new [=[    return lagi::garilApplyGroundLineColor(
        [&](unsigned i){return static_cast<u32>(table[i].asS32());},
        [&](unsigned i,u32 word){table[i].m_value=lagi::formationSignedBits(word);},
        [&](unsigned i){return static_cast<u8>(readSaturnS8(alphaTable+i));},
        !alphaTable.isNull());]=])
garil_line_replace("${old}" "${new}")
set(old [=[    for (int i = 0; i < 0x1A8; i++)
    {
        if ((s32)table[i] < 0)
        {
            if (alphaTable.isNull()) return;
            for (int j = i; j > 0; j--)
            {
                s8 alpha = readSaturnS8(alphaTable + 0x200 + j);
                table[j] = (table[j] & 0x80FFFFFF) | ((u32)(u8)alpha << 24);
            }
            return;
        }
    }]=])
set(new [=[    lagi::garilApplySkyLineColor(
        [&](unsigned i){return static_cast<u32>(table[i].asS32());},
        [&](unsigned i,u32 word){table[i].m_value=lagi::formationSignedBits(word);},
        [&](unsigned i){return static_cast<u8>(readSaturnS8(alphaTable+i));},
        !alphaTable.isNull());]=])
garil_line_replace("${old}" "${new}")
garil_line_replace("        m43_BKEN, 1,\n" "")
garil_line_replace("    setupRGB0(rgb0Setup);" "    setupRGB0(rgb0Setup);\n    // MAIN06034094: RBG0 LNCLEN bit4, not back screen enable.\n    vdp2Controls.m4_pendingVdp2Regs->mE8_LNCLEN |= 0x10;\n    vdp2Controls.m_isDirty = 1;")
# The two identical unsupported configuration entries have distinct anchors.
foreach(suffix IN ITEMS "" "2")
  set(old "    static const sLayerConfig rotationParams${suffix}[] = {\n        m28_RxKDE, 1,\n")
  set(new "    static const sLayerConfig rotationParams${suffix}[] = {\n")
  garil_line_replace("${old}" "${new}")
endforeach()
garil_line_replace("    setupRotationParams2(rotationParams2);" "    setupRotationParams2(rotationParams2);\n    // MAIN060342D0/06034432: coefficient line-color enables A/B.\n    vdp2Controls.m4_pendingVdp2Regs->mB4_KTCTL |= 0x1010;\n    vdp2Controls.m_isDirty = 1;")
# Original BTL_A5_2 06062308/06062424 writes palette bank 6 (byte C00).
# SCRBTLA5.PNB page A uses bank 6 throughout; do not overwrite bank 0.
garil_line_replace("getSaturnPtr(0x060b09d8), getVdp2Cram(0x000), 0x200, 0"
    "getSaturnPtr(0x060b09d8), getVdp2Cram(0xC00), 0x200, 0")
string(PREPEND source_text "#include \"lagi/garil_boss_line_color.h\"\n#include \"lagi/native_formation_motion.h\"\n")

# Audit actual direct line/back-screen stores; coefficient source tables are
# ordinary RAM and are marked only when the deferred DMA writes native VRAM.
string(PREPEND source_text "#include \"lagi/vdp2_dirty_audit.h\"\n")
garil_line_replace("    *(u16*)getVdp2Vram(0x2A400) = 0x400;"
    "    *(u16*)getVdp2Vram(0x2A400) = 0x400;\n    lagi::vdp2_dirty::markDestination(getVdp2Vram(0x2A400), 2);")
garil_line_replace("    *(u16*)getVdp2Vram(0x2A600) = 0x0000;"
    "    *(u16*)getVdp2Vram(0x2A600) = 0x0000;\n    lagi::vdp2_dirty::markDestination(getVdp2Vram(0x2A600), 2);")
