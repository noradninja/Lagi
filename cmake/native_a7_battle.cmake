# Adapt the pinned overlay, preserving the upstream entry reader and PRG ownership.
if(relative_path MATCHES "_data[.]cpp$")
  set(source_text "struct s_workAreaCopy;\nvoid lagiA7Formation(s_workAreaCopy*,unsigned);\n${source_text}")
  string(REPLACE "        BTL_A7_createFormation(pParent, arg0);"
    [=[
    case 0x060587ac:
    case 0x06059d14:
    case 0x0605b566:
    case 0x06054250:
        lagiA7Formation(pParent, Func.m_offset);]=] source_text "${source_text}")
  string(FIND "${source_text}" "lagiA7Formation(pParent" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "A7 formation dispatcher changed")
  endif()
  return()
endif()

string(REPLACE "#include \"battle/battleOverlay.h\"" "#include \"battle/battleOverlay.h\"\n#include \"lagi/platform.h\"\n#include \"battle/battleGrid.h\"" source_text "${source_text}")

# The three original setup functions use the same plane services. Select
# palette, files and map pointers by the map callback, independently of actors.
string(REPLACE "static void BTL_A7_env0_Init(sVdp2PlaneTask* pThis)"
  "static void lagiA7DrawWater(sVdp2PlaneTask*);\nstatic void lagiA7Planes(sVdp2PlaneTask* pThis, int map)" source_text "${source_text}")
string(REPLACE "    asyncDmaCopy(g_BTL_A7->getSaturnPtr(0x060a9d38)"
[=[    if (!pThis->m78_ptr) { pThis->getTask()->markFinished(); return; }
    auto copyPalette=[](u32 address, int destination, int count){
        asyncDmaCopy(g_BTL_A7->getSaturnPtr(address), getVdp2Cram(destination), count, 0);
    };
    if (map==2) {
        copyPalette(0x060a8f44,0x800,0x20);
        copyPalette(0x060a8f84,0xa00,0x200);
        copyPalette(0x060a9184,0xc00,0x200);
    } else if (map==1) {
        copyPalette(0x060a95ac,0xa00,0x20);
        copyPalette(0x060a95cc,0xc00,0x200);
        copyPalette(0x060a97cc,0x2a0,0x20);
        copyPalette(0x060a97ec,0x140,0x20);
    } else {
    asyncDmaCopy(g_BTL_A7->getSaturnPtr(0x060a9d38)]=] source_text "${source_text}")
# The PRG layer commands use the same enum numbers as Azel VDP2.h.
string(FIND "${source_text}" "    static const sLayerConfig nbg0Setup" start)
string(FIND "${source_text}" "    loadFile(\"FNS_A7_1.SCB\"" stop)
if(start LESS 0 OR stop LESS start)
  message(FATAL_ERROR "A7 VDP2 layer setup changed")
endif()
string(SUBSTRING "${source_text}" 0 ${start} before)
string(SUBSTRING "${source_text}" ${stop} -1 after)
set(layers [=[    }
    auto apply=[](u32 address, void (*setup)(const sLayerConfig*)) {
        sLayerConfig table[14]{};
        auto ptr=g_BTL_A7->getSaturnPtr(address);
        for (int i=0;i<13;++i) {
            const auto command=readSaturnU32(ptr+i*8);
            if (!command) { setup(table); return; }
            table[i]={static_cast<eVdp2LayerConfig>(command),readSaturnU32(ptr+i*8+4)};
        }
    };
    apply(map==2 ? 0x060a8ca0 : map==1 ? 0x060a8cfc : 0x060a9d58,setupNBG0);
    apply(map ? 0x060a8e60 : 0x060a9e34,setupRGB0);
    apply(map ? 0x060a8eb4 : 0x060a9e88,setupRotationParams);
    apply(map ? 0x060a8ec0 : 0x060a9e9c,setupRotationParams2);
]=])
set(source_text "${before}${layers}${after}")
foreach(prefix FNS FRS)
  foreach(ext SCB PNB)
    set(base "${prefix}_A7_")
    string(REPLACE "\"${base}1.${ext}\"" "map==2 ? \"${base}0.${ext}\" : map==1 ? \"${base}2.${ext}\" : \"${base}1.${ext}\"" source_text "${source_text}")
  endforeach()
endforeach()
string(REPLACE "0x060a9db4" "map==2 ? 0x060a8d60 : map==1 ? 0x060a8de0 : 0x060a9db4" source_text "${source_text}")
string(REPLACE "0x060a9df4" "map==2 ? 0x060a8da0 : map==1 ? 0x060a8e20 : 0x060a9df4" source_text "${source_text}")
string(REGEX REPLACE "    Unimplemented\\(\\); // cinematic bar table[^\n]*" "}\nstatic void BTL_A7_env0_Init(sVdp2PlaneTask* pThis) {\n    lagiA7Planes(pThis,0);" source_text "${source_text}")
foreach(i 1 2)
  math(EXPR suffix "${i}+1")
  string(REGEX REPLACE "    Unimplemented\\(\\); // same VDP2 init pattern[^\n]*FNS_A7_${suffix}[^\n]*" "    lagiA7Planes(pThis,${i});" source_text "${source_text}")
endforeach()
string(REGEX REPLACE "    Unimplemented\\(\\); // VDP2 rotation scroll draw[^\n]*" "    lagiA7DrawWater(pThis);" source_text "${source_text}")
if(source_text MATCHES "Unimplemented" OR NOT source_text MATCHES "static void lagiA7Planes")
  message(FATAL_ERROR "Review A7 arena setup changes")
endif()

# Battle uses +7C for line data. The field +50 union holds battle colors.
string(REPLACE "pThis->m78_ptr" "pThis->m7C_lineScrollParams.m0_buffer" source_text "${source_text}")
set(water [=[    auto& rows=pThis->m7C_lineScrollParams;
    // 06056D8C / 060565B0 / 06055D00, in callback order.
    pThis->m40_waveSpeed=map==2 ? 0x5c390 : 0xd5a6;
    pThis->m44_waveFreq=map==2 ? -0x1eb8448 : 0x6e5d4d;
    pThis->m48=map==2 ? -0xccd : 0xa3a;
    rows.m4_phaseSpeed=map==2 ? 0x1ef27 : map==1 ? 0x1e572 : 0x2d81f;
    rows.m8_freqPerLine=map==2 ? -0x5b031 : map==1 ? 0xda764 : 0x9abcd0;
    rows.mC_zoomAmplitude=map==2 ? 0x7fec : map==1 ? 0x4a31 : 0xf58;
    rows.m10_scrollBaseSpeed=map==2 ? 0x20000 : map==1 ? -0x60000 : 0;
    rows.m14_scrollIncPerLine=map==2 ? -0x72830 : map==1 ? 0x6c1cc : 0xb6628;
    rows.m18_phaseAccum=rows.m1C_scrollBaseAccum=0;
    auto* buf=static_cast<s32*>(rows.m0_buffer);
    for (int y=0;y<224;++y) {
        buf[3*y]=0;
        buf[3*y+1]=y*0x10000;
        buf[3*y+2]=0x10000;
    }
    updateWaveDistortionParams(&rows);
    drawCinematicBar(1);
    // The supplied program calls its common environment-light/clip service
    // at 060571FC, 060569F8 and 06056128. Reuse the already-linked service.
    // No new shading, light constants, or encounter-specific behavior.
    const u32 lightRecord=map==2 ? 0x060a8ec4 : map==1 ? 0x060a8f04 : 0x060a9ea0;
    auto* grid=gBattleManager->m10_battleOverlay->m8_gridTask;
    if(grid) {
        sVdp2PlaneTask_InitVdp2Sub4(g_BTL_A7->getSaturnPtr(lightRecord));
        lagi::platform::logging::writef("[BattleEnvironmentLight] map=%d record=%08X rgb=%06X falloff=%06X,%06X,%06X angles=%08X,%08X near=%08X far=%08X\n",
            map,unsigned(lightRecord),unsigned(s_RGB8::fromVector(grid->m1CC_lightColor).toU32()),
            unsigned(s_RGB8::fromVector(grid->m1E4_lightFalloff0).toU32()),
            unsigned(s_RGB8::fromVector(grid->m1FC_lightFalloff1).toU32()),
            unsigned(s_RGB8::fromVector(grid->m208_lightFalloff2).toU32()),
            unsigned(grid->m280_lightAngle1.asS32()),unsigned(grid->m284_lightAngle2.asS32()),
            unsigned(graphicEngineStatus.m405C.m10_nearClipDistance.asS32()),
            unsigned(graphicEngineStatus.m405C.m14_farClipDistance.asS32()));
    } else {
        lagi::platform::logging::writef("[BattleEnvironmentLight] map=%d record=%08X rejected=missing-grid\n",map,unsigned(lightRecord));
    }]=])
string(REPLACE "    pThis->m44_waveFreq = 0x6E5D4D;" "${water}" source_text "${source_text}")
string(REPLACE "    pThis->m34 = 0;" [=[    auto& rows=pThis->m7C_lineScrollParams;
    if (!rows.m0_buffer) return;
    auto& regs=vdp2Controls.m20_registers;
    regs[0].m108_CCRNA=regs[1].m108_CCRNA=
        (vdp2Controls.m4_pendingVdp2Regs->m108_CCRNA&0xffe0)|(pThis->m54&31);
    updateWaveDistortionParams(&rows);
    drawCinematicBar(1);]=] source_text "${source_text}")

# Reuse the common A7 two-pass battle draw only, without enabling the boss.
set(water_path "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A7/BTL_A7_2_env.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${water_path}")
file(READ "${water_path}" water_draw)
string(FIND "${water_draw}" "static void BTL_A7_2_env_Draw(" start)
string(FIND "${water_draw}" "// 0605830a" stop)
if(start LESS 0 OR stop LESS_EQUAL start OR NOT source_text MATCHES "rows.m14_scrollIncPerLine")
  message(FATAL_ERROR "Review A7 water setup and draw boundaries")
endif()
math(EXPR length "${stop}-${start}")
string(SUBSTRING "${water_draw}" ${start} ${length} water_draw)
string(REPLACE "BTL_A7_2_env_DrawRotationPass0(pThis);" "vdp2SetupRotationPass(pThis);" water_draw "${water_draw}")
string(REPLACE "BTL_A7_2_env_Draw(" "lagiA7DrawWater(" water_draw "${water_draw}")
string(REPLACE "pThis->m34 = computeRotationScrollOffset();" "pThis->m34 = computeRotationScrollOffset();\n    vdp2ApplyWaveDistortion(pThis);" water_draw "${water_draw}")
string(APPEND source_text "\n${water_draw}")
