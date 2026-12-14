# MAIN 0602265A and 06022762: root flag 4 seeds translation from tracks
# 0..2 instead of the default pose on frame zero, in modes 4 and 5.
function(lagi_adapt_native_animation_root input output)
 set(text "${input}")
 foreach(mode IN ITEMS 4 5)
  if(mode EQUAL 4)
   set(old [=[        if (p3dModel->m8 & 4)
        {
            assert(0);
        }]=])
   set(pose rootPoseData)
  else()
   set(old [=[        else if (pDragonStateData1->m8 & 4)
        {
            //6022762
            assert(0);
        }]=])
   set(pose r14_pPoseData)
  endif()
  string(FIND "${text}" "${old}" first)
  string(FIND "${text}" "${old}" last REVERSE)
  if(first LESS 0 OR NOT first EQUAL last)
   message(FATAL_ERROR "Native mode ${mode} root flag boundary changed")
  endif()
  string(REPLACE "            assert(0);" "            for (unsigned axis = 0; axis < 3; ++axis)\n                ${pose}.m0_translation[axis] = stepAnimationTrack(${pose}.m48[axis], r13.m14_trackData[axis], r13.m0_tracksLength[axis]);" replacement "${old}")
  string(REPLACE "${old}" "${replacement}" text "${text}")
 endforeach()
 # Both native root callbacks skip the look-ahead when frame >= count-1.
 set(old "if (p3dModel->m30_pCurrentAnimation->m4_numFrames - 1 >= p3dModel->m10_currentAnimationFrame)")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native mode 4 root look-ahead boundary changed")
 endif()
 string(REPLACE "${old}" "if (p3dModel->m30_pCurrentAnimation->m4_numFrames - 1 > p3dModel->m10_currentAnimationFrame)" text "${text}")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
