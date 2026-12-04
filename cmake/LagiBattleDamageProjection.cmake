# Preserve the original two-axis projection (A5_2 06065AAC..E4,
# MAIN06030CF6), not the duplicated horizontal scale in pinned Azel.
function(lagi_adapt_battle_damage_projection input_text output_var)
 set(text "${input_text}")
 set(old [=[        s16 projParam[2];
        s16 heightParam[2];
        getVdp1ProjectionParams(&projParam[0], &projParam[1]);
        heightParam[0] = projParam[0];
        heightParam[1] = projParam[1];

        pThis->m3A_projectedX = (s16)setDividend(projParam[0], viewPos->m0_X, viewPos->m8_Z);
        pThis->m3C_projectedY = (s16)setDividend(heightParam[0], viewPos->m4_Y, viewPos->m8_Z);]=])
 set(replacement [=[        s16 projParam[2];
        getVdp1ProjectionParams(&projParam[0], &projParam[1]);
        pThis->m3A_projectedX = (s16)setDividend(projParam[0], viewPos->m0_X, viewPos->m8_Z);
        pThis->m3C_projectedY = (s16)setDividend(projParam[1], viewPos->m4_Y, viewPos->m8_Z);]=])
 string(FIND "${text}" "${old}" found)
 if(found LESS 0)
  message(FATAL_ERROR "Native damage-display projection boundary changed")
 endif()
 string(REPLACE "${old}" "${replacement}" text "${text}")
 set(${output_var} "${text}" PARENT_SCOPE)
endfunction()
