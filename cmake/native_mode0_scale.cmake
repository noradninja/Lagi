# MAIN 0602136A installs 060220B8 as mode-0 scale callback (+28).
# Keep the original Azel animation clock and pose/draw ownership.
function(lagi_adapt_native_mode0_scale input_text output_var)
  set(anchor [=[void modelMode0_scale(s_3dModel*)
{
    PDS_unimplemented("modelMode0_scale");
}]=])
  set(replacement [=[void modelMode0_scale(s_3dModel* model)
{
    // 060220B8: signed full-frame samples, tracks 6..8, SHLL2 twice.
    const auto frame=model->m10_currentAnimationFrame;
    for(unsigned bone=0;bone<model->m12_numBones;++bone){
        const auto& tracks=model->m30_pCurrentAnimation->m8_trackHeader[bone].m14_trackData;
        auto& scale=model->m2C_poseData[bone].m18_scale;
        for(unsigned axis=0;axis<3;++axis)
            scale[axis]=static_cast<s32>(tracks[6+axis][frame])*16;
    }
}]=])
  string(FIND "${input_text}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Native mode-0 scale callback boundary changed")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source "${input_text}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
