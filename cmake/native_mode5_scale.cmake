# MAIN 06021478..7C selects 06022FD8 for mode-5 scaling.
function(lagi_adapt_native_mode5_scale input_text output_var)
  set(begin_anchor "void modelMode5_scale(s_3dModel* p3dModel)\n{")
  set(end_anchor "\nvoid modelMode3_position(")
  string(FIND "${input_text}" "${begin_anchor}" begin)
  string(FIND "${input_text}" "${end_anchor}" end)
  if(begin LESS 0 OR end LESS begin)
    message(FATAL_ERROR "Native mode-5 scale callback boundary changed")
  endif()
  math(EXPR length "${end}-${begin}")
  string(SUBSTRING "${input_text}" ${begin} ${length} old)
  if(NOT old MATCHES "m2C_poseData\\[0\\]" OR NOT old MATCHES "m8_trackHeader\\[0\\]")
    message(FATAL_ERROR "Native mode-5 scale callback requires review")
  endif()
  set(replacement [=[void modelMode5_scale(s_3dModel* p3dModel)
{
    const auto frame = p3dModel->m10_currentAnimationFrame;
    const auto* animation = p3dModel->m30_pCurrentAnimation;
    const bool sample = (frame & 3u) == 0;
    const bool next = sample && frame + 1 < animation->m4_numFrames;
    // MAIN 06022D86 advances all bone scales on noninitial frames.
    // 06023032..72 stores the first sample of tracks 6..8 for every bone.
    // 06023082..CE stores the quarter-step for every bone (two SHARs).
    for (unsigned bone = 0; bone < p3dModel->m12_numBones; ++bone)
    {
        auto& pose = p3dModel->m2C_poseData[bone];
        const auto& track = animation->m8_trackHeader[bone];
        for (unsigned axis = 0; axis < 3; ++axis)
        {
            const unsigned index = 6 + axis;
            if (frame == 0)
                pose.m18_scale[axis] = stepAnimationTrack(pose.m48[index], track.m14_trackData[index], track.m0_tracksLength[index]);
            else
                pose.m18_scale[axis] += pose.m3C_halfScale[axis];
            if (next)
                pose.m3C_halfScale[axis] = stepAnimationTrack(pose.m48[index], track.m14_trackData[index], track.m0_tracksLength[index]) >> 2;
        }
    }
}
]=])
  string(REPLACE "${old}" "${replacement}" source "${input_text}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
