# Keep Azel's coordinate functions, scroll adjustment and VDP1 draw.
# The original flattened plane subscript crosses a std::array boundary.
# Its right-edge path also overwrites corner 0 and can leave 3 unset.
set(horizon_old [=[    s8 coeffIdx = (s8)(gRotationPassState.m0_planeIndex * 2 + (s32)vdp2Controls.m0_doubleBufferIndex);
    sCoefficientTableData& coeff = gCoefficientTables[0][coeffIdx];]=])
set(horizon_new [=[    const auto plane=unsigned(gRotationPassState.m0_planeIndex);
    const auto bank=unsigned(vdp2Controls.m0_doubleBufferIndex);
    if (plane>=gCoefficientTables.size() || bank>=gCoefficientTables[plane].size()) return;
    auto& coeff=gCoefficientTables[plane][bank];]=])
string(REPLACE "${horizon_old}" "${horizon_new}" source_text "${source_text}")
string(FIND "${source_text}" "    s32 maxDist = screenHeight + 8;" clip_start)
string(FIND "${source_text}" "        drawGaugeVdp1(0xC0, gaugeQuad," clip_end)
string(FIND "${source_text}" "${horizon_new}" plane_start)
if(plane_start LESS 0 OR clip_start LESS plane_start OR clip_end LESS clip_start)
 message(FATAL_ERROR "Field horizon source changed")
endif()
string(SUBSTRING "${source_text}" 0 ${clip_start} horizon_prefix)
string(SUBSTRING "${source_text}" ${clip_end} -1 horizon_suffix)
set(horizon_clip [=[    std::array<sVec2_S16,4> gaugeQuad{};
    if (lagi::clipFieldHorizon(gaugeQuad,screenHeight,coeff.m58,coeff.m5C,
            [&](int x){ return horizonScreenY(coeff,screenHeight,x,adjustedScroll); },
            [&](int y){ return horizonScreenX(coeff,y,adjustedScroll); }))
    {
]=])
set(source_text "#include \"lagi/field_horizon_clip.h\"\n${horizon_prefix}${horizon_clip}${horizon_suffix}")
# Preserve SH-2 word wrapping for large signed coefficient products.
string(REPLACE "((scrollValue + 100) * 0x10000" "((u32(scrollValue) + 100u) * 0x10000u" source_text "${source_text}")
string(REPLACE "coeff.m5C * xPos" "u32(coeff.m5C) * xPos" source_text "${source_text}")
string(REPLACE "coeff.m58 * yPos" "u32(coeff.m58) * yPos" source_text "${source_text}")
