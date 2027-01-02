cmake_minimum_required(VERSION 3.10)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
 if(DEFINED ENV{VITASDK})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "VitaSDK toolchain")
 else()
  message(FATAL_ERROR "VITASDK is not set.")
 endif()
endif()
project(Lagi LANGUAGES C CXX)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Lagi")
set(VITA_TITLEID "LAGI00001")
set(VITA_VERSION "00.40")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LAGI_FORBIDDEN_ZONE "Enable native WORLD Forbidden Zone field 4" OFF)
option(LAGI_STOCHASTIC_FILTER "Use SGX stochastic filter for UI and Cinepak" ON)
option(LAGI_DITHER_LOOKUP "Use a repeating FP16 offset texture instead of screen parity arithmetic" ON)
option(LAGI_FULLRES "Render native Vita gameplay/movie modes at 960x544 (test only)" ON)
option(LAGI_AZEL_PROBE "Compile an Azel source portability probe" ON)
option(LAGI_AZEL_RUINS_LINK_TRIM "Temporarily discard unreachable Azel code for Ruins bring-up" ON)
option(LAGI_BATTLE_NATIVE_BUILD "Compile native battle engine/A3 bring-up dependencies (does not enable encounters)" ON)
option(LAGI_BATTLE_LINK_AUDIT "Retain native A3 battle entry to audit its full link graph without executing it" OFF)
option(LAGI_NATIVE_QUADRANT_TRACE "Observe shared battle radar and target quadrant interfaces" OFF)
option(LAGI_NATIVE_FIELD_CALLBACK_TRACE "Bounded observation of verified native model callbacks" OFF)
option(LAGI_BATTLE_EXECUTE_A3 "Enable experimental native BTL_A3 encounter startup (hardware validation required)" ON)
if(LAGI_BATTLE_EXECUTE_A3 AND NOT LAGI_BATTLE_NATIVE_BUILD)
 message(FATAL_ERROR "LAGI_BATTLE_EXECUTE_A3 requires LAGI_BATTLE_NATIVE_BUILD")
endif()
if(LAGI_BATTLE_LINK_AUDIT AND NOT LAGI_BATTLE_NATIVE_BUILD)
 message(FATAL_ERROR "LAGI_BATTLE_LINK_AUDIT requires LAGI_BATTLE_NATIVE_BUILD")
endif()

# GXM viewer shaders are compiled from readable Cg source using Sony's
# psp2cgc so color/debug and texture paths share the same compiler/toolchain.
#
# PSP2CGC may be set either to the compiler executable itself:
#   C:/Dev/sdk/host_tools/bin/psp2cgc.exe
# or to the directory containing it:
#   C:/Dev/sdk/host_tools/bin
set(PSP2CGC_EXECUTABLE "")

if(DEFINED ENV{PSP2CGC} AND NOT "$ENV{PSP2CGC}" STREQUAL "")
 set(_LAGI_PSP2CGC_ENV "$ENV{PSP2CGC}")

 if(EXISTS "${_LAGI_PSP2CGC_ENV}" AND NOT IS_DIRECTORY "${_LAGI_PSP2CGC_ENV}")
  set(PSP2CGC_EXECUTABLE "${_LAGI_PSP2CGC_ENV}")
 elseif(IS_DIRECTORY "${_LAGI_PSP2CGC_ENV}")
  find_program(PSP2CGC_EXECUTABLE
   NAMES psp2cgc psp2cgc.exe
   HINTS "${_LAGI_PSP2CGC_ENV}"
   NO_DEFAULT_PATH
  )
 endif()
endif()

if(NOT PSP2CGC_EXECUTABLE)
 find_program(PSP2CGC_EXECUTABLE
  NAMES psp2cgc psp2cgc.exe
  HINTS
   "$ENV{SCE_PSP2_SDK_DIR}/host_tools/bin"
   "E:/PSVITA/sdk/host_tools/bin"
 )
endif()

if(NOT PSP2CGC_EXECUTABLE)
 message(FATAL_ERROR
  "psp2cgc is required for Lagi's textured GXM shaders. "
  "Set PSP2CGC to either the compiler executable or its containing directory, "
  "or set SCE_PSP2_SDK_DIR so host_tools/bin can be searched.")
endif()

message(STATUS "Using psp2cgc: ${PSP2CGC_EXECUTABLE}")

set(LAGI_COLOR_V_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_v.gxp")
set(LAGI_COLOR_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_f.gxp")
set(LAGI_COLOR_V_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_v_gxp.o")
set(LAGI_COLOR_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_f_gxp.o")

set(LAGI_GOURAUD_DEBUG_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_debug_f.gxp")
set(LAGI_GOURAUD_DEBUG_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_debug_f_gxp.o")

set(LAGI_TEXTURED_LIT_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_f.gxp")
set(LAGI_TEXTURED_LIT_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_f_gxp.o")
set(LAGI_TEXTURED_LIT_OPAQUE_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_opaque_f.gxp")
set(LAGI_TEXTURED_LIT_OPAQUE_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_opaque_f_gxp.o")
set(LAGI_TEXTURED_LIT_HALF_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_half_f.gxp")
set(LAGI_TEXTURED_LIT_HALF_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_half_f_gxp.o")
set(LAGI_TEXTURED_LIT_NEWTON_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_newton_f.gxp")
set(LAGI_TEXTURED_LIT_NEWTON_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_lit_newton_f_gxp.o")
set(LAGI_TEXTURED_PAYLOAD_PROBE_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_payload_probe_f.gxp")
set(LAGI_TEXTURED_PAYLOAD_PROBE_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_payload_probe_f_gxp.o")
set(LAGI_TEXTURED_GOURAUD_NOINVERSE_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_noinverse_f.gxp")
set(LAGI_TEXTURED_GOURAUD_NOINVERSE_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_noinverse_f_gxp.o")
set(LAGI_TEXTURED_GOURAUD_NOQUANT_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_noquant_f.gxp")
set(LAGI_TEXTURED_GOURAUD_NOQUANT_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_noquant_f_gxp.o")
set(LAGI_TEXTURED_RGB555_NOGOURAUD_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_rgb555_nogouraud_f.gxp")
set(LAGI_TEXTURED_RGB555_NOGOURAUD_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_rgb555_nogouraud_f_gxp.o")
set(LAGI_TEXTURED_GOURAUD_FINALQUANT_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_finalquant_f.gxp")
set(LAGI_TEXTURED_GOURAUD_FINALQUANT_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_finalquant_f_gxp.o")
set(LAGI_TEXTURED_GOURAUD_SCANLINE_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_scanline_f.gxp")
set(LAGI_TEXTURED_GOURAUD_SCANLINE_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_scanline_f_gxp.o")
set(LAGI_GOURAUD_SCANLINE_GRAY_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_scanline_gray_f.gxp")
set(LAGI_GOURAUD_SCANLINE_GRAY_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_scanline_gray_f_gxp.o")

set(LAGI_GOURAUD_PAYLOAD_V_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_payload_v.gxp")
set(LAGI_GOURAUD_PAYLOAD_V_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_payload_v_gxp.o")
set(LAGI_GOURAUD_SUBDIV_V_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_subdiv_v.gxp")
set(LAGI_GOURAUD_SUBDIV_V_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_subdiv_v_gxp.o")
set(LAGI_TEXTURED_GOURAUD_SUBDIV_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_subdiv_f.gxp")
set(LAGI_TEXTURED_GOURAUD_SUBDIV_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_textured_gouraud_subdiv_f_gxp.o")
set(LAGI_GOURAUD_SUBDIV_GRAY_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_subdiv_gray_f.gxp")
set(LAGI_GOURAUD_SUBDIV_GRAY_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_gouraud_subdiv_gray_f_gxp.o")

set(LAGI_TEXTURE_V_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_texture_v.gxp")
set(LAGI_TEXTURE_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_texture_f.gxp")
set(LAGI_TEXTURE_V_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_texture_v_gxp.o")
set(LAGI_TEXTURE_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_texture_f_gxp.o")
set(LAGI_STOCHASTIC_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_stochastic_f.gxp")
set(LAGI_STOCHASTIC_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_stochastic_f_gxp.o")
set(LAGI_STOCHASTIC_GOURAUD_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_stochastic_gouraud_f.gxp")
set(LAGI_STOCHASTIC_GOURAUD_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_stochastic_gouraud_f_gxp.o")
set(LAGI_MESH_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_mesh_f.gxp")
set(LAGI_MESH_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_mesh_f_gxp.o")
set(LAGI_CINEPAK_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_cinepak_f.gxp")
set(LAGI_CINEPAK_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_cinepak_f_gxp.o")
set(LAGI_VDP2_NBG_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg_f.gxp")
set(LAGI_VDP2_NBG_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg_f_gxp.o")
set(LAGI_RGBA_PRESENT_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rgba_present_f_gxp.o")
set(LAGI_SCENE_NBG0_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_scene_nbg0_f_gxp.o")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_scene_nbg0_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_nbg0_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_scene_nbg0_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_nbg0_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_nbg0.cginc"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc" VERBATIM)
add_custom_command(OUTPUT "${LAGI_SCENE_NBG0_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 "lagi_scene_nbg0_f.gxp" "${LAGI_SCENE_NBG0_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_scene_nbg0_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rgba_present_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rgba_present_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rgba_present_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rgba_present_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RGBA_PRESENT_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 "lagi_rgba_present_f.gxp" "${LAGI_RGBA_PRESENT_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rgba_present_f.gxp" VERBATIM)
set(LAGI_SPRITE_COMPOSITE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_sprite_composite_f_gxp.o")
set(LAGI_RBG_RATIO_COMPOSITE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_ratio_composite_f_gxp.o")
set(LAGI_RBG_LINE_MAP_COMPOSITE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_map_composite_f_gxp.o")
set_source_files_properties("${LAGI_RBG_LINE_MAP_COMPOSITE_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
set(LAGI_RBG_SIMPLE_ADD_COMPOSITE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_simple_add_composite_f_gxp.o")
set_source_files_properties("${LAGI_RBG_SIMPLE_ADD_COMPOSITE_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
set(LAGI_RBG_LINE_ROW_COMPOSITE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_row_composite_f_gxp.o")
set_source_files_properties("${LAGI_RBG_LINE_ROW_COMPOSITE_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
set(LAGI_RBG_DIAGNOSTIC_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_diagnostic_f_gxp.o")
set(LAGI_COLOR_MESH_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_mesh_f_gxp.o")
set_source_files_properties("${LAGI_COLOR_MESH_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_mesh_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_mesh_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_mesh_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_mesh_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp1_mesh_coverage.cginc" VERBATIM)
add_custom_command(OUTPUT "${LAGI_COLOR_MESH_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_color_mesh_f.gxp "${LAGI_COLOR_MESH_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_color_mesh_f.gxp" VERBATIM)
set(LAGI_VDP2_UI_PRIORITY_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_ui_priority_f_gxp.o")
set_source_files_properties("${LAGI_VDP2_UI_PRIORITY_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_ui_priority_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_ui_priority_f.cg"
 -DLAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}>
 -DLAGI_UI_DITHER=$<BOOL:${LAGI_STOCHASTIC_FILTER}> -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_ui_priority_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_ui_priority_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_VDP2_UI_PRIORITY_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_vdp2_ui_priority_f.gxp "${LAGI_VDP2_UI_PRIORITY_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_ui_priority_f.gxp" VERBATIM)
# Disjoint NBG1 passes preserve per-dot Saturn color calculation.
foreach(pass IN ITEMS 0 1)
 set(LAGI_NBG1_DOT_${pass}_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg1_dot_${pass}_f_gxp.o")
 set_source_files_properties("${LAGI_NBG1_DOT_${pass}_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
 add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg1_dot_${pass}_f.gxp"
  COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_nbg1_dot_f.cg"
  -DLAGI_NBG1_DOT_PASS=${pass}
  -DLAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}>
  -DLAGI_UI_DITHER=$<BOOL:${LAGI_STOCHASTIC_FILTER}> -Wperf -fastprecision -O3
  -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg1_dot_${pass}_f.gxp"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_nbg1_dot_f.cg"
   "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_f.cg" VERBATIM)
 add_custom_command(OUTPUT "${LAGI_NBG1_DOT_${pass}_OBJ}"
  COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
  "lagi_vdp2_nbg1_dot_${pass}_f.gxp" "${LAGI_NBG1_DOT_${pass}_OBJ}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_nbg1_dot_${pass}_f.gxp" VERBATIM)
endforeach()
set(LAGI_RBG_TILE_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_tile16_8bit_f_gxp.o")
# Every RBG variant shares exact float VRAM addressing and coefficient math
# with the generic shader. Reduced precision can corrupt addresses/selection.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_tile16_8bit_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_tile16_8bit_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_tile16_8bit_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_tile16_8bit_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_TILE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_vdp2_rbg0_tile16_8bit_f.gxp "${LAGI_RBG_TILE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_tile16_8bit_f.gxp" VERBATIM)
option(LAGI_VDP2_SPRITE_COMPOSITE "Experimental separate native VDP1/VDP2 composition" ON)
option(LAGI_GPU_PASS_TIMING "Sample serialized native GPU pass timing (diagnostic stalls)" OFF)
option(LAGI_GROUND_PROJECTION_TRACE "Trace native VDP1/RBG ground reference projection without changing output" OFF)
option(LAGI_GROUND_EFFECT_DEPTH_BIAS "Test native ground alignment and constant raster depth bias for recognized ground effects" OFF)
option(LAGI_NATIVE_SHADOW_PLANE_ALIGN "Test ground-relative placement for producer-proven flat native town shadows" OFF)
option(LAGI_NATIVE_ORDERED_RANGE_INDEX "Index native ordered polygon ranges once per draw instead of scanning each quad" OFF)
option(LAGI_NATIVE_PRIMARY_CORNER_CACHE "Reuse exact native primary corner vector across equivalent input states" OFF)
option(LAGI_NATIVE_CLEAR_TRIAL "Compare ordinary and overlapped clear pacing" OFF)
option(LAGI_NATIVE_TEMPORAL_POINT "Reuse consecutive exact rounded point positions" OFF)
option(LAGI_NATIVE_FRAME_CORNER_CACHE "Use compact frame-local primary corner cache" OFF)
option(LAGI_NATIVE_POINT_IDENTITY_EVAL "Specialize exact primary corner identity-matrix evaluator" OFF)
option(LAGI_NATIVE_POINT_RANGE_REJECT "Conservatively reject entire out-of-range primary light model spans" OFF)
option(LAGI_NATIVE_RBG_RESOLVE_REUSE "Retain exact native RBG resolve with unchanged full dependencies" OFF)
option(LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE "Skip redundant native subdivision preparation while preserving visibility and streams" OFF)
option(LAGI_NATIVE_BILLBOARD_BASIS_REUSE "Reuse exact camera-dependent billboard basis across native submissions" OFF)
option(LAGI_NATIVE_POINT_VIEW_REUSE "Reuse exact view-space corner positions across primary light slots" OFF)
option(NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT "Reject fully invisible static ranges before partial residency dependency work" OFF)
option(LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE "Retain exact dynamic subdivision XYZ in unchanged canonical slots" OFF)
option(LAGI_NATIVE_MODEL_WORK_AUDIT "Sample per-submission native lighting and ordered draw workload" OFF)
option(LAGI_NATIVE_OCCLUSION_AUDIT "Estimate hidden native geometry without modifying rendering" OFF)
option(LAGI_NATIVE_OCCLUSION_FAST_AUDIT "Use shared clip targets, block raster and retained static audit coverage" OFF)
option(LAGI_NATIVE_GPU_LIGHTING_AB "Run checked CPU and independent GPU lighting on alternating publications" OFF)
option(LAGI_NATIVE_GPU_LIGHTING_AUDIT "Compare original-corner GXM lighting against live RGB555" OFF)
if(LAGI_NATIVE_GPU_LIGHTING_AUDIT)
 set(LAGI_GPU_CORNER_OBJ "")
 foreach(size IN ITEMS 1 2 0)
  set(stem "lagi_native_corner_${size}_v")
  set(obj "${CMAKE_CURRENT_BINARY_DIR}/${stem}_gxp.o")
  list(APPEND LAGI_GPU_CORNER_OBJ "${obj}")
  add_custom_command(
   OUTPUT "${obj}"
   BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/${stem}.gxp"
   COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_vp_psp2
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/native_corner_light_v.cg"
    -DLAGI_CORNER_POINT_SIZE=${size} -Wperf -O3 -o "${stem}.gxp"
   COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm "${stem}.gxp" "${obj}"
   WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
   DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/native_corner_light_v.cg"
   VERBATIM)
 endforeach()
endif()
option(LAGI_NATIVE_INDEXED_LIGHTING_AUDIT "Benchmark exact position-indexed lighting in scratch buffers" OFF)
option(LAGI_NATIVE_COARSE_AUDIT "Sample early model bounds and paired primary lighting cost" OFF)
set(LAGI_NATIVE_OCCLUSION_WINDING "0" CACHE STRING "Diagnostic winding: 0=both, -1=negative, 1=positive; not a GPU certificate")
if(NOT LAGI_NATIVE_OCCLUSION_WINDING MATCHES "^(-1|0|1)$")
 message(FATAL_ERROR "Occlusion diagnostic winding must be -1, 0 or 1")
endif()
if(LAGI_NATIVE_OCCLUSION_FAST_AUDIT AND NOT LAGI_NATIVE_OCCLUSION_AUDIT)
 message(FATAL_ERROR "Fast occlusion audit requires occlusion audit")
endif()
if(LAGI_NATIVE_OCCLUSION_AUDIT AND NOT LAGI_NATIVE_MODEL_WORK_AUDIT)
 message(FATAL_ERROR "Occlusion audit requires native model work audit")
endif()
option(LAGI_NATIVE_POINT_EXACT_QUOTIENT "Use corrected floating quotient candidate for positive bounded native point division" OFF)
option(LAGI_NATIVE_POINT_NEON_ROTATE "Use exact NEON widening MAC for eligible native point basis rotation" OFF)
option(LAGI_NATIVE_NEON_SHADE_GRID "Use exact NEON RGB midpoint subdivision grid" OFF)
if(LAGI_NATIVE_POINT_VIEW_REUSE AND (NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR NOT LAGI_NATIVE_POINT_IDENTITY_EVAL))
 message(FATAL_ERROR "Point view reuse requires frame corner cache and identity evaluation")
endif()
option(LAGI_NATIVE_SHADOW_TRACE "Audit native town shadow/ground-effect draw and overlap on existing GPU timing samples" OFF)
option(LAGI_WORLD_SPRITE_TRACE "Profile actual clipped projected textured sprite area on existing GPU timing samples" OFF)
option(LAGI_BATTLE_VFX_TRACE "Collect non-serialized battle VFX and presentation timing" OFF)
option(LAGI_BATTLE_POSITION_TRACE "Bounded native battle dragon and camera position diagnostics" OFF)
option(LAGI_BATTLE_MATRIX_TRACE "Sample actual battle dragon draw submission matrix round trips" OFF)
option(LAGI_NATIVE_VIEW_EXACT_INVERSE "Correct quantized native camera affine removal" ON)
option(LAGI_VDP2_STAGING_TRACE "Measure producer VDP2 snapshot copies and generation scan" OFF)
# P1.3C.6: a63863c Build B hardware-validated defaults. Scope admission,
# periodic reference scans and failure latches remain in the runtime.
# Set INCREMENTAL_VERIFY=ON for full-reference diagnostic acceptance.
option(LAGI_VDP2_NEON_BLOCK_COMPARE "Use exact ARM NEON VDP2 block comparison" ON)
option(LAGI_VDP2_DIRTY_AUDIT "Track producer VDP2 write candidates and audit reference scans" ON)
option(LAGI_VDP2_INCREMENTAL_COMPARE "Use scoped VDP2 dirty block comparison in reviewed battle producers" ON)
option(LAGI_VDP2_INCREMENTAL_VERIFY "Full reference scan each stage when incremental compare is enabled" OFF)
option(LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY "Use scoped incremental VDP2 snapshot copying in reviewed battle producers" ON)
if(LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY AND NOT LAGI_VDP2_INCREMENTAL_COMPARE)
 message(FATAL_ERROR "LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY requires LAGI_VDP2_INCREMENTAL_COMPARE")
endif()
if(LAGI_VDP2_INCREMENTAL_COMPARE AND NOT LAGI_VDP2_DIRTY_AUDIT)
 message(FATAL_ERROR "LAGI_VDP2_INCREMENTAL_COMPARE requires LAGI_VDP2_DIRTY_AUDIT")
endif()
option(LAGI_VDP1_REPLAY_SKIP_CLEAR "Experimental full-overwrite retained VDP1 scratch clear elision" OFF)
# Keep the startup color/depth capability gate enabled with direct retention.
option(LAGI_VDP1_RETAIN_COLOR_PROBE "One-shot GXM in-place retained RGBA/depth hardware probe" ON)
option(LAGI_VDP1_DIRECT_RETAIN_COLOR "Use direct VDP1 retained bank rendering on eligible requests" ON)
option(LAGI_AUDIO_DIAGNOSTICS "Enable SCSP/PCM/MPRO traces, audio profiling and DSP captures" OFF)
option(LAGI_RBG_DECODED_PAGES "Cache native RBG source pages before GPU rotation" ON)
option(LAGI_RBG_COEFFICIENT_ROWS "Predecode scanline-constant native RBG coefficients" ON)
option(LAGI_RBG_LINE_COLOR_NATIVE_MAP "Predecode per-dot RBG line color at native resolve resolution" OFF)
option(LAGI_RBG_SIMPLE_ADD_COMPOSITE "Opt in to the no-NBG0/no-line additive RBG/VDP1 compositor" OFF)
option(LAGI_RBG_LINE_ROW_COMPOSITE "Use dedicated exact scanline-only RBG/VDP1 compositor" ON)
option(LAGI_WORLD_MAP_BRINGUP "Enable the in-progress native WORLD scene for device testing" ON)
option(LAGI_E021_ACTIVATE "Opt in to native E021 dispatcher for integration validation" OFF)
option(LAGI_E022_BUILD_SERVICES "Compile staged E022 native services without enabling its dispatcher" OFF)
option(LAGI_E022_ACTIVATE "Opt in to authenticated E022 native dispatch and Camp successor" OFF)
option(LAGI_CARAVAN_BUILD_SERVICES "Compile and link staged Caravan services without admitting runtime dispatch" OFF)
option(LAGI_CARAVAN_ACTIVATE "Opt in to native status57 Caravan setup0 dispatch" OFF)
option(LAGI_CARAVAN_SHOP_ACTIVATE "Opt in to staged native Caravan shop hardware candidate" OFF)
if(LAGI_FORBIDDEN_ZONE AND NOT LAGI_CARAVAN_ACTIVATE)
 message(FATAL_ERROR "Forbidden Zone requires the complete WORLD and Caravan route")
endif()
if(LAGI_CARAVAN_SHOP_ACTIVATE AND NOT LAGI_CARAVAN_ACTIVATE)
 message(FATAL_ERROR "LAGI_CARAVAN_SHOP_ACTIVATE requires LAGI_CARAVAN_ACTIVATE")
endif()
if(LAGI_CARAVAN_ACTIVATE AND (NOT LAGI_CARAVAN_BUILD_SERVICES OR NOT LAGI_E022_ACTIVATE))
 message(FATAL_ERROR "LAGI_CARAVAN_ACTIVATE requires LAGI_CARAVAN_BUILD_SERVICES and LAGI_E022_ACTIVATE")
endif()
if(LAGI_CARAVAN_BUILD_SERVICES AND (NOT LAGI_AZEL_PROBE OR NOT LAGI_AZEL_RUINS_LINK_TRIM OR NOT LAGI_WORLD_MAP_BRINGUP OR NOT LAGI_BATTLE_EXECUTE_A3 OR NOT LAGI_BATTLE_NATIVE_BUILD))
 message(FATAL_ERROR "LAGI_CARAVAN_BUILD_SERVICES requires the native town/WORLD/battle build")
endif()
if(LAGI_E022_ACTIVATE AND (NOT LAGI_E022_BUILD_SERVICES OR NOT LAGI_E021_ACTIVATE))
 message(FATAL_ERROR "LAGI_E022_ACTIVATE requires LAGI_E022_BUILD_SERVICES and LAGI_E021_ACTIVATE")
endif()
if(LAGI_E022_BUILD_SERVICES AND NOT LAGI_BATTLE_NATIVE_BUILD)
 message(FATAL_ERROR "LAGI_E022_BUILD_SERVICES requires LAGI_BATTLE_NATIVE_BUILD")
endif()
if(LAGI_E021_ACTIVATE AND (NOT LAGI_AZEL_PROBE OR NOT LAGI_AZEL_RUINS_LINK_TRIM OR NOT LAGI_WORLD_MAP_BRINGUP OR NOT LAGI_BATTLE_EXECUTE_A3 OR NOT LAGI_BATTLE_NATIVE_BUILD))
 message(FATAL_ERROR "LAGI_E021_ACTIVATE requires AZEL_PROBE, AZEL_RUINS_LINK_TRIM, WORLD_MAP_BRINGUP, BATTLE_EXECUTE_A3 and BATTLE_NATIVE_BUILD")
endif()
option(LAGI_FIELD_MOTION_TRACE "Bounded field motion/snapshot cadence diagnostics" OFF)
option(LAGI_FIELD_CACHE_TRACE "Aggregate native field static-cache rebuild causes" OFF)
option(LAGI_FIELD_PLACEMENT_CACHE "Retain prepared rigid field placement vertex variants" ON)
option(LAGI_FIELD_SUBDIV_CACHE "Retain exact subdivision slot positions and shared UV templates" ON)
option(LAGI_FIELD_TEXTURE_DECOUPLE "Defer clean field texture-only invalidations until active use" ON)
option(LAGI_FIELD_CRAM_REVERSE_INDEX "Target native field CRAM invalidation by captured palette dependencies" ON)
option(NEPTUNE_GEOMETRY_OBSERVE "Sample native geometry residency candidates without altering rendering" OFF)
option(NEPTUNE_GEOMETRY_ARENA_PROBE "Reserve optional mapped geometry storage for residency testing" OFF)
option(NEPTUNE_GEOMETRY_PAYLOAD_PROBE "Verify canonical vertex payloads in mapped geometry storage (no resident draws)" OFF)
option(NEPTUNE_RESIDENT_SUBDIV_INDICES "Use immutable mapped subdivision indices in native ordered draws" OFF)
option(NEPTUNE_SPLIT_SUBDIV_STREAMS "Bind independent geometry and Gouraud shade streams" OFF)
option(NEPTUNE_SPLIT_SUBDIV_PRIMARY "Write canonical subdivision payloads only to split streams when available" OFF)
option(NEPTUNE_RESIDENT_MODEL_GEOMETRY "Experimental immutable model XYZ/UV resident draws" OFF)
option(NEPTUNE_RESIDENT_GEOMETRY_PROOFS "Skip resident comparisons with audited canonical slot revisions" OFF)
option(NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT "Certify model dependencies before subdivision XYZ preparation" OFF)
option(NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ "Defer canonical XYZ writes for certified resident models" OFF)
option(NEPTUNE_RESIDENT_PARTIAL_CERTIFIED "Reuse existing exact resident certificates for partially visible static models" OFF)
if(NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT AND NOT NEPTUNE_RESIDENT_PARTIAL_CERTIFIED)
 message(FATAL_ERROR "Hidden fast rejection requires partial certified residency")
endif()
if(LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE AND (NOT LAGI_FIELD_SUBDIV_CACHE OR NOT NEPTUNE_SPLIT_SUBDIV_PRIMARY))
 message(FATAL_ERROR "Dynamic subdivision reuse requires field subdivision cache and primary split streams")
endif()
if(NEPTUNE_RESIDENT_PARTIAL_CERTIFIED AND NOT NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ)
 message(FATAL_ERROR "Partial certified residency requires deferred resident geometry")
endif()
if(NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ AND NOT NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT)
 message(FATAL_ERROR "Deferred XYZ requires resident geometry preflight")
endif()
if(NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT AND NOT NEPTUNE_RESIDENT_GEOMETRY_PROOFS)
 message(FATAL_ERROR "Resident geometry preflight requires resident geometry proofs")
endif()
if(NEPTUNE_RESIDENT_GEOMETRY_PROOFS AND NOT NEPTUNE_RESIDENT_MODEL_GEOMETRY)
 message(FATAL_ERROR "Resident geometry proofs require resident model geometry")
endif()
if(NEPTUNE_RESIDENT_MODEL_GEOMETRY AND NOT NEPTUNE_SPLIT_SUBDIV_PRIMARY)
 message(FATAL_ERROR "Resident model geometry requires primary split subdivision streams")
endif()
if(NEPTUNE_SPLIT_SUBDIV_PRIMARY AND NOT NEPTUNE_SPLIT_SUBDIV_STREAMS)
 message(FATAL_ERROR "Primary split streams require split subdivision streams")
endif()
if(NEPTUNE_SPLIT_SUBDIV_STREAMS AND NOT NEPTUNE_RESIDENT_SUBDIV_INDICES)
 message(FATAL_ERROR "Split subdivision streams require resident subdivision indices")
endif()
if(NEPTUNE_RESIDENT_SUBDIV_INDICES AND (NOT NEPTUNE_GEOMETRY_ARENA_PROBE OR NEPTUNE_GEOMETRY_PAYLOAD_PROBE))
 message(FATAL_ERROR "Resident indices require the geometry arena and exclude CPU payload verification")
endif()
if(NEPTUNE_GEOMETRY_PAYLOAD_PROBE AND (NOT NEPTUNE_GEOMETRY_ARENA_PROBE OR NOT NEPTUNE_GEOMETRY_OBSERVE))
 message(FATAL_ERROR "Geometry payload probe requires arena probe and observation")
endif()
set(NEPTUNE_GEOMETRY_ARENA_MIB 16 CACHE STRING "Geometry arena size in MiB (1-32)")
if(NOT NEPTUNE_GEOMETRY_ARENA_MIB MATCHES "^([1-9]|[12][0-9]|3[012])$")
 message(FATAL_ERROR "NEPTUNE_GEOMETRY_ARENA_MIB must be an integer from 1 to 32")
endif()
set(LAGI_RBG_ROWS_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_rows_f_gxp.o")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_rows_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_rows_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_rows_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_rows_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg_over_pattern.cginc"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_ROWS_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_vdp2_rbg0_rows_f.gxp "${LAGI_RBG_ROWS_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_rows_f.gxp" VERBATIM)
set(LAGI_RBG_PAGES_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_pages_f_gxp.o")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_pages_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_pages_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_pages_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_pages_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_f.cg"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg_over_pattern.cginc"
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_PAGES_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_vdp2_rbg0_pages_f.gxp "${LAGI_RBG_PAGES_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_pages_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_sprite_composite_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sprite_composite_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_sprite_composite_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sprite_composite_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_SPRITE_COMPOSITE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_sprite_composite_f.gxp "${LAGI_SPRITE_COMPOSITE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_sprite_composite_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_ratio_composite_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_ratio_composite_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_ratio_composite_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_ratio_composite_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_RATIO_COMPOSITE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_rbg_ratio_composite_f.gxp "${LAGI_RBG_RATIO_COMPOSITE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_ratio_composite_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_map_composite_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_line_map_composite_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_map_composite_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_line_map_composite_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_LINE_MAP_COMPOSITE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_rbg_line_map_composite_f.gxp "${LAGI_RBG_LINE_MAP_COMPOSITE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_map_composite_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_row_composite_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_line_row_composite_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_row_composite_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_line_row_composite_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_LINE_ROW_COMPOSITE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_rbg_line_row_composite_f.gxp "${LAGI_RBG_LINE_ROW_COMPOSITE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_line_row_composite_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_simple_add_composite_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_simple_add_composite_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_simple_add_composite_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_simple_add_composite_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_SIMPLE_ADD_COMPOSITE_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_rbg_simple_add_composite_f.gxp "${LAGI_RBG_SIMPLE_ADD_COMPOSITE_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_simple_add_composite_f.gxp" VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_diagnostic_f.gxp"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
 "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_diagnostic_f.cg" -Wperf -fastprecision -O3
 -o "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_diagnostic_f.gxp"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rbg_diagnostic_f.cg" VERBATIM)
add_custom_command(OUTPUT "${LAGI_RBG_DIAGNOSTIC_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm
 lagi_rbg_diagnostic_f.gxp "${LAGI_RBG_DIAGNOSTIC_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lagi_rbg_diagnostic_f.gxp" VERBATIM)
set(LAGI_VDP2_RBG0_F_GXP "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_f.gxp")
set(LAGI_VDP2_RBG0_F_OBJ "${CMAKE_CURRENT_BINARY_DIR}/lagi_vdp2_rbg0_f_gxp.o")

add_custom_command(
 OUTPUT "${LAGI_COLOR_V_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_vp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_v.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_COLOR_V_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_v.cg"
 COMMENT "Compiling Lagi color vertex shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_COLOR_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_COLOR_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/lagi_color_f.cg"
 COMMENT "Compiling Lagi color fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_COLOR_V_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_color_v.gxp" "${LAGI_COLOR_V_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_COLOR_V_GXP}"
 COMMENT "Embedding Lagi color vertex GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_COLOR_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_color_f.gxp" "${LAGI_COLOR_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_COLOR_F_GXP}"
 COMMENT "Embedding Lagi color fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURE_V_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_vp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/texture_v.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURE_V_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/texture_v.cg"
 COMMENT "Compiling Lagi texture vertex shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_PAYLOAD_V_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_vp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_payload_v.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_GOURAUD_PAYLOAD_V_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_payload_v.cg"
 COMMENT "Compiling Lagi Gouraud payload vertex shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_PAYLOAD_V_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_gouraud_payload_v.gxp" "${LAGI_GOURAUD_PAYLOAD_V_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_GOURAUD_PAYLOAD_V_GXP}"
 COMMENT "Embedding Lagi Gouraud payload vertex GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SUBDIV_V_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_vp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_subdiv_v.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_GOURAUD_SUBDIV_V_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_subdiv_v.cg"
 COMMENT "Compiling Lagi subdivided Gouraud vertex shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SUBDIV_V_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_gouraud_subdiv_v.gxp" "${LAGI_GOURAUD_SUBDIV_V_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_GOURAUD_SUBDIV_V_GXP}"
 COMMENT "Embedding Lagi subdivided Gouraud vertex GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_subdiv_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_subdiv_f.cg"
 COMMENT "Compiling Lagi subdivided Gouraud fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_gouraud_subdiv_f.gxp" "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_GXP}"
 COMMENT "Embedding Lagi subdivided Gouraud fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SUBDIV_GRAY_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_subdiv_gray_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_GOURAUD_SUBDIV_GRAY_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_subdiv_gray_f.cg"
 COMMENT "Compiling Lagi subdivided Gouraud grayscale fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SUBDIV_GRAY_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_gouraud_subdiv_gray_f.gxp" "${LAGI_GOURAUD_SUBDIV_GRAY_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_GOURAUD_SUBDIV_GRAY_F_GXP}"
 COMMENT "Embedding Lagi subdivided Gouraud grayscale GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_DEBUG_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_debug_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_GOURAUD_DEBUG_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_debug_f.cg"
 COMMENT "Compiling Lagi Gouraud debug fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_DEBUG_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_gouraud_debug_f.gxp" "${LAGI_GOURAUD_DEBUG_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_GOURAUD_DEBUG_F_GXP}"
 COMMENT "Embedding Lagi Gouraud debug fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_LIT_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_f.cg"
 COMMENT "Compiling Lagi textured lighting fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_lit_f.gxp" "${LAGI_TEXTURED_LIT_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_LIT_F_GXP}"
 COMMENT "Embedding Lagi textured lighting fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_OPAQUE_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_opaque_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_LIT_OPAQUE_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_opaque_f.cg"
 COMMENT "Compiling Lagi opaque textured lighting fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_OPAQUE_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_lit_opaque_f.gxp" "${LAGI_TEXTURED_LIT_OPAQUE_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_LIT_OPAQUE_F_GXP}"
 COMMENT "Embedding Lagi opaque textured lighting fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_HALF_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_half_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_LIT_HALF_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_half_f.cg"
 COMMENT "Compiling Lagi half-precision exact textured lighting fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_HALF_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_lit_half_f.gxp" "${LAGI_TEXTURED_LIT_HALF_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_LIT_HALF_F_GXP}"
 COMMENT "Embedding Lagi half-precision exact textured lighting GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_NEWTON_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_newton_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_LIT_NEWTON_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_lit_newton_f.cg"
 COMMENT "Compiling Lagi Newton textured lighting fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_LIT_NEWTON_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_lit_newton_f.gxp" "${LAGI_TEXTURED_LIT_NEWTON_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_LIT_NEWTON_F_GXP}"
 COMMENT "Embedding Lagi Newton textured lighting fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_PAYLOAD_PROBE_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_payload_probe_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_PAYLOAD_PROBE_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_payload_probe_f.cg"
 COMMENT "Compiling Lagi heavy-payload texture probe fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_PAYLOAD_PROBE_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_payload_probe_f.gxp" "${LAGI_TEXTURED_PAYLOAD_PROBE_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_PAYLOAD_PROBE_F_GXP}"
 COMMENT "Embedding Lagi heavy-payload texture probe GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_noinverse_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_noinverse_f.cg"
 COMMENT "Compiling Lagi no-inverse Gouraud fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_gouraud_noinverse_f.gxp" "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_GXP}"
 COMMENT "Embedding Lagi no-inverse Gouraud GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_noquant_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_noquant_f.cg"
 COMMENT "Compiling Lagi Gouraud no-quantization fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_gouraud_noquant_f.gxp" "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_GXP}"
 COMMENT "Embedding Lagi Gouraud no-quantization GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_rgb555_nogouraud_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_rgb555_nogouraud_f.cg"
 COMMENT "Compiling Lagi RGB555 no-Gouraud fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_rgb555_nogouraud_f.gxp" "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_GXP}"
 COMMENT "Embedding Lagi RGB555 no-Gouraud GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_finalquant_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_finalquant_f.cg"
 COMMENT "Compiling Lagi final-quantization Gouraud fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_gouraud_finalquant_f.gxp" "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_GXP}"
 COMMENT "Embedding Lagi final-quantization Gouraud GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_scanline_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/textured_gouraud_scanline_f.cg"
 COMMENT "Compiling Lagi scanline Gouraud fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_textured_gouraud_scanline_f.gxp" "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_GXP}"
 COMMENT "Embedding Lagi scanline Gouraud GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SCANLINE_GRAY_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_scanline_gray_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_GOURAUD_SCANLINE_GRAY_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gouraud_scanline_gray_f.cg"
 COMMENT "Compiling Lagi scanline Gouraud grayscale fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_GOURAUD_SCANLINE_GRAY_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_gouraud_scanline_gray_f.gxp" "${LAGI_GOURAUD_SCANLINE_GRAY_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_GOURAUD_SCANLINE_GRAY_F_GXP}"
 COMMENT "Embedding Lagi scanline Gouraud grayscale GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURE_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/texture_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_TEXTURE_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/texture_f.cg"
 COMMENT "Compiling Lagi texture fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_STOCHASTIC_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_f.cg" -DLAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}> -Wperf -fastprecision -O3 -o "${LAGI_STOCHASTIC_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_f.cg"
 VERBATIM
)
add_custom_command(
 OUTPUT "${LAGI_STOCHASTIC_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm "lagi_stochastic_f.gxp" "${LAGI_STOCHASTIC_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_STOCHASTIC_F_GXP}"
 VERBATIM
)
add_custom_command(
 OUTPUT "${LAGI_STOCHASTIC_GOURAUD_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_gouraud_f.cg" -DLAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}> -Wperf -fastprecision -O3 -o "${LAGI_STOCHASTIC_GOURAUD_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/stochastic_gouraud_f.cg"
 VERBATIM
)
add_custom_command(
 OUTPUT "${LAGI_STOCHASTIC_GOURAUD_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm "lagi_stochastic_gouraud_f.gxp" "${LAGI_STOCHASTIC_GOURAUD_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_STOCHASTIC_GOURAUD_F_GXP}"
 VERBATIM
)
add_custom_command(
 OUTPUT "${LAGI_MESH_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/mesh_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_MESH_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/mesh_f.cg"
 COMMENT "Compiling Lagi VDP1 mesh fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_CINEPAK_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/cinepak_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_CINEPAK_F_GXP}"
 DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/cinepak_f.cg"
 COMMENT "Compiling Lagi SGX Cinepak fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_CINEPAK_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_cinepak_f.gxp" "${LAGI_CINEPAK_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_CINEPAK_F_GXP}"
 COMMENT "Embedding Lagi SGX Cinepak fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_VDP2_NBG_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_nbg_f.cg"
  -Wperf -fastprecision -O3
  -o "${LAGI_VDP2_NBG_F_GXP}"
 DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_nbg_f.cg"
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc"
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_nbg0.cginc"
 COMMENT "Compiling Neptune VDP2 NBG fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_VDP2_NBG_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_vdp2_nbg_f.gxp" "${LAGI_VDP2_NBG_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_VDP2_NBG_F_GXP}"
 COMMENT "Embedding Neptune VDP2 NBG fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_VDP2_RBG0_F_GXP}"
 COMMAND "${PSP2CGC_EXECUTABLE}"
  -profile sce_fp_psp2
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_f.cg"
  # RBG0 uses float values as exact packed-VRAM byte addresses and
  # coefficient accumulators. Do not allow PSP2CGC to reduce precision here.
  -Wperf -O3
  -o "${LAGI_VDP2_RBG0_F_GXP}"
 DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_rbg0_f.cg"
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vdp2_common.cginc"
 COMMENT "Compiling Neptune VDP2 RBG0 fragment shader"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_VDP2_RBG0_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_vdp2_rbg0_f.gxp" "${LAGI_VDP2_RBG0_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_VDP2_RBG0_F_GXP}"
 COMMENT "Embedding Neptune VDP2 RBG0 fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_MESH_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_mesh_f.gxp" "${LAGI_MESH_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_MESH_F_GXP}"
 COMMENT "Embedding Lagi VDP1 mesh fragment GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURE_V_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_texture_v.gxp" "${LAGI_TEXTURE_V_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURE_V_GXP}"
 COMMENT "Embedding Lagi texture vertex GXP"
 VERBATIM
)

add_custom_command(
 OUTPUT "${LAGI_TEXTURE_F_OBJ}"
 COMMAND "${CMAKE_OBJCOPY}"
  -I binary -O elf32-littlearm -B arm
  "lagi_texture_f.gxp" "${LAGI_TEXTURE_F_OBJ}"
 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
 DEPENDS "${LAGI_TEXTURE_F_GXP}"
 COMMENT "Embedding Lagi texture fragment GXP"
 VERBATIM
)

set(LAGI_GOURAUD_MESH_OBJECTS)
foreach(mesh_shader IN ITEMS stochastic_gouraud textured_gouraud_subdiv)
 set(mesh_name "lagi_${mesh_shader}_mesh_f")
 set(mesh_gxp "${CMAKE_CURRENT_BINARY_DIR}/${mesh_name}.gxp")
 set(mesh_obj "${CMAKE_CURRENT_BINARY_DIR}/${mesh_name}_gxp.o")
 add_custom_command(OUTPUT "${mesh_gxp}"
  COMMAND "${PSP2CGC_EXECUTABLE}" -profile sce_fp_psp2
   "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${mesh_shader}_mesh_f.cg"
   -DLAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}> -Wperf -fastprecision -O3 -o "${mesh_gxp}"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${mesh_shader}_mesh_f.cg"
   "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${mesh_shader}_f.cg" VERBATIM)
 add_custom_command(OUTPUT "${mesh_obj}"
  COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlearm -B arm "${mesh_name}.gxp" "${mesh_obj}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" DEPENDS "${mesh_gxp}" VERBATIM)
 list(APPEND LAGI_GOURAUD_MESH_OBJECTS "${mesh_obj}")
endforeach()
set_source_files_properties(
 ${LAGI_GOURAUD_MESH_OBJECTS}
 "${LAGI_COLOR_V_OBJ}" "${LAGI_COLOR_F_OBJ}"
 "${LAGI_GOURAUD_DEBUG_F_OBJ}"
 "${LAGI_TEXTURED_LIT_F_OBJ}"
 "${LAGI_TEXTURED_LIT_OPAQUE_F_OBJ}"
 "${LAGI_TEXTURED_LIT_HALF_F_OBJ}"
 "${LAGI_TEXTURED_LIT_NEWTON_F_OBJ}"
 "${LAGI_TEXTURED_PAYLOAD_PROBE_F_OBJ}"
 "${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_OBJ}"
 "${LAGI_TEXTURED_GOURAUD_NOQUANT_F_OBJ}"
 "${LAGI_TEXTURED_RGB555_NOGOURAUD_F_OBJ}"
 "${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_OBJ}"
 "${LAGI_TEXTURED_GOURAUD_SCANLINE_F_OBJ}"
 "${LAGI_GOURAUD_SCANLINE_GRAY_F_OBJ}"
 "${LAGI_GOURAUD_PAYLOAD_V_OBJ}"
 ${LAGI_GPU_CORNER_OBJ}
 "${LAGI_GOURAUD_SUBDIV_V_OBJ}"
 "${LAGI_TEXTURED_GOURAUD_SUBDIV_F_OBJ}"
 "${LAGI_GOURAUD_SUBDIV_GRAY_F_OBJ}"
 "${LAGI_TEXTURE_V_OBJ}" "${LAGI_TEXTURE_F_OBJ}" "${LAGI_STOCHASTIC_F_OBJ}"
 "${LAGI_STOCHASTIC_GOURAUD_F_OBJ}"
 "${LAGI_MESH_F_OBJ}"
 "${LAGI_CINEPAK_F_OBJ}"
 "${LAGI_VDP2_NBG_F_OBJ}" "${LAGI_VDP2_RBG0_F_OBJ}" "${LAGI_RGBA_PRESENT_OBJ}" "${LAGI_SCENE_NBG0_OBJ}"
 PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE
)


# Compile the actual upstream Azel town runtime without modifying extern/Azel.
#
# Azel's PDS.h is a desktop umbrella header (SDL3/BGFX/SoLoud/ImGui/Tracy).
# Vita does not replace any runtime/gameplay code here; at configure time we
# generate build-only copies whose sole change is redirecting that umbrella
# include to Lagi's platform prelude. Every Azel function body remains
# byte-for-byte sourced from extern/Azel.
set(LAGI_AZEL_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib")
set(LAGI_AZEL_GENERATED_ROOT "${CMAKE_CURRENT_BINARY_DIR}/azel_upstream")
file(MAKE_DIRECTORY "${LAGI_AZEL_GENERATED_ROOT}")
option(LAGI_BATTLE_HUD_EXTENSIONS "Use approved widescreen battle HUD frame extensions" ON)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/battle_hud_extensions.cmake")
if(LAGI_BATTLE_HUD_EXTENSIONS)
 lagi_generate_battle_hud_art("${CMAKE_CURRENT_SOURCE_DIR}/assets/battle_hud" "${LAGI_AZEL_GENERATED_ROOT}/lagi_battle_hud_art.h")
endif()

# Keep the existing stats prefix byte-for-byte stable. Missing Saturn growth
# fields are appended as a typed extension, shared by every Vita consumer.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LAGI_AZEL_SOURCE_ROOT}/common.h")
file(READ "${LAGI_AZEL_SOURCE_ROOT}/common.h" common_native)
set(growth_anchor "    s16 mC2_dragonSpr; // C2\n};")
string(FIND "${common_native}" "${growth_anchor}" growth_found)
if(growth_found LESS 0)
 message(FATAL_ERROR "Native growth stats boundary changed")
endif()
string(REPLACE "${growth_anchor}" [=[    s16 mC2_dragonSpr; // C2
    // Appended host storage for omitted native fields, not native byte offsets.
    std::array<u32, 5> m24_growth;
    std::array<u32, 5> m80_growthXP;
    std::array<u8, 8> m4_growthLevels;
};]=] common_native "${common_native}")
file(CONFIGURE OUTPUT "${LAGI_AZEL_GENERATED_ROOT}/common.h" CONTENT "${common_native}" @ONLY)

if(LAGI_BATTLE_NATIVE_BUILD)
 file(READ "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A3/BTL_A3_UrchinFormation.h" enemy_header)
 set(enemy_fields_old "    std::array<s8, 4> m28;\n    s8 m38;")
 string(FIND "${enemy_header}" "${enemy_fields_old}" enemy_fields_found)
 if(enemy_fields_found LESS 0)
  message(FATAL_ERROR "Native A3 enemy parameter header boundary changed")
 endif()
 string(REPLACE "${enemy_fields_old}"
  "    std::array<s8, 4> m28; // quadrant colors, not death/sound parameters\n    u8 m2C_deathMode;\n    u8 m2D_hitSound;\n    u8 m2E_deathSound;\n    fixedPoint m30_hitTranslation;\n    fixedPoint m34_hitRotation;\n    s8 m38;"
  enemy_header "${enemy_header}")
 set(enemy_header_path "${LAGI_AZEL_GENERATED_ROOT}/BTL_A3_UrchinFormation_native.h")
 set(existing_enemy_header "")
 if(EXISTS "${enemy_header_path}")
  file(READ "${enemy_header_path}" existing_enemy_header)
 endif()
 if(NOT enemy_header STREQUAL existing_enemy_header)
  file(WRITE "${enemy_header_path}" "${enemy_header}")
 endif()
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiLifeMeterFlags.cmake")
function(lagi_prepare_upstream_azel_source relative_path out_var)
 set(input_path "${LAGI_AZEL_SOURCE_ROOT}/${relative_path}")
 if(NOT EXISTS "${input_path}")
  message(FATAL_ERROR "Missing upstream Azel source: ${input_path}")
 endif()

 file(READ "${input_path}" source_text)
 set(original_text "${source_text}")
 if(relative_path STREQUAL "LCS.cpp" OR relative_path STREQUAL "field/fieldModelRender.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCallbackBoundary.cmake")
  lagi_adapt_field_callback_boundary("${relative_path}" "${source_text}" source_text)
 endif()
 if(relative_path MATCHES "^field/field_a5/a5_(exitTriggerEntity|sandfallEntity|sandWorm|sceneryEntity)[.]cpp$")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCallbackBoundary.cmake")
  lagi_adapt_existing_a5_model_registration("${relative_path}" "${source_text}" source_text)
 endif()
 if(LAGI_BATTLE_HUD_EXTENSIONS AND LAGI_BATTLE_NATIVE_BUILD AND
    (relative_path STREQUAL "battle/battleHud.cpp" OR relative_path STREQUAL "battle/battleCommandMenu.cpp"))
  lagi_tag_battle_hud_extension("${relative_path}" "${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "dragonMorphing.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_model_mutation.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_model_mutation.cmake")
  lagi_adapt_native_model_mutation("${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "menu_dragon.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_morph_menu.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_morph_menu.cmake")
  lagi_adapt_native_morph_menu("${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/townMainLogic.cpp" OR
    relative_path STREQUAL "town/townCamera.cpp" OR
    relative_path STREQUAL "town/zoah/twn_zoah.cpp")
  set(shared_town_camera_source "${LAGI_AZEL_SOURCE_ROOT}/town/zoah/twn_zoah.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${shared_town_camera_source}"
   "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_camera_services.cmake")
  file(READ "${shared_town_camera_source}" shared_town_camera_text)
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_camera_services.cmake")
  lagi_adapt_town_camera_services("${relative_path}" "${source_text}" "${shared_town_camera_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/townCamera.cpp" OR
    relative_path STREQUAL "town/cara/twn_cara.cpp")
  set(shared_town_atmosphere_source "${LAGI_AZEL_SOURCE_ROOT}/town/cara/twn_cara.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${shared_town_atmosphere_source}"
   "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_atmosphere.cmake")
  file(READ "${shared_town_atmosphere_source}" shared_town_atmosphere_text)
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_atmosphere.cmake")
  lagi_adapt_town_atmosphere("${relative_path}" "${source_text}" "${shared_town_atmosphere_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/town.cpp" OR
    relative_path STREQUAL "town/camp/twn_camp.cpp" OR
    relative_path STREQUAL "town/cara/twn_cara.cpp")
  set(shared_town_particle_source "${LAGI_AZEL_SOURCE_ROOT}/town/camp/twn_camp.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${shared_town_particle_source}"
   "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_particle.cmake")
  file(READ "${shared_town_particle_source}" shared_town_particle_text)
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_particle.cmake")
  lagi_adapt_town_particle("${relative_path}" "${source_text}" "${shared_town_particle_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/townEdge.cpp" OR
    relative_path STREQUAL "town/cara/twn_cara.cpp" OR
    relative_path STREQUAL "town/zoah/twn_zoah.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_motion.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_motion.cmake")
  if(relative_path STREQUAL "town/zoah/twn_zoah.cpp")
   lagi_adapt_zoah_npc_motion("${source_text}" source_text)
  else()
   lagi_adapt_town_npc_motion("${relative_path}" "${source_text}" source_text)
  endif()
 endif()
 if(relative_path STREQUAL "town/townEdge.cpp" OR relative_path STREQUAL "town/cara/twn_cara.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_animation.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_animation.cmake")
  lagi_adapt_town_npc_animation("${relative_path}" "${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/townEdge.cpp" OR relative_path STREQUAL "town/cara/twn_cara.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_lifetime.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_lifetime.cmake")
  lagi_adapt_town_npc_lifetime("${relative_path}" "${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/cara/twn_cara.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_shared.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_shared.cmake")
  lagi_adapt_caravan_shared("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_plane.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_plane.cmake")
  lagi_adapt_caravan_plane("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_palette.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_palette.cmake")
  lagi_adapt_caravan_palette("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_attachment.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_attachment.cmake")
  lagi_adapt_caravan_attachment("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_draw.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_draw.cmake")
  lagi_adapt_town_npc_draw("${relative_path}" "${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "kernel/animation.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_mode0_scale.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_mode0_scale.cmake")
  lagi_adapt_native_mode0_scale("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_mode5_scale.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_mode5_scale.cmake")
  lagi_adapt_native_mode5_scale("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_animation_root.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_animation_root.cmake")
  lagi_adapt_native_animation_root("${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "field/field_d5/d5_particles.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_d5_particles.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_d5_particles.inc" source_text)
 elseif(relative_path STREQUAL "field/field_d5/d5_nameEntry.cpp")
  string(REPLACE "#include \"d5_particles.h\"" "#include \"lagi/lagi_d5_particles.h\"" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_name_cursor.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_name_cursor.inc" name_cursor_service)
  string(FIND "${source_text}" "static const s_nameEntrySpriteData nameEntrySpriteData[]" cursor_begin)
  string(FIND "${source_text}" "// 060231a8" cursor_end)
  if(cursor_begin LESS 0 OR cursor_end LESS cursor_begin)
   message(FATAL_ERROR "Native name-entry cursor table anchors changed")
  endif()
  math(EXPR cursor_length "${cursor_end}-${cursor_begin}")
  string(SUBSTRING "${source_text}" ${cursor_begin} ${cursor_length} cursor_table)
  string(REPLACE "${cursor_table}" "${name_cursor_service}\n" source_text "${source_text}")
  string(REPLACE "const s_nameEntrySpriteData& sprite = nameEntrySpriteData[spriteIndex & 1];"
   "const s_nameEntrySpriteData sprite = nameEntryNativeCursor(spriteIndex);" source_text "${source_text}")
  string(REPLACE "pos[0] = pThis->mA_cursorX * 0x30 + 0xB7;"
   "pos[0] = pThis->mA_cursorX * 0x30 + readSaturnS16(gCommonFile->getSaturnPtr(0x00210830));" source_text "${source_text}")
  string(REPLACE "pos[1] = pThis->mC_cursorY * 0x30 + 0x6B;"
   "pos[1] = pThis->mC_cursorY * 0x30 + readSaturnS16(gCommonFile->getSaturnPtr(0x00210832));" source_text "${source_text}")
  string(REPLACE "nameEntryUI_drawCursorSprite(pThis->m10_npcHandle, pos, 0);"
   "nameEntryUI_drawCursorSprite(pThis->m10_npcHandle, pos, 3);" source_text "${source_text}")
 endif()
 lagi_adapt_life_meter_flags("${relative_path}" "${source_text}" source_text)
 if(LAGI_BATTLE_NATIVE_BUILD)
  # All generated consumers must share the same expanded native layout.
  foreach(enemy_include "BTL_A3_UrchinFormation.h" "BTL_A3/BTL_A3_UrchinFormation.h" "battle/BTL_A3/BTL_A3_UrchinFormation.h")
   string(REPLACE "#include \"${enemy_include}\"" "#include \"BTL_A3_UrchinFormation_native.h\"" source_text "${source_text}")
  endforeach()
 endif()
 if(relative_path STREQUAL "mainMenuDebugTasks.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_menu_growth.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_menu_growth.inc" menu_growth_service)
  set(menu_growth_stub "        PDS_unimplemented(\"draw level curve\");")
  set(menu_growth_draw "void s_statusMenuTaskWorkArea::Draw(s_statusMenuTaskWorkArea* pWorkArea)")
  foreach(menu_growth_anchor IN ITEMS menu_growth_stub menu_growth_draw)
   string(FIND "${source_text}" "${${menu_growth_anchor}}" menu_growth_found)
   if(menu_growth_found LESS 0)
    message(FATAL_ERROR "Native menu growth boundary changed: ${menu_growth_anchor}")
   endif()
  endforeach()
  string(REPLACE "${menu_growth_stub}" "        lagiDrawMenuGrowth();" source_text "${source_text}")
  string(REPLACE "${menu_growth_draw}" "${menu_growth_service}\n${menu_growth_draw}" source_text "${source_text}")
  string(REPLACE
   "void s_FieldSubTaskWorkArea::Init(s_FieldSubTaskWorkArea* pFieldSubTaskWorkArea)\n{"
   "void s_FieldSubTaskWorkArea::Init(s_FieldSubTaskWorkArea* pFieldSubTaskWorkArea)\n{\n    pFieldSubTaskWorkArea->fieldSubTaskStatus = 0; // LAGI_FIELD_ENTRY_ZERO_STATE"
   source_text "${source_text}")
  string(REPLACE
   "            if (!isSoundLoadingFinished())\n            {\n                g_fadeControls.m_4D = 6;"
   "            if (isSoundLoadingFinished()) // LAGI_FIELD_ENTRY_AUDIO_READY: Vita completion is true\n            {\n                g_fadeControls.m_4D = 6;"
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_FIELD_ENTRY_ZERO_STATE" OR NOT source_text MATCHES "LAGI_FIELD_ENTRY_AUDIO_READY")
   message(FATAL_ERROR "Native field entry anchors changed")
  endif()
 endif()
 if(relative_path STREQUAL "field/fieldRadar.cpp")
  set(radar_destination_old [=[static void fieldRadar_drawDestinationIndicator(s_FieldRadar* pThis, s32* pDestPosition)
{
    Unimplemented();
}]=])
  set(radar_destination_new [=[static void fieldRadar_drawDestinationIndicator(s_FieldRadar* pThis, s32* pDestPosition)
{
    lagiDrawFieldRadarDestination(pThis, pDestPosition); // LAGI_NATIVE_RADAR_DESTINATION: 06071EC4
}]=])
  string(FIND "${source_text}" "${radar_destination_old}" radar_destination_match)
  if(radar_destination_match LESS 0)
   message(FATAL_ERROR "Native radar destination anchor changed")
  endif()
  string(REPLACE "${radar_destination_old}" "${radar_destination_new}" source_text "${source_text}")
  # FLD_A3 06071E3E initializer: 06071E7C, 06071E76/8C, 06071E8E/98.
  # Preserve the native 24 -> 10 direction segment and positive center offset.
  foreach(radar_init_pair IN ITEMS
    "mC_X = pTypedWorkArea->m8 + 0x30|mC_X = pTypedWorkArea->m8 + 0x60"
    "m34 = 0x18|m34 = 0x0A"
    "m28 = -0x1D|m28 = 0x1D")
   string(REPLACE "|" ";" radar_init_parts "${radar_init_pair}")
   list(GET radar_init_parts 0 radar_init_old)
   list(GET radar_init_parts 1 radar_init_new)
   string(FIND "${source_text}" "${radar_init_old}" radar_init_match)
   if(radar_init_match LESS 0)
    message(FATAL_ERROR "Native radar initializer anchor changed: ${radar_init_old}")
   endif()
   string(REPLACE "${radar_init_old}" "${radar_init_new}" source_text "${source_text}")
  endforeach()
  set(radar_begin "void fieldRadar_draw(s_FieldRadar* pThis)\n{")
  set(radar_end "    // Frame counter\n    pThis->m44++;")
  foreach(anchor IN ITEMS radar_begin radar_end)
   string(FIND "${source_text}" "${${anchor}}" radar_match)
   if(radar_match LESS 0)
    message(FATAL_ERROR "Native radar command ownership anchor changed: ${anchor}")
   endif()
  endforeach()
  string(REPLACE "${radar_begin}" "${radar_begin}\n    const auto lagiRadarBegin = graphicEngineStatus.m14_vdp1Context[0].m0_currentVdp1WriteEA;" source_text "${source_text}")
  string(REPLACE "${radar_end}" "    lagiMarkFieldRadarCommands(&*lagiRadarBegin, &*graphicEngineStatus.m14_vdp1Context[0].m0_currentVdp1WriteEA);\n${radar_end}" source_text "${source_text}")
 endif()
 if(relative_path STREQUAL "LCS.cpp")
  # 0607BD9A stores the orbit angle in the sparkle task (+10), NOT
  # dragon +EC. The local rotation already services its only consumer here.
  string(FIND "${source_text}" "pDragon->m_EC = rotation;" sparkle_flags_anchor)
  if(sparkle_flags_anchor LESS 0)
   message(FATAL_ERROR "Native sparkle lighting-control anchor changed")
  endif()
  string(REPLACE "pDragon->m_EC = rotation;"
   "// LAGI_SPARKLE_FLAGS_PRESERVED: orbit angle is not dragon lighting flags."
   source_text "${source_text}")
  set(sparkle_light_cleanup "getFieldTaskPtr()->m8_pSubFieldData->m338_pDragonTask->m_EB_useSpecialColor = 0;")
  string(FIND "${source_text}" "${sparkle_light_cleanup}" sparkle_cleanup_found)
  if(sparkle_cleanup_found LESS 0)
   message(FATAL_ERROR "Collection sparkle light cleanup anchor changed")
  endif()
  string(REPLACE "${sparkle_light_cleanup}"
   "${sparkle_light_cleanup}
    getFieldTaskPtr()->m8_pSubFieldData->m338_pDragonTask->mE4_sparkleScale = 0; // LAGI_TRAIL_LIGHT_CLEANUP"
   source_text "${source_text}")
  set(collection_offset_old "pThis->m2C_localOffset[2] = 0;")
  set(collection_offset_new "pThis->m2C_localOffset[2] = pThis->m34_randomizedLifetime; // LAGI_NATIVE_COLLECTION_RADIUS: 0607BAE4")
  set(collection_draw_old [=[        // TODO: FUN_0602f610 - draw billboard sprite at cameraSpacePos with scaledOpacity
        Unimplemented();]=])
  set(collection_draw_new [=[        // LAGI_NATIVE_COLLECTION_BURST: 0607BC06..52 -> 0602F610.
        std::array<sVec3_FP, 2> radial = {*pThis->m8_pPosition, cameraSpacePos};
        std::array<fixedPoint, 2> widths = {0, scaledOpacity};
        const u16 base = (pThis->m0_memoryArea.m4_characterArea - 0x25C00000) >> 3;
        quadColor colors;
        const auto colorData = gFLD_A3->getSaturnPtr(0x06094F64) + pThis->m1E_colorIndex * 8;
        for (unsigned corner = 0; corner < 4; ++corner)
            colors[corner] = readSaturnU16(colorData + corner * 2);
        displayRaySegment_2Width(radial, widths, base + 0x6B0, 0x031E, base + 0x1780, &colors, 8);]=])
  foreach(anchor IN ITEMS collection_offset_old collection_draw_old)
   string(FIND "${source_text}" "${${anchor}}" collection_match)
   if(collection_match LESS 0)
    message(FATAL_ERROR "Native collection burst anchor changed: ${anchor}")
   endif()
  endforeach()
  string(REPLACE "${collection_offset_old}" "${collection_offset_new}" source_text "${source_text}")
  string(REPLACE "${collection_draw_old}" "${collection_draw_new}" source_text "${source_text}")
  string(REPLACE "#include \"PDS.h\"" "#include \"PDS.h\"\n#include \"kernel/rayDisplay.h\"" source_text "${source_text}")
  set(radar_objects_anchor "void LCSTaskDrawSub5(s_LCSTask* r4)\n{")
  string(FIND "${source_text}" "${radar_objects_anchor}" radar_objects_match)
  if(radar_objects_match LESS 0)
   message(FATAL_ERROR "Native LCS radar marker anchor changed")
  endif()
  string(REPLACE "${radar_objects_anchor}"
   "${radar_objects_anchor}\n    lagiDrawFieldRadarObjectMarkers(r4); // LAGI_NATIVE_RADAR_OBJECTS: 0606E750"
   source_text "${source_text}")
 endif()
 if(relative_path STREQUAL "kernel/dialogTask.cpp")
  set(navigator_cancel_old "*pThis->mC_result = pThis->m2_defaultResult - 1;")
  set(navigator_cancel_new "*pThis->mC_result = -1; // LAGI_NATIVE_DIALOG_CANCEL: 0601DCA2/6")
  set(navigator_delete_old "void s_multiChoiceTask2_Delete(s_multiChoiceTask* pThis)\n{\n    clearMultiChoiceBox(pThis);")
  set(navigator_delete_new "${navigator_delete_old}\n    lagiReleaseFieldNavigatorDialog(pThis);")
  foreach(anchor IN ITEMS navigator_cancel_old navigator_delete_old)
   string(FIND "${source_text}" "${${anchor}}" navigator_dialog_match)
   if(navigator_dialog_match LESS 0)
    message(FATAL_ERROR "Native navigator dialog anchor changed: ${anchor}")
   endif()
  endforeach()
  # Restore the native multi-page dialog arrows using Azel's existing COMMON
  # VDP1 cursor sprites (same records, positions and palette as battle items).
  set(dialog_page_arrows_old [=[
    if (pThis->m3_quantity > 0)
    {
        assert(0);
    }

    if (pThis->m4_quantityMax > pThis->m3_quantity)
    {
        assert(0);
    }]=])
  set(dialog_page_arrows_new [=[
    if (pThis->m3_quantity > 0)
    {
        drawMultiChoiceVdp1Cursor((pThis->m14_x + 2) * 8,
            (pThis->m16_y * 8 + (pThis->m1C_height * 8) / 2) - 8,
            gCommonFile->getSaturnPtr(0x21003A), 0x760);
    }

    if (pThis->m4_quantityMax > pThis->m3_quantity)
    {
        drawMultiChoiceVdp1Cursor((pThis->m14_x + pThis->m1A_width - 2) * 8,
            (pThis->m16_y * 8 + (pThis->m1C_height * 8) / 2) - 8,
            gCommonFile->getSaturnPtr(0x210030), 0x760);
    }]=])
  string(FIND "${source_text}" "${dialog_page_arrows_old}" dialog_page_arrows_found)
  if(dialog_page_arrows_found LESS 0)
   message(FATAL_ERROR "Native multi-page dialog drawing anchor changed")
  endif()
  string(REPLACE "${dialog_page_arrows_old}" "${dialog_page_arrows_new}" source_text "${source_text}")
  string(REPLACE "${navigator_cancel_old}" "${navigator_cancel_new}" source_text "${source_text}")
  string(REPLACE "${navigator_delete_old}" "${navigator_delete_new}" source_text "${source_text}")
 endif()
 string(REPLACE
  "#include \"PDS.h\""
  "#include \"lagi/lagi_azel_upstream_prelude.h\""
  source_text
  "${source_text}"
 )

 # Native map Update (0607CDC2): +20 is target +18, and the final
 # visibility test reads byte +8D, not the received-item word +88.
 # Scope this to maps: aliasing normal-box callback status changed its
 # early-return behavior and was rejected by hardware testing.
 if(relative_path STREQUAL "field/fieldItemBox_type1.cpp")
  string(FIND "${source_text}" "(pThis->m8D_visibilityFlag != 0)" map_visibility_anchor)
  if(map_visibility_anchor LESS 0)
   message(FATAL_ERROR "Native map visibility anchor changed")
  endif()
  string(REPLACE "pThis->m20" "pThis->m8_LCSTarget.m18_diableFlags" source_text "${source_text}")
  string(REPLACE "(pThis->m88_poseIdx == 0)" "(pThis->m8D_visibilityFlag != 0)" source_text "${source_text}")
 endif()

 # The shared particle task serves both map pickups and save stations.
 # Maps emit only before their accepted collection transition; station
 # activation retains its existing nonzero-state gate.
 if(relative_path STREQUAL "field/fieldItemBox_type2.cpp")
  string(REGEX MATCHALL "if \\(pParent->mEA_state == 0\\)" map_particle_gates "${source_text}")
  list(LENGTH map_particle_gates map_particle_gate_count)
  if(NOT map_particle_gate_count EQUAL 2)
   message(FATAL_ERROR "Shared map/station particle Update/Draw gates changed")
  endif()
  string(REPLACE "if (pParent->mEA_state == 0)"
   "if (pParent->m8B_LCSType == 1 ? pParent->mEA_state != 0 : pParent->mEA_state == 0) // LAGI_MAP_PARTICLE_GATE"
   source_text "${source_text}")
 endif()

 # During Ruins-only bring-up, retain Azel's original module-manager state
 # machine and gameStatusTable, but do not make unintegrated overlays hard link
 # dependencies merely because they appear in overlayDispatchTable. The current
 # direct-boot task graph already owns TWN_RUIN; the only overlay it must
 # dispatch for 0.030-alpha is Azel's movie overlay. Once full-game overlay
 # integration lands, disabling LAGI_AZEL_RUINS_LINK_TRIM restores the upstream
 # dispatch table unchanged.
 if(relative_path STREQUAL "kernel/moduleManager.cpp" AND LAGI_AZEL_RUINS_LINK_TRIM)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_module_exit_fade.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_module_exit_fade.inc" module_exit_fade_service)
  if(LAGI_WORLD_MAP_BRINGUP)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_world_movie_exit.inc")
   file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_world_movie_exit.inc" world_movie_exit_service)
   # MAIN status 0A branches through 06027DFC, setting desired rider 2
   # before the common transition reload at 06028482.
   string(REPLACE "        mainGameState.clearBit(13 * 8 + 0);\n        setNextGameStatus(0x4F);\n        break;"
    "        mainGameState.clearBit(13 * 8 + 0);\n        setNextGameStatus(0x4F);\n        loadRider2IfChanged(2);\n        return 0;"
    source_text "${source_text}")
   set(world_movie_exit_anchor "    case 0x4A: // load savegame?")
   string(FIND "${source_text}" "${world_movie_exit_anchor}" world_movie_exit_found)
   if(world_movie_exit_found LESS 0)
    message(FATAL_ERROR "Native module-manager WORLD movie exit boundary changed")
   endif()
   string(REPLACE "${world_movie_exit_anchor}"
    "${world_movie_exit_service}\n${world_movie_exit_anchor}" source_text "${source_text}")
  endif()
  set(module_exit_fade_anchor "void moduleManager_Draw(s_moduleManager* pWorkArea)\n{")
  string(FIND "${source_text}" "${module_exit_fade_anchor}" module_exit_fade_found)
  if(module_exit_fade_found LESS 0)
   message(FATAL_ERROR "Native module-manager exit-fade boundary changed")
  endif()
  string(REPLACE "${module_exit_fade_anchor}"
   "${module_exit_fade_service}\n${module_exit_fade_anchor}\n    if (pWorkArea->state == 0 && lagiWaitForModuleExitFade(pWorkArea)) return; // LAGI_MODULE_EXIT_FADE"
   source_text "${source_text}")
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/platform.h\"\n#include \"lagi/azel_save_platform.h\""
   source_text "${source_text}")

  string(REPLACE
   "p_workArea(*overlayDispatchTable[])(p_workArea, s32) = {\n    loadMovieOverlay,   // 0: movie\n    loadTown,           // 1: town\n    loadTown2,          // 2: town (alt entry)\n    loadField,          // 3: field\n    loadBattle,         // 4: battle\n    loadWorldOverlay,   // 5: worldmap\n    NULL,               // 6: unused\n    NULL,               // 7: unused\n    NULL,               // 8: unused\n    initLoadSavegameScreen, // 9: save/load screen\n    NULL,\n};"
   "p_workArea(*overlayDispatchTable[])(p_workArea, s32) = {\n    loadMovieOverlay,   // 0: movie\n    loadTown,           // 1: town - authentic 0.040 boot path\n    loadTown2,          // 2: town alt - authentic 0.040 boot path\n    loadField,          // 3: field - D5 name entry\n    NULL,               // 4: battle - deferred until flight milestone\n    NULL,               // 5: worldmap - deferred\n    NULL,               // 6: unused\n    NULL,               // 7: unused\n    NULL,               // 8: unused\n    initLoadSavegameScreen, // 9: native Azel save/load screen\n    NULL,\n};"
   source_text "${source_text}")

  string(REPLACE
   "        if (gGameStatus.m6_previousGameStatus == 74)"
   "        if (gGameStatus.m6_previousGameStatus == 74 || lagiAzelSaveConsumeInGameLoad())"
   source_text "${source_text}")
  if(LAGI_BATTLE_EXECUTE_A3)
   string(REPLACE "p_workArea(*overlayDispatchTable[])"
    "p_workArea lagiLoadNativeWorldBoundary(p_workArea,s32);\np_workArea(*overlayDispatchTable[])"
    source_text "${source_text}")
   string(REPLACE "    NULL,               // 6: unused"
    "    lagiLoadNativeWorldBoundary, // 6: native WORLD.PRG boundary; display/travel deferred"
    source_text "${source_text}")
   string(REPLACE "// 5: worldmap - deferred" "// 5: native CHANGE.PRG - deferred" source_text "${source_text}")
   string(REPLACE "// 0x4F return to title" "// 0x4F native WORLD.PRG (mode 6)" source_text "${source_text}")
   string(REPLACE "    NULL,               // 4: battle - deferred until flight milestone"
    "    loadBattle,         // 4: native story battle, COMMON selects encounter"
    source_text "${source_text}")
  endif()

  # Trace entry into module-manager state 1 before any transition helper.
  # Bracket-quoted CMake strings keep the generated C++ diagnostics readable
  # and avoid escaping ambiguity inside nested string literals.
  string(REPLACE
   [=[case 1:
        if ((gGameStatus.m8_nextGameStatus == 0) && pWorkArea->mC)]=]
   [=[case 1:
        lagi::platform::logging::writef("[AzelMM] enter state1 current=0x%02X next=0x%02X m2=%d mC=0x%08X\n", static_cast<unsigned int>(gGameStatus.m4_gameStatus), static_cast<unsigned int>(gGameStatus.m8_nextGameStatus), static_cast<int>(gGameStatus.m2), static_cast<unsigned int>(pWorkArea->mC));
        if ((gGameStatus.m8_nextGameStatus == 0) && pWorkArea->mC)]=]
   source_text "${source_text}")

  string(REPLACE
   [=[if ((gGameStatus.m8_nextGameStatus == 0) && pWorkArea->mC)
        {
            assert(0);
        }]=]
   [=[if ((gGameStatus.m8_nextGameStatus == 0) && pWorkArea->mC)
        {
            lagi::platform::logging::writef("[AzelMM] ASSERT path: next=0 and mC non-null\n");
            assert(0);
        }]=]
   source_text "${source_text}")

  string(REPLACE
   [=[else
        {
            if (gGameStatus.m2 == 0)]=]
   [=[else
        {
            lagi::platform::logging::writef("[AzelMM] state1 before status exit current=0x%02X m2=%d\n", static_cast<unsigned int>(gGameStatus.m4_gameStatus), static_cast<int>(gGameStatus.m2));
            if (gGameStatus.m2 == 0)]=]
   source_text "${source_text}")

  # Pinpoint the direct-boot town -> movie handoff. These diagnostics are
  # confined to the generated Vita copy and do not alter Azel decisions.
  string(REPLACE
   [=[case 4: // ruins
        setNextGameStatus(5);
        break;]=]
   [=[case 4: // ruins
        lagi::platform::logging::writef("[AzelMM] status4 before setNext(5)\n");
        setNextGameStatus(5);
        lagi::platform::logging::writef("[AzelMM] status4 after setNext next=0x%02X\n", static_cast<unsigned int>(gGameStatus.m8_nextGameStatus));
        break;]=]
   source_text "${source_text}")

  string(REPLACE
   [=[if ((gGameStatus.m2 == 0) && (gGameStatus.m6_previousGameStatus != 0x4F))
            {
                initFileLayoutTable();
            }]=]
   [=[if ((gGameStatus.m2 == 0) && (gGameStatus.m6_previousGameStatus != 0x4F))
            {
                lagi::platform::logging::writef("[AzelMM] before initFileLayoutTable next=0x%02X\n", static_cast<unsigned int>(gGameStatus.m8_nextGameStatus));
                initFileLayoutTable();
                lagi::platform::logging::writef("[AzelMM] after initFileLayoutTable\n");
            }]=]
   source_text "${source_text}")

  string(REPLACE
   [=[fadeOutAllSequences();
        case 0xC:]=]
   [=[lagi::platform::logging::writef("[AzelMM] before fadeOutAllSequences\n");
            fadeOutAllSequences();
            lagi::platform::logging::writef("[AzelMM] after fadeOutAllSequences\n");
        case 0xC:]=]
   source_text "${source_text}")

  string(REPLACE
   [=[fadePalette(&g_fadeControls.m0_fade0, convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color), 0, 30);
            fadePalette(&g_fadeControls.m24_fade1, convertColorToU32ForFade(g_fadeControls.m24_fade1.m0_color), 0, 30);]=]
   [=[lagi::platform::logging::writef("[AzelMM] before transition fadePalette\n");
            fadePalette(&g_fadeControls.m0_fade0, convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color), 0, 30);
            fadePalette(&g_fadeControls.m24_fade1, convertColorToU32ForFade(g_fadeControls.m24_fade1.m0_color), 0, 30);
            lagi::platform::logging::writef("[AzelMM] after transition fadePalette\n");]=]
   source_text "${source_text}")

  # The battle-manager override is irrelevant to the direct-boot Ruins/movie
  # path and would otherwise retain the unintegrated battle manager solely as
  # a linker dependency. Full builds keep the original condition.
  string(REPLACE
   "if ((readSaturnS8(gCommonFile->getSaturnPtr(0x212EAC + gGameStatus.m4_gameStatus * 2)) == 4) && (gBattleManager->mE == 2))"
   "if (false)"
   source_text "${source_text}")

  if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3 AND LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_story_exit.cmake"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_story_exit.inc")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_story_exit.cmake")
   file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_story_exit.inc" garil_story_exit_service)
   lagi_adapt_garil_story_exit("${source_text}" "${garil_story_exit_service}" source_text)
  endif()

  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_owner.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_owner.cmake")
   lagi_adapt_e021_owner_guard("${source_text}" source_text)
   if(LAGI_E021_ACTIVATE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_dispatch.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_dispatch.cmake")
    lagi_adapt_e021_module_dispatch("${source_text}" source_text)
    if(LAGI_E022_ACTIVATE)
     set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_dispatch.cmake")
     include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_dispatch.cmake")
     lagi_adapt_e022_module_dispatch("${source_text}" source_text)
    endif()
   endif()
  endif()
 elseif(relative_path STREQUAL "kernel/moduleManager.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_owner.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_owner.cmake")
  lagi_adapt_e021_owner_guard("${source_text}" source_text)

 # Correct two incomplete VDP2 color-offset reconstructions in the generated
 # Vita copy. Saturn CLOFEN bit 0 is NBG0; m45_COEN must control that bit,
 # not the unrelated CCRNA ratio register.
 elseif(relative_path STREQUAL "VDP2.cpp")
  # P1.3C.3B.3C: audit only; full comparison remains authoritative.
  string(PREPEND source_text "#include \"lagi/vdp2_dirty_audit.h\"\n")
  set(dirty_old_0 [=[void setVdp2VramU16(u32 offset, u16 value)
{
    *(u8*)getVdp2Vram(offset) = (value >> 8) & 0xFF;
    *(u8*)getVdp2Vram(offset+1) = value & 0xFF;
}]=])
  set(dirty_new_0 [=[void setVdp2VramU16(u32 offset, u16 value)
{
    *(u8*)getVdp2Vram(offset) = (value >> 8) & 0xFF;
    *(u8*)getVdp2Vram(offset+1) = value & 0xFF;
    lagi::vdp2_dirty::markVramScalar<2>(offset);
}]=])
  string(FIND "${source_text}" "${dirty_old_0}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 0 changed")
  endif()
  string(REPLACE "${dirty_old_0}" "${dirty_new_0}" source_text "${source_text}")
  set(dirty_old_1 [=[void setVdp2VramU8(u32 offset, u8 value)
{
    *(u8*)getVdp2Vram(offset) = value;
}]=])
  set(dirty_new_1 [=[void setVdp2VramU8(u32 offset, u8 value)
{
    *(u8*)getVdp2Vram(offset) = value;
    lagi::vdp2_dirty::markVramScalar<1>(offset);
}]=])
  string(FIND "${source_text}" "${dirty_old_1}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 1 changed")
  endif()
  string(REPLACE "${dirty_old_1}" "${dirty_new_1}" source_text "${source_text}")
  set(dirty_old_2 [=[void setVdp2VramU32(u32 offset, u32 value)
{
    *(u8*)getVdp2Vram(offset) = (value >> 24) & 0xFF;
    *(u8*)getVdp2Vram(offset + 1) = (value >> 16) & 0xFF;
    *(u8*)getVdp2Vram(offset + 2) = (value >> 8) & 0xFF;
    *(u8*)getVdp2Vram(offset + 3) = value & 0xFF;
}]=])
  set(dirty_new_2 [=[void setVdp2VramU32(u32 offset, u32 value)
{
    *(u8*)getVdp2Vram(offset) = (value >> 24) & 0xFF;
    *(u8*)getVdp2Vram(offset + 1) = (value >> 16) & 0xFF;
    *(u8*)getVdp2Vram(offset + 2) = (value >> 8) & 0xFF;
    *(u8*)getVdp2Vram(offset + 3) = value & 0xFF;
    lagi::vdp2_dirty::markVramScalar<4>(offset);
}]=])
  string(FIND "${source_text}" "${dirty_old_2}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 2 changed")
  endif()
  string(REPLACE "${dirty_old_2}" "${dirty_new_2}" source_text "${source_text}")
  set(dirty_old_3 [=[void clearVdp2VRam(u32 offset, u32 size)
{
    u8* output = VDP2_VRamStart + offset;
    for (u32 i = 0; i < size; i++)
    {
        *(output++) = 0;
    }
}]=])
  set(dirty_new_3 [=[void clearVdp2VRam(u32 offset, u32 size)
{
    u8* output = VDP2_VRamStart + offset;
    for (u32 i = 0; i < size; i++)
    {
        *(output++) = 0;
    }
    lagi::vdp2_dirty::markDestination(VDP2_VRamStart + offset, size);
}]=])
  string(FIND "${source_text}" "${dirty_old_3}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 3 changed")
  endif()
  string(REPLACE "${dirty_old_3}" "${dirty_new_3}" source_text "${source_text}")
  set(dirty_old_4 [=[void clearVdp2CRam(u32 offset, u32 size)
{
    u8* output = VDP2_CRamStart + offset;
    for (u32 i = 0; i < size; i++)
    {
        *(output++) = 0;
    }
}]=])
  set(dirty_new_4 [=[void clearVdp2CRam(u32 offset, u32 size)
{
    u8* output = VDP2_CRamStart + offset;
    for (u32 i = 0; i < size; i++)
    {
        *(output++) = 0;
    }
    lagi::vdp2_dirty::markDestination(VDP2_CRamStart + offset, size);
}]=])
  string(FIND "${source_text}" "${dirty_old_4}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 4 changed")
  endif()
  string(REPLACE "${dirty_old_4}" "${dirty_new_4}" source_text "${source_text}")
  set(dirty_old_5 [=[    unpackGraphicsToVDP2(fontFile, VDP2_VRamStart);]=])
  set(dirty_new_5 [=[    unpackGraphicsToVDP2(fontFile, VDP2_VRamStart);
    lagi::vdp2_dirty::invalidate();]=])
  string(FIND "${source_text}" "${dirty_old_5}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 5 changed")
  endif()
  string(REPLACE "${dirty_old_5}" "${dirty_new_5}" source_text "${source_text}")
  set(dirty_old_6 [=[    memset(getVdp2Vram(vdp2TextMemoryOffset), 0, 0x10 * 0x100);]=])
  set(dirty_new_6 [=[    memset(getVdp2Vram(vdp2TextMemoryOffset), 0, 0x10 * 0x100);
    lagi::vdp2_dirty::markDestination(getVdp2Vram(vdp2TextMemoryOffset), 0x10 * 0x100);]=])
  string(FIND "${source_text}" "${dirty_old_6}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 6 changed")
  endif()
  string(REPLACE "${dirty_old_6}" "${dirty_new_6}" source_text "${source_text}")
  set(dirty_old_7 [=[    checkCramInvalidation(target, size);]=])
  set(dirty_new_7 [=[    lagi::vdp2_dirty::markDestination(target, size);
    checkCramInvalidation(target, size);]=])
  string(FIND "${source_text}" "${dirty_old_7}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 7 changed")
  endif()
  string(REPLACE "${dirty_old_7}" "${dirty_new_7}" source_text "${source_text}")
  set(dirty_old_8 [=[            memcpy_dma(pTransfert->m0_source[0], pTransfert->m8_destination, pTransfert->mC_size * 0x10);]=])
  set(dirty_new_8 [=[            memcpy_dma(pTransfert->m0_source[0], pTransfert->m8_destination, pTransfert->mC_size * 0x10);
            lagi::vdp2_dirty::markDestination(pTransfert->m8_destination, pTransfert->mC_size * 0x10);]=])
  string(FIND "${source_text}" "${dirty_old_8}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 8 changed")
  endif()
  string(REPLACE "${dirty_old_8}" "${dirty_new_8}" source_text "${source_text}")
  set(dirty_old_9 [=[            memcpy_dma(pTransfert->m0_source[vdp2Controls.m0_doubleBufferIndex], pTransfert->m8_destination, pTransfert->mC_size * 0x10);]=])
  set(dirty_new_9 [=[            memcpy_dma(pTransfert->m0_source[vdp2Controls.m0_doubleBufferIndex], pTransfert->m8_destination, pTransfert->mC_size * 0x10);
            lagi::vdp2_dirty::markDestination(pTransfert->m8_destination, pTransfert->mC_size * 0x10);]=])
  string(FIND "${source_text}" "${dirty_old_9}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 9 changed")
  endif()
  string(REPLACE "${dirty_old_9}" "${dirty_new_9}" source_text "${source_text}")
  set(dirty_old_10 [=[void reinitVdp2()
{]=])
  set(dirty_new_10 [=[void reinitVdp2()
{
    lagi::vdp2_dirty::invalidate();]=])
  string(FIND "${source_text}" "${dirty_old_10}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 10 changed")
  endif()
  string(REPLACE "${dirty_old_10}" "${dirty_new_10}" source_text "${source_text}")
  set(dirty_old_11 [=[    u8* r14 = vdp2FontBase + (index << 7);]=])
  set(dirty_new_11 [=[    u8* r14 = vdp2FontBase + (index << 7);
    lagi::vdp2_dirty::markDestination(r14, 128);]=])
  string(FIND "${source_text}" "${dirty_old_11}" dirty_anchor)
  if(dirty_anchor LESS 0)
   message(FATAL_ERROR "VDP2 dirty audit anchor 11 changed")
  endif()
  string(REPLACE "${dirty_old_11}" "${dirty_new_11}" source_text "${source_text}")
  string(APPEND source_text [=[

#if LAGI_VDP2_DIRTY_AUDIT
void lagi::vdp2_dirty::markDestination(const void* destination,std::size_t bytes)
{
    const auto address=reinterpret_cast<std::uintptr_t>(destination);
    candidates.intersection(address,bytes,reinterpret_cast<std::uintptr_t>(vdp2Ram),0,vramBlocks);
    candidates.intersection(address,bytes,reinterpret_cast<std::uintptr_t>(vdp2CRam),vramBlocks,1);
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    textCandidates.intersection(address,bytes,reinterpret_cast<std::uintptr_t>(vdp2Ram),0,vramBlocks);
    textCandidates.intersection(address,bytes,reinterpret_cast<std::uintptr_t>(vdp2CRam),vramBlocks,1);
#endif
}
#endif
]=])
  # Native 06025EB8 uses column-major ownership (x*64+y), unlike row-major
  # VRAM. 06025F06/0E normalize both coordinates to the glyph origin.
  set(glyph_clear_read "    u16 var0 = characterMap2[(y << 6) + x];")
  set(glyph_clear_old [=[    u16* var_14 = characterMap2 + ((x - (r13 & 1)) << 7);
    y -= (2 & r13) >> 1;
    var0 = (y << 1);
    *(var_14 + (var0 >> 1)) = 0;

    u16* var_10 = characterMap2 + ((x + 1) << 7);
    *(var_10 + (var0 >> 1)) = 0;
    *(var_14 + (y + 1)) = 0;

    *(var_10 + (y + 1)) = 0;]=])
  set(glyph_clear_new [=[    // LAGI_NATIVE_GLYPH_CLEAR: 06025F00..06025F6E.
    x -= r13 & 1;
    y -= (r13 & 2) >> 1;
    characterMap2[x * 64 + y] = 0;
    characterMap2[(x + 1) * 64 + y] = 0;
    characterMap2[x * 64 + y + 1] = 0;
    characterMap2[(x + 1) * 64 + y + 1] = 0;]=])
  foreach(glyph_clear_anchor IN ITEMS glyph_clear_read glyph_clear_old)
   string(FIND "${source_text}" "${${glyph_clear_anchor}}" glyph_clear_match)
   if(glyph_clear_match LESS 0)
    message(FATAL_ERROR "Native glyph-clear anchor changed: ${glyph_clear_anchor}")
   endif()
  endforeach()
  string(REPLACE "${glyph_clear_read}" "    u16 var0 = characterMap2[x * 64 + y];" source_text "${source_text}")
  string(REPLACE "${glyph_clear_old}" "${glyph_clear_new}" source_text "${source_text}")
  # 06025780 identifies context base 060525D0; +8 is global string table.
  set(global_substitution_old [=[void printVdp2StringSub2(s32 r4)
{
    Unimplemented();
}]=])
  set(global_substitution_new [=[void printVdp2String(s_stringStatusQuery* vars);
void printVdp2StringSub2(s_stringStatusQuery* vars, s32 index)
{
    if (index < 0 || index >= vdp2StringContext2.m0_numEntries ||
        !vdp2StringContext2.m8_globalStrings) return;
    const char* text = vdp2StringContext2.m8_globalStrings[index];
    if (!text || !*text) return;
    const char* outer = vars->m20_string;
    const auto alignment = vars->m2C;
    vars->m20_string = text;
    // Substitute at the live cursor; do not center the inserted fragment again.
    vars->m2C &= ~1;
    printVdp2String(vars); // LAGI_NATIVE_GLOBAL_STRING_SUBSTITUTION
    vars->m20_string = outer;
    vars->m2C = alignment;
}]=])
  string(FIND "${source_text}" "${global_substitution_old}" global_substitution_offset)
  if(global_substitution_offset LESS 0)
   message(FATAL_ERROR "Native global-string substitution adapter missing")
  endif()
  string(REPLACE "${global_substitution_old}" "${global_substitution_new}" source_text "${source_text}")
  string(REPLACE "printVdp2StringSub2(*(vars->m20_string++) - 0x30);"
   "printVdp2StringSub2(vars, *(vars->m20_string++) - 0x30);\n                r11 = (printVdp2StringTable[vars->m28] << 12) + 0x63;"
   source_text "${source_text}")
  string(APPEND source_text [=[

bool lagiGlobalStringTableEntryHasText(int index)
{
    if (index < 0 || index >= vdp2StringContext2.m0_numEntries ||
        !vdp2StringContext2.m8_globalStrings) return false;
    const char* text = vdp2StringContext2.m8_globalStrings[index];
    return text && static_cast<unsigned char>(text[0]) != 0;
}
]=])
  # Native 06024FB0 links the old tail to the newly loaded font. Without
  # that link, font indices are reused and setActiveFont cannot find them.
  set(font_link_old "    pNew->pPrevious = pOld;\n    pNew->pNext = NULL;\n    pNew->m14 = pData[1];")
  set(font_link_new "    pNew->pPrevious = pOld;\n    pNew->pNext = NULL;\n    pNew->m14 = pData[1];\n    pNew->m15 = 0; // Native 06024F88: no ownership flags on borrowed font data.\n    pOld->pNext = pNew; // LAGI_NATIVE_FONT_LINK: native 06024FB0.")
  string(FIND "${source_text}" "${font_link_old}" font_link_position)
  if(font_link_position LESS 0)
   message(FATAL_ERROR "Native VDP2 font-list adapter target changed")
  endif()
  string(REPLACE "${font_link_old}" "${font_link_new}" source_text "${source_text}")
  set(font_rect_old "    PDS_unimplemented(\"clearVdp2TextMemoryRect\");")
  set(font_rect_new "    // LAGI_NATIVE_FONT_RECT: native 06025166, 64 cells/row, 16-bit cells.\n    if (r6 <= 0 || r7 <= 0) return;\n    for (s32 row = 0; row < r7; ++row) {\n        auto* dest = getVdp2Vram(0x6000 + ((r5 + row) * 64 + r4) * 2);\n        memset(dest, 0, r6 * 2);\n        lagi::vdp2_dirty::markDestination(dest, r6 * 2);\n    }")
  string(FIND "${source_text}" "${font_rect_old}" font_rect_position)
  if(font_rect_position LESS 0)
   message(FATAL_ERROR "Native font rectangle-clear target changed")
  endif()
  string(REPLACE "${font_rect_old}" "${font_rect_new}" source_text "${source_text}")
  set(font_bottom_left_old "                characterMap2[vars->m0_cursorX * 0x40 + vars->m4_cursorY] = characterSprite + 2;")
  set(font_bottom_left_new "                characterMap2[vars->m0_cursorX * 0x40 + vars->m4_cursorY + 1] = characterSprite + 2; // LAGI_NATIVE_FONT_BOTTOM_LEFT: 06025DA0.")
  string(FIND "${source_text}" "${font_bottom_left_old}" font_bottom_left_position)
  if(font_bottom_left_position LESS 0)
   message(FATAL_ERROR "Native font bottom-left map target changed")
  endif()
  string(REPLACE "${font_bottom_left_old}" "${font_bottom_left_new}" source_text "${source_text}")
  string(REPLACE
   "void printVdp2Number3(s_stringStatusQuery* vars, int value, int length)\n{\n    Unimplemented();\n}"
   [=[int loadExtendedCharacter(u16 character);

void printVdp2Number3(s_stringStatusQuery* vars, int value, int length)
{
    // LAGI_NATIVE_NUMBER_PRINT: native 060258C0..06025AC4.
    u16 digits[11]{};
    int first = 11;
    u32 magnitude = static_cast<u32>(value);
    if (value < 0) magnitude = 0u - magnitude;
    do
    {
        digits[--first] = static_cast<u16>(0x8002 + magnitude % 10);
        magnitude /= 10;
    } while (magnitude);
    if (value < 0) digits[--first] = 0x8041;
    // Native storage holds eleven characters; callers request widths 2/3.
    if (length > 11) length = 11;
    while (length > 0 && 11 - first < length) digits[--first] = 0;
    const u32 palette = printVdp2StringTable[vars->m28] * 0x1000 + 0x400;
    for (int i = first; i < 11; ++i)
    {
        const u16 glyph = static_cast<u16>(loadExtendedCharacter(digits[i] ? digits[i] : 0x8001));
        const u16 tile = static_cast<u16>(palette + glyph * 4);
        const u32 offset = vars->m24_vdp2MemoryOffset;
        setVdp2VramU16(offset, tile);
        setVdp2VramU16(offset + 2, tile + 1);
        setVdp2VramU16(offset + 0x80, tile + 2);
        setVdp2VramU16(offset + 0x82, tile + 3);
        const int x = vars->m0_cursorX;
        const int y = vars->m4_cursorY;
        characterMap2[x * 64 + y] = tile;
        characterMap2[(x + 1) * 64 + y] = tile + 1;
        characterMap2[x * 64 + y + 1] = tile + 2;
        characterMap2[(x + 1) * 64 + y + 1] = tile + 3;
        vars->m24_vdp2MemoryOffset += 4;
        vars->m0_cursorX += 2;
    }
}]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_NATIVE_NUMBER_PRINT")
   message(FATAL_ERROR "Native VDP2 number printer target changed")
  endif()
  string(REPLACE
   "s32 resetVdp2StringsSub1(u16* pData)"
   [=[// LAGI_NATIVE_FONT_UNLOAD: 0602502C, 060250E0 and 060250E6.
static void lagiAzelReleaseFont(sVdp2StringControl* font)
{
    if (!font || !font->m8) return;
    if (font->m15 & 1) freeHeap(font->m8);
    if (font->pPrevious)
    {
        if (pVdp2StringControl == font)
        {
            pVdp2StringControl = font->pPrevious;
            font->pPrevious->pNext = font->pNext;
        }
        else
        {
            if (font->pNext) font->pNext->pPrevious = font->pPrevious;
            font->pPrevious->pNext = font->pNext;
        }
        freeHeap(font);
    }
    resetCharacterMaps();
}

void lagiAzelUnloadCurrentFont()
{
    lagiAzelReleaseFont(pVdp2StringControl);
}

void lagiAzelUnloadFontByIndex(u32 index)
{
    auto* font = &vdp2StringControlBuffer;
    while (font && font->m0_index != index) font = font->pNext;
    lagiAzelReleaseFont(font);
}

s32 resetVdp2StringsSub1(u16* pData)]=]
   source_text "${source_text}")
  # Azel owns a 512 KiB vdp2Ram buffer. Its reconstructed 2 MiB mask can
  # return pointers outside that allocation; wrap to the actual VRAM size.
  string(REPLACE
   "return vdp2Ram + (offset & 0x1FFFFF);"
   "return vdp2Ram + (offset & (sizeof(vdp2Ram) - 1u));"
   source_text "${source_text}")
  if(NOT source_text MATCHES "sizeof\\(vdp2Ram\\) - 1u")
   message(FATAL_ERROR "VDP2 VRAM address adapter did not apply")
  endif()
  # MAIN 06032320 clears only 000..10F: reinit retains the color-offset tail.
  string(REPLACE "memset(pRegisters, 0, sizeof(s_VDP2Regs));"
   "memset(pRegisters, 0, offsetof(s_VDP2Regs, m110_CLOFEN)); // LAGI_NATIVE_COLOR_TAIL"
   source_text "${source_text}")
  # Configuration 45 is a color ratio, despite the reconstructed COEN name.
  # MAIN NBG1 case45 at 06033382 writes CCRNA's high byte, not CLOFEN.
  string(REPLACE
   "vdp2Controls.m4_pendingVdp2Regs->m110_CLOFEN = (vdp2Controls.m4_pendingVdp2Regs->m110_CLOFEN & ~0x2) | (arg << 1);"
   "vdp2Controls.m4_pendingVdp2Regs->m108_CCRNA = (vdp2Controls.m4_pendingVdp2Regs->m108_CCRNA & 0xE0FF) | (arg << 8); // LAGI_NATIVE_NBG1_RATIO"
   source_text "${source_text}")

  # Original setupNBG3 also accepts all seven high-byte WCTLB controls.
  # MENUBK setup uses 33/34/35/37/38; the reconstruction asserted on them.
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_vdp2_window.h\""
   source_text "${source_text}")
  set(nbg3_window_old [=[        case m40_CAOS:
            vdp2Controls.m4_pendingVdp2Regs->mE4_CRAOFA = (vdp2Controls.m4_pendingVdp2Regs->mE4_CRAOFA & 0x8FFF) | (arg << 12);
            break;
        default:]=])
  set(nbg3_window_new [=[        case m40_CAOS:
            vdp2Controls.m4_pendingVdp2Regs->mE4_CRAOFA = (vdp2Controls.m4_pendingVdp2Regs->mE4_CRAOFA & 0x8FFF) | (arg << 12);
            break;
        case 33: case 34: case 35: case 36: case 37: case 38: case 39:
            vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB = lagi::native_nbg3_window(
                vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB, command, arg);
            break;
        default:]=])
  string(FIND "${source_text}" "${nbg3_window_old}" nbg3_window_offset)
  if(nbg3_window_offset LESS 0)
   message(FATAL_ERROR "Native NBG3 window adapter missing")
  endif()
  string(REPLACE "${nbg3_window_old}" "${nbg3_window_new}" source_text "${source_text}")
  set(nbg2_window_old [=[        case m34_W0E:
            vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB = (vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB & 0xFFFD) | (arg << 1);
            break;
        case m37_W0A:
            vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB = (vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB & 0xFFFE) | (arg << 0);
            break;]=])
  set(nbg2_window_new [=[        case 33: case 34: case 35: case 36: case 37: case 38: case 39:
            vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB = lagi::native_nbg2_window(
                vdp2Controls.m4_pendingVdp2Regs->mD2_WCTLB, command, arg);
            break;]=])
  string(FIND "${source_text}" "${nbg2_window_old}" nbg2_window_offset)
  if(nbg2_window_offset LESS 0)
   message(FATAL_ERROR "Native NBG2 window adapter missing")
  endif()
  string(REPLACE "${nbg2_window_old}" "${nbg2_window_new}" source_text "${source_text}")

  # MAIN 06032348..0603234A stores 0x00001300 at register offset0x0C:
  # VRSIZE=0, RAMCTL=0x1300 (CRAM mode1, split VRAM A and B).
  # The reconstruction's memset omitted RAMCTL. Restore the shared native
  # default before overlay-specific low-byte rotation-bank roles are applied.
  set(vdp2_reset_anchor "    memset(pRegisters, 0, offsetof(s_VDP2Regs, m110_CLOFEN)); // LAGI_NATIVE_COLOR_TAIL")
  string(FIND "${source_text}" "${vdp2_reset_anchor}" vdp2_reset_found)
  if(vdp2_reset_found LESS 0)
   message(FATAL_ERROR "Native VDP2 reset register boundary changed")
  endif()
  string(REPLACE "${vdp2_reset_anchor}" "${vdp2_reset_anchor}\n    pRegisters->mE_RAMCTL = 0x1300; // MAIN 060323DE" source_text "${source_text}")
  # reinitVdp2() resets the register copies to zero, but the fade controller
  # intentionally survives across module/front-end setup. Republish the live
  # fade-channel colors immediately so newly constructed layers remain at the
  # current black/white offset during preload instead of flashing full-bright
  # until the next fade interrupt updates the registers.
  string(REPLACE
   "void reinitVdp2()\n{\n    vdp2Controls.m0_doubleBufferIndex = 0;\n    vdp2Controls.m4_pendingVdp2Regs = &vdp2Controls.m20_registers[0];\n\n    resetVdp2RegsCopies();"
   "void reinitVdp2()\n{\n    vdp2Controls.m0_doubleBufferIndex = 0;\n    vdp2Controls.m4_pendingVdp2Regs = &vdp2Controls.m20_registers[0];\n\n    resetVdp2RegsCopies();\n\n    const int fadeAR = g_fadeControls.m0_fade0.m0_color[0].getInteger();\n    const int fadeAG = g_fadeControls.m0_fade0.m0_color[1].getInteger();\n    const int fadeAB = g_fadeControls.m0_fade0.m0_color[2].getInteger();\n    const int fadeBR = g_fadeControls.m24_fade1.m0_color[0].getInteger();\n    const int fadeBG = g_fadeControls.m24_fade1.m0_color[1].getInteger();\n    const int fadeBB = g_fadeControls.m24_fade1.m0_color[2].getInteger();\n\n    for (int i = 0; i < 2; ++i) {\n        vdp2Controls.m20_registers[i].m114_COAR = fadeAR;\n        vdp2Controls.m20_registers[i].m116_COAG = fadeAG;\n        vdp2Controls.m20_registers[i].m118_COAB = fadeAB;\n        vdp2Controls.m20_registers[i].m11A_COBR = fadeBR;\n        vdp2Controls.m20_registers[i].m11C_COBG = fadeBG;\n        vdp2Controls.m20_registers[i].m11E_COBB = fadeBB;\n    }\n    vdp2Controls.m4_pendingVdp2Regs->m114_COAR = fadeAR;\n    vdp2Controls.m4_pendingVdp2Regs->m116_COAG = fadeAG;\n    vdp2Controls.m4_pendingVdp2Regs->m118_COAB = fadeAB;\n    vdp2Controls.m4_pendingVdp2Regs->m11A_COBR = fadeBR;\n    vdp2Controls.m4_pendingVdp2Regs->m11C_COBG = fadeBG;\n    vdp2Controls.m4_pendingVdp2Regs->m11E_COBB = fadeBB;\n    VDP2Regs_.m114_COAR = fadeAR;\n    VDP2Regs_.m116_COAG = fadeAG;\n    VDP2Regs_.m118_COAB = fadeAB;\n    VDP2Regs_.m11A_COBR = fadeBR;\n    VDP2Regs_.m11C_COBG = fadeBG;\n    VDP2Regs_.m11E_COBB = fadeBB;"
   source_text "${source_text}")

 # The upstream Azel movie task/state machine remains authoritative. For the
 # Vita build copy only, remove the desktop Cinepak/SoLoud stream backend and
 # route those platform-facing calls through Lagi services. The filename table,
 # timing table, countdown, CPK sequencing, fades, skip logic, subtitle task,
 # and task completion all remain the original upstream code.
 elseif(relative_path STREQUAL "movie/movie.cpp")
  # MOVIE1 is the attract/title movie (movie timing entry 0x20). The current
  # reconstruction targets +white (0xFFFF) on exit, but Saturn hardware
  # reference fades to black before the title appears. Correct only this
  # reconstructed timing datum in the generated Vita copy; the native movie
  # task, fadePalette(), countdown, and transition logic remain authoritative.
  string(REPLACE
   "    {0x31, 0x01, 0xFFFF}, // 0x20"
   "    {0x31, 0x01, 0x8000}, // 0x20"
   source_text "${source_text}")

  string(REPLACE
   "#include \"movie.h\""
   "#include \"movie/movie.h\""
   source_text "${source_text}")
  string(REPLACE
   "#include \"cinepak.h\""
   "#include \"lagi/azel_movie_runtime_hooks.h\""
   source_text "${source_text}")
  string(REPLACE
   "#include \"movieAudio.h\""
   ""
   source_text "${source_text}")

  string(REPLACE
   "static GfsHn s_movieGfsHn;"
   "#if 0 // Lagi Vita: desktop movie stream backend replaced below\nstatic GfsHn s_movieGfsHn;"
   source_text "${source_text}")

  string(REPLACE
   "// ============================================================================\n// clearMovieVdp2Vram  -  06010584"
   "#endif // desktop movie stream backend\n\nstatic void openMovieStream(const char* cpkFileName)\n{\n    lagiAzelMovieStreamOpen(cpkFileName);\n}\n\nvoid closeMovieStream()\n{\n    lagiAzelMovieStreamClose();\n}\n\n// ============================================================================\n// clearMovieVdp2Vram  -  06010584"
   source_text "${source_text}")

  string(REPLACE
   "u32 lastUpdateFunction()\n{"
   "#if 0 // Lagi Vita: desktop decoder polling replaced below\nu32 lastUpdateFunction()\n{"
   source_text "${source_text}")

  string(REPLACE
   "// ============================================================================\n// createMovieDebugTask  -  0602a314"
   "#endif // desktop decoder polling\n\nu32 lastUpdateFunction()\n{\n    return static_cast<u32>(lagiAzelMovieLastUpdate());\n}\n\n// ============================================================================\n// createMovieDebugTask  -  0602a314"
   source_text "${source_text}")

 # The Vita host owns filesystem access for files inside the mounted game
 # disc image. Keep the upstream desktop implementations available as weak
 # fallbacks in generated sources, while the strong Vita adapter supplies the
 # same engine API without changing extern/Azel.
 elseif(relative_path STREQUAL "PDS.cpp")
  set(source_text "#include \"lagi/saturn_divide.h\"\n${source_text}")
  set(saturn_divide_stub "s32 setDividend(s32 r4, s32 r5, s32 divisor)\n{\n    assert(divisor);\n    s64 divident = (s64)r4 * (s64)r5;\n    return (s32)(divident / divisor);\n}")
  string(FIND "${source_text}" "${saturn_divide_stub}" saturn_divide_found)
  if(saturn_divide_found LESS 0)
   message(FATAL_ERROR "Native setDividend boundary changed")
  endif()
  string(REPLACE "${saturn_divide_stub}" "s32 setDividend(s32 r4, s32 r5, s32 divisor)\n{\n    return lagi::saturn_mul_div(r4,r5,divisor);\n}" source_text "${source_text}")
  # Upstream labels this battle generic-data initialization as "not in
  # original". 0.040 now enters through Azel's native azelInit()/resetEngine()
  # path, so omit only that desktop reconstruction helper rather than making
  # boot depend on battle integration.
  string(REPLACE
   "    BTL_GenericData::staticInit(); // not in original"
   "    // Lagi Vita: desktop-only, explicitly non-original helper omitted."
   source_text "${source_text}")

  string(REPLACE
   "bool findFileOnDisc(const std::string& filename)"
   "__attribute__((weak)) bool findFileOnDisc(const std::string& filename)"
   source_text "${source_text}")
  string(REPLACE
   "u32 getFileSize(const char* fileName)"
   "__attribute__((weak)) u32 getFileSize(const char* fileName)"
   source_text "${source_text}")
  string(REPLACE
   "int loadFile2(const char* fileName, u8* destination, u16 vdp1Pointer)"
   "__attribute__((weak)) int loadFile2(const char* fileName, u8* destination, u16 vdp1Pointer)"
   source_text "${source_text}")
  string(REPLACE
   "int loadFile(const char* fileName, u8* destination, u16 vdp1Pointer)"
   "__attribute__((weak)) int loadFile(const char* fileName, u8* destination, u16 vdp1Pointer)"
   source_text "${source_text}")
  string(REPLACE
   "int loadFile(const char* fileName, s_fileBundle** destination, u16 vdp1Pointer)"
   "__attribute__((weak)) int loadFile(const char* fileName, s_fileBundle** destination, u16 vdp1Pointer)"
   source_text "${source_text}")
  string(REPLACE
   "sSaturnMemoryFile::sSaturnMemoryFile(const char* fileName, u32 base)"
   "__attribute__((weak)) sSaturnMemoryFile::sSaturnMemoryFile(const char* fileName, u32 base)"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/e006/twn_e006.cpp" OR
        relative_path STREQUAL "town/townDragon.cpp" OR
        relative_path STREQUAL "town/excaEntity.cpp")
  # Reused dragon models do not run init3DModelRawData again. Trace their
  # real task draw boundary independently of the initialization diagnostic.
  if(relative_path STREQUAL "town/e006/twn_e006.cpp")
   set(actor_label "E006Dragon")
   set(actor_draw "submitModelAndShadowModelToRendering(&gDragonState->m28_dragon3dModel, gDragonState->m14_modelIndex, gDragonState->m18_shadowModelIndex, &gDragonCutscenePosition, &gDragonCutsceneRotation, 0)")
  elseif(relative_path STREQUAL "town/townDragon.cpp")
   set(actor_label "TownDragon")
   set(actor_draw "submitModelAndShadowModelToRendering(&gDragonState->m28_dragon3dModel, gDragonState->m14_modelIndex, gDragonState->m18_shadowModelIndex, &pThis->m58_position, &pThis->m64_rotation, 0)")
  else()
   set(actor_label "ExcaNPC")
   set(actor_draw "pThis->m10_3dModel.m18_drawFunction(&pThis->m10_3dModel)")
  endif()
  string(FIND "${source_text}" "${actor_draw};" actor_draw_marker)
  if(actor_draw_marker LESS 0)
   message(FATAL_ERROR "Native actor draw trace anchor missing: ${relative_path}")
  endif()
  string(REPLACE "${actor_draw};"
   "LAGI_TRACE_ACTOR_DRAW(\"${actor_label}\", ${actor_draw});"
   source_text "${source_text}")
  # These town actors can draw before townMainLogic publishes this frame's
  # native view. Their stack root already contains the town camera. Strip
  # that root at submission, just as townEdge does, rather than treating
  # camera-space geometry as world-space and applying a second camera.
  if(relative_path STREQUAL "town/townDragon.cpp" OR
     relative_path STREQUAL "town/e006/twn_e006.cpp")
   string(REPLACE
    "LAGI_TRACE_ACTOR_DRAW(\"${actor_label}\", ${actor_draw});"
    "lagi::azel_bridge::begin_view_relative_submission_scope();\n        LAGI_TRACE_ACTOR_DRAW(\"${actor_label}\", ${actor_draw});\n        lagi::azel_bridge::end_view_relative_submission_scope();"
    source_text "${source_text}")
  elseif(relative_path STREQUAL "town/excaEntity.cpp")
   # Capture before NPC translation/rotation, not at the hierarchy call.
   string(REPLACE
    "static void Draw2(sGenericTownNPC* pThis)\n    {\n        pushCurrentMatrix();"
    "static void Draw2(sGenericTownNPC* pThis)\n    {\n        lagi::azel_bridge::begin_view_relative_submission_scope();\n        pushCurrentMatrix();"
    source_text "${source_text}")
   string(REPLACE
    "        popMatrix();\n    }\n\n    static void Delete(sGenericTownNPC* pThis)"
    "        popMatrix();\n        lagi::azel_bridge::end_view_relative_submission_scope();\n    }\n\n    static void Delete(sGenericTownNPC* pThis)"
    source_text "${source_text}")
  endif()
  if(NOT source_text MATCHES "begin_view_relative_submission_scope" OR
     NOT source_text MATCHES "end_view_relative_submission_scope")
   message(FATAL_ERROR "Native town actor view scope did not apply: ${relative_path}")
  endif()
  string(PREPEND source_text [=[#include "lagi/platform.h"
#include "lagi/lagi_render_bridge.h"
#define LAGI_TRACE_ACTOR_DRAW(label, expression) do { \
    static unsigned reports = 4; \
    if (reports) { \
        const unsigned before = lagi::azel_bridge::submission_count(); \
        lagi::azel_bridge::trace_actor_submission_matrix(label); \
        expression; \
        lagi::platform::logging::writef("[NativeActorDraw] kind=%s submissions=%u\n", \
            label, lagi::azel_bridge::submission_count() - before); \
        --reports; \
    } else { expression; } \
} while (false)
]=])
 elseif(relative_path STREQUAL "mainMenuDebugTasks.cpp")
  # MAIN0600B412/0600B444 keep the existing owner, retire a changed
  # rider task and reload its slot under that owner.
  set(rider_change_anchor [=[void loadRiderIfChanged(u32 rider)
{
    if (pRider1State->mC_riderType != rider)
    {
        assert(0);
    }
}

void loadRider2IfChanged(u32 rider)
{
    if (pRider2State->mC_riderType != rider)
    {
        assert(0);
    }
}]=])
  set(rider_change_replacement [=[s_loadRiderWorkArea* loadRider(s_workArea* owner, u8 riderType);
s_loadRiderWorkArea* loadRider2(s_workArea* owner, u8 riderType);

static bool riderUsesCurrentAssets(const s_loadRiderWorkArea& previous, u32 rider)
{
    if (previous.mC_riderType != rider)
        return false;

    // Embedded riders borrow the active dragon bundle. A dragon reload
    // allocates a new host bundle even when the rider type stays the same.
    if (rider >= 6 && gDragonState->mC_dragonType == DR_LEVEL_8_FLOATER)
        return previous.m0_riderBundle == gDragonState->m0_pDragonModelBundle;

    return true;
}

void loadRiderIfChanged(u32 rider)
{
    s_loadRiderWorkArea* previous = pRider1State;
    if (riderUsesCurrentAssets(*previous, rider))
        return;

    mainGameState.gameStats.m2_rider1 = static_cast<u8>(rider);
    loadRider(previous->m_ParentWorkArea, mainGameState.gameStats.m2_rider1);
    previous->getTask()->markFinished();
}

void loadRider2IfChanged(u32 rider)
{
    s_loadRiderWorkArea* previous = pRider2State;
    if (riderUsesCurrentAssets(*previous, rider))
        return;

    mainGameState.gameStats.m3_rider2 = static_cast<u8>(rider);
    loadRider2(previous->m_ParentWorkArea, mainGameState.gameStats.m3_rider2);
    previous->getTask()->markFinished();
}]=])
  string(FIND "${source_text}" "${rider_change_anchor}" rider_change_position)
  if(rider_change_position LESS 0)
   message(FATAL_ERROR "Azel rider change boundary changed")
  endif()
  string(REPLACE "${rider_change_anchor}" "${rider_change_replacement}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_color_draw.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_color_draw.inc" native_color_draw)
  # Unscaled poses skip the scale track, but the interpolation drawer always
  # consumes all three axes. A freshly allocated zero vector collapses the mesh.
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCallbackBoundary.cmake")
  set(pose_allocation "p3dModel->m2C_poseData.resize(p3dModel->m12_numBones);")
  lagi_field_callback_replace_exact("${source_text}" "${pose_allocation}"
   "${pose_allocation}\n    if (pAnimationData && !(p3dModel->mA_animationFlags & 0x20)) resetPoseScale(p3dModel);"
   "initial unscaled pose" source_text)
  set(color_draw_anchor "void modelDrawFunction0(s_3dModel* pModel)")
  string(FIND "${source_text}" "${color_draw_anchor}" color_draw_found)
  if(color_draw_found LESS 0)
   message(FATAL_ERROR "Native color hierarchy draw boundary changed")
  endif()
  string(PREPEND source_text "#include \"lagi/lagi_render_bridge.h\"\n")
  string(REPLACE "${color_draw_anchor}" "${native_color_draw}\n${color_draw_anchor}" source_text "${source_text}")
  foreach(color_variant IN ITEMS 0 2 5 7 11)
   set(color_draw_old "void modelDrawFunction${color_variant}(s_3dModel* pModel)\n{\n    unimplementedDraw(pModel);\n}")
   string(FIND "${source_text}" "${color_draw_old}" color_variant_found)
   if(color_variant_found LESS 0)
    message(FATAL_ERROR "Native colored model variant changed: ${color_variant}")
   endif()
   string(REPLACE "${color_draw_old}" "void modelDrawFunction${color_variant}(s_3dModel* pModel)\n{\n    lagiDrawColorAnimatedModel(pModel);\n}" source_text "${source_text}")
  endforeach()
  set(color_pose_begin "void modelDrawFunction9(s_3dModel* pModel)")
  set(color_pose_end "void modelDrawFunction10(s_3dModel* pModel)")
  string(FIND "${source_text}" "${color_pose_begin}" color_pose_start)
  string(FIND "${source_text}" "${color_pose_end}" color_pose_stop)
  if(color_pose_start LESS 0 OR color_pose_stop LESS color_pose_start)
   message(FATAL_ERROR "Native colored pose variant boundary changed")
  endif()
  math(EXPR color_pose_length "${color_pose_stop}-${color_pose_start}")
  string(SUBSTRING "${source_text}" ${color_pose_start} ${color_pose_length} color_pose_old)
  string(REPLACE "${color_pose_old}" "${color_pose_begin}\n{\n    lagiDrawColorAnimatedModel(pModel);\n}\n" source_text "${source_text}")
  # MAIN 06035550 -> 060355F0 returns zero for a zero divisor and
  # records native arithmetic error 044E; it does not abort the game.
  foreach(remainder_helper performModulo performModulo2)
   set(remainder_old "u32 ${remainder_helper}(u32 r0, u32 r1)\n{\n    assert(r0);")
   string(FIND "${source_text}" "${remainder_old}" remainder_found)
   if(remainder_found LESS 0)
    message(FATAL_ERROR "Native remainder helper boundary changed: ${remainder_helper}")
   endif()
   string(REPLACE "${remainder_old}"
    "u32 ${remainder_helper}(u32 r0, u32 r1)\n{\n    if (!r0) {\n        static unsigned reports = 0;\n        if (reports++ < 8) PDS_Log(\"[NativeArithmetic] ${remainder_helper} error=044E divisor=0 result=0\\n\");\n        return 0;\n    }"
    source_text "${source_text}")
  endforeach()
  if(LAGI_BATTLE_NATIVE_BUILD)
   set(source_text "#include \"lagi/native_allocator_tables.h\"\n${source_text}")
   set(allocator_push_old "    dramAllocatorHead = pDramAllocator;\n\n    dramAllocatorEnd.clear();")
   set(allocator_pop_old [=[        if (!dramAllocatorHead)
        {
            dramAllocatorEnd.clear();
        }]=])
   foreach(allocator_anchor IN ITEMS allocator_push_old allocator_pop_old)
    string(FIND "${source_text}" "${${allocator_anchor}}" allocator_found)
    if(allocator_found LESS 0)
     message(FATAL_ERROR "Native allocator file-table boundary changed: ${allocator_anchor}")
    endif()
   endforeach()
   string(REPLACE "${allocator_push_old}" "    dramAllocatorHead = pDramAllocator;\n    lagiPushDramFileTable(pDramAllocator);\n\n    dramAllocatorEnd.clear();" source_text "${source_text}")
   string(REPLACE "${allocator_pop_old}" "        lagiPopDramFileTable(prev); // native parent table at allocator +18" source_text "${source_text}")
   string(REPLACE "void resetTempAllocators()\n{" "void resetTempAllocators()\n{\n    lagiResetDramFileTables();" source_text "${source_text}")
  endif()
  set(menu_font_delete_old "    // clearSaveText(graphicEngineStatus.m40AC.fontIndex) - unloads menu font")
  set(menu_font_delete_new "    lagiAzelUnloadFontByIndex(graphicEngineStatus.m40AC.fontIndex); // LAGI_MENU_FONT_DELETE: native 0601579A.")
  string(FIND "${source_text}" "${menu_font_delete_old}" menu_font_delete_position)
  if(menu_font_delete_position LESS 0)
   message(FATAL_ERROR "Native outer-menu font cleanup target changed")
  endif()
  string(REPLACE "${menu_font_delete_old}" "${menu_font_delete_new}" source_text "${source_text}")
  string(REPLACE
   "    PDS_unimplemented(\"Unimplemented unloadFnt\");"
   "    lagiAzelUnloadCurrentFont();"
   source_text "${source_text}")
  # Report unsupported native actor variants rather than silently losing
  # their models in SHIPPING_BUILD. Do not substitute a different draw path.
  string(PREPEND source_text "#include \"lagi/platform.h\"\n")
  string(REPLACE
   [=[void unimplementedDraw(s_3dModel* pDragonStateData1)
{
    assert(0);
}]=]
   [=[void unimplementedDraw(s_3dModel* model)
{
    static const s_3dModel* reported[16]{};
    static unsigned count = 0;
    for (unsigned i = 0; i < count; ++i)
        if (reported[i] == model) return;
    if (count == 16) return;
    reported[count++] = model;
    lagi::platform::logging::writef(
        "[NativeActorDrawMissing] model=%p flags=%08X hierarchy=%08X bones=%u hotpoints=%u\n",
        model, static_cast<unsigned>(model->m8),
        static_cast<unsigned>(model->mC_modelIndexOffset),
        static_cast<unsigned>(model->m3C_boneMatrices.size()),
        model->m40 != nullptr);
}]=]
   source_text "${source_text}")
  string(REPLACE
   "    p3dModel->m1C_addToDisplayListFunction = addObjectToDrawList;"
   [=[    p3dModel->m1C_addToDisplayListFunction = addObjectToDrawList;
    static unsigned actorInitReports = 0;
    if (actorInitReports < 32u) {
        ++actorInitReports;
        lagi::platform::logging::writef(
            "[NativeActorModelReady] model=%p hierarchy=%04X flags=%04X animation=%04X bones=%u matrix=%u color=%u hotpoints=%u\n",
            p3dModel, static_cast<unsigned>(modelIndexOffset),
            static_cast<unsigned>(p3dModel->m8),
            static_cast<unsigned>(p3dModel->mA_animationFlags),
            static_cast<unsigned>(p3dModel->m12_numBones),
            static_cast<unsigned>(p3dModel->m3C_boneMatrices.size()),
            p3dModel->m38_pColorAnim != nullptr,
            p3dModel->m40 != nullptr);
    }]=]
   source_text "${source_text}")
  # Matrix-driven models without hotpoints select draw function 3. Upstream
  # leaves that variant empty, although it needs the same hierarchy traversal.
  string(REPLACE
   [=[void modelDrawFunction3(s_3dModel* pModel)
{
    unimplementedDraw(pModel);
}]=]
   [=[static void lagiDrawMatrixHierarchy(sModelHierarchy* node,
    s_3dModel* model, unsigned& bone)
{
    while (node && bone < model->m3C_boneMatrices.size()) {
        pushCurrentMatrix();
        multiplyCurrentMatrix(&model->m3C_boneMatrices[bone]);
        if (node->m0_3dModel) {
            if (model->m8 & 1)
                addObjectToDrawList(node->m0_3dModel);
            else
                addBillBoardToDrawList(node->m0_3dModel);
        }
        ++bone;
        if (node->m4_subNode)
            lagiDrawMatrixHierarchy(node->m4_subNode, model, bone);
        popMatrix();
        node = node->m8_nextNode;
    }
}
void modelDrawFunction3(s_3dModel* pModel)
{
    unsigned bone = 0;
    lagiDrawMatrixHierarchy(pModel->m4_pModelFile->getModelHierarchy(
        pModel->mC_modelIndexOffset), pModel, bone);
}]=]
   source_text "${source_text}")
  # 0.040 boot-to-Ruins only needs the authentic D5 name-entry field before
  # town handoff. Do not retain references to later field overlays merely
  # because this large upstream translation unit contains the generic debug
  # dispatcher; those overlays are restored with their milestones.
  string(REPLACE
   "        createSiblingTaskWithArg<s_flagEditTaskWorkArea, p_workArea>(pThis->m8, pThis->m8);"
   "        // Lagi Vita 0.040: desktop/debug flag editor sibling omitted."
   source_text "${source_text}")

  # Pinned Azel leaves the System submenu constructor as a stub. Keep the
  # dispatch boundary but let Lagi provide the Vita task that enters Azel's
  # existing Save and Load tasks.
  string(REPLACE
   "p_workArea createSystemMenuTask(p_workArea workArea)"
   "__attribute__((weak)) p_workArea createSystemMenuTask(p_workArea workArea)"
   source_text "${source_text}")

  # The Vita map child is linked at Azel\'s existing dispatch boundary.
  # Keep upstream\'s assertion as a weak fallback, never rewrite Azel logic.
  string(REPLACE
   "p_workArea createMapTask(p_workArea workArea)"
   "__attribute__((weak)) p_workArea createMapTask(p_workArea workArea)"
   source_text "${source_text}")

  # Expose the actual native unavailable-slot task without mirroring its
  # private C++ work-area layout in a platform adapter. The caller owns the
  # coordinate storage until this child is destroyed.
  string(FIND "${source_text}" "mainMenuTaskInitSub2TaskWorkArea* mainMenuTaskInitSub2(p_workArea typelessWorkArea, sMainMenuTaskInitData2* r5, u32 r6)" lagi_native_cover_factory)
  if(lagi_native_cover_factory LESS 0)
   message(FATAL_ERROR "Native menu unavailable-cover factory no longer matches")
  endif()
  string(APPEND source_text [=[

// LAGI_NATIVE_MENU_COVER_BRIDGE_BEGIN
p_workArea lagiAzelCreateNativeMenuCover(p_workArea parent,
    sMainMenuTaskInitData2* config,u32 slot,u32 style)
{
    if(!parent || !config || !config->m0 || !config->m4 || slot>=2 || style>=2)
        return nullptr;
    auto* child=mainMenuTaskInitSub2(parent,config,style);
    if(child) child->spriteIndex=slot;
    return child;
}
// LAGI_NATIVE_MENU_COVER_BRIDGE_END
]=])

  # Native MAIN 06019F18 / COMMON task definition20FA0C restores the saved
  # cadence byte. The pinned upstream Delete remains an assertion-only stub.
  string(REPLACE
   "void s_mainMenuWorkArea::Delete(s_mainMenuWorkArea*)\n{\n    PDS_unimplemented(\"mainMenuTaskDelete\");\n}"
   "void s_mainMenuWorkArea::Delete(s_mainMenuWorkArea* pWorkArea)\n{\n    // LAGI_STATUS_MENU_RESTORE_CADENCE\n    vblankData.m14_numVsyncPerFrame = static_cast<u8>(pWorkArea->m1);\n}"
   source_text "${source_text}")
  string(FIND "${source_text}" "LAGI_STATUS_MENU_RESTORE_CADENCE" lagi_menu_cadence_restore)
  if(lagi_menu_cadence_restore LESS 0)
   message(FATAL_ERROR "Native status-menu cadence restore adapter no longer matches")
  endif()

  # Azel/Saturn work areas begin cleared. The Vita task host allocates C++
  # work areas with plain new, so explicitly establish the main status-menu
  # state before its first Draw() dispatch. Without this, m0 and child pointers
  # are indeterminate and pressing Start can enter an arbitrary menu state.
  string(REPLACE
   "void s_mainMenuWorkArea::Init(s_mainMenuWorkArea* pWorkArea)\n{\n    pWorkArea->m3_menuButtonStates[0] = 1; // item is always enabled"
   "void s_mainMenuWorkArea::Init(s_mainMenuWorkArea* pWorkArea)\n{\n    // LAGI_STATUS_MENU_ZERO_INIT\n    pWorkArea->m0 = 0;\n    pWorkArea->m1 = 0;\n    pWorkArea->selectedMenu = -1;\n    pWorkArea->m8 = nullptr;\n    pWorkArea->mC = nullptr;\n    pWorkArea->m10_cursorTask = nullptr;\n    pWorkArea->m3_menuButtonStates[0] = 1; // item is always enabled"
   source_text "${source_text}")

  string(REGEX MATCHALL
   "LAGI_STATUS_MENU_ZERO_INIT"
   lagi_status_menu_zero_init_matches
   "${source_text}")
  list(LENGTH
   lagi_status_menu_zero_init_matches
   lagi_status_menu_zero_init_match_count)
  if(NOT lagi_status_menu_zero_init_match_count EQUAL 1)
   message(FATAL_ERROR
    "Status-menu zero-init patch did not apply exactly once: found "
    "${lagi_status_menu_zero_init_match_count} matches")
  endif()

  string(REPLACE
   "        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_A5.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_A5;\n        }\n        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_C8.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_C8;\n        }\n        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_D3.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_D3;\n        }\n        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_D5.PRG\"))"
   "        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_D5.PRG\"))"
   source_text "${source_text}")

  string(REPLACE
   "        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_A7.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_A7;\n        }\n        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_B2.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_B2;\n        }"
   ""
   source_text "${source_text}")

  if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
   # WORLD entry 6 / status 56 reaches native field 3 (Garil). Restore
   # the original A5 branch after the unrelated later overlays are trimmed.
   string(REPLACE
    "        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_D5.PRG\"))"
    "        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_A5.PRG\"))\n        {\n            gFieldOverlayFunction = overlayStart_FLD_A5;\n        }\n        else if (!strcmp(pFieldDefinition->m_prg, \"FLD_D5.PRG\"))"
    source_text "${source_text}")
   if(NOT source_text MATCHES "gFieldOverlayFunction = overlayStart_FLD_A5;")
    message(FATAL_ERROR "Native Garil field dispatch anchor changed")
   endif()
  endif()

  if(LAGI_FORBIDDEN_ZONE)
   set(lagi_a7_anchor [=[        else if (!strcmp(pFieldDefinition->m_prg, "FLD_D5.PRG"))]=])
   set(lagi_a7_route [=[        else if (fieldTaskPtr->m2C_currentFieldIndex == 4 &&
                 static_cast<unsigned>(fieldTaskPtr->m2E_currentSubFieldIndex) < 3u &&
                 !strcmp(pFieldDefinition->m_prg, "FLD_A7.PRG"))
        {
            gFieldOverlayFunction = overlayStart_FLD_A7;
            lagi::platform::logging::writef("[ForbiddenZone] selected field=4 sub=%d entry=%d prevSub=%d\n",
                fieldTaskPtr->m2E_currentSubFieldIndex, fieldTaskPtr->m30_fieldEntryPoint,
                fieldTaskPtr->m32_previousSubField);
        }
]=])
   string(REPLACE "${lagi_a7_anchor}" "${lagi_a7_route}${lagi_a7_anchor}" source_text "${source_text}")
   string(REGEX MATCHALL "gFieldOverlayFunction = overlayStart_FLD_A7" lagi_a7_matches "${source_text}")
   list(LENGTH lagi_a7_matches lagi_a7_count)
   if(NOT lagi_a7_count EQUAL 1)
    message(FATAL_ERROR "Expected one story A7 dispatch")
   endif()
  endif()

  # Do not expose the removed temporary System menu as native functionality.
  string(REPLACE
   "    pWorkArea->m3_menuButtonStates[4] = 1; // setup"
   "    pWorkArea->m3_menuButtonStates[4] = -1; // native System task not ported yet"
   source_text "${source_text}")
  # Inventory is backed; remaining constructors still need native ports.
  # Keep Azel's real inventory task, but do not advertise the two constructors
  # that are still assert-only stubs in the pinned upstream revision.
  string(REPLACE
   "    if (mainGameState.gameStats.m20_XP) // defeated monsters menu\n    {\n        pWorkArea->m3_menuButtonStates[2] = 1;\n    }\n    else\n    {\n        pWorkArea->m3_menuButtonStates[2] = -1;\n    }\n    pWorkArea->m3_menuButtonStates[3] = 1; // map"
   "    pWorkArea->m3_menuButtonStates[2] = -1; // enemy list is an upstream stub\n    pWorkArea->m3_menuButtonStates[3] = 1; // Vita map child supports native menu dispatch"
   source_text "${source_text}")

  # First-flight milestone: keep Azel's native FLD_A3 dispatcher entry.
  # Phase 1 only restores reachability; rendering remains unchanged.
  string(REPLACE
   "            gFieldOverlayFunction = overlayStart_FLD_A3;"
   "            gFieldOverlayFunction = overlayStart_FLD_A3;\n            PDS_Log(\"[LagiFlight] selected FLD_A3 field=%d sub=%d entry=%d prevSub=%d\\n\", fieldTaskPtr->m2C_currentFieldIndex, fieldTaskPtr->m2E_currentSubFieldIndex, fieldTaskPtr->m30_fieldEntryPoint, fieldTaskPtr->m32_previousSubField);"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "collision.cpp")
  # Collision visualization is desktop-only debug tooling. Do not retain
  # renderer-debug symbols in the shipping Vita build.
  string(REPLACE
   "                drawDebugFilledQuad(vector0, vector1, vector2, vector3, quadColor);"
   "                (void)quadColor;"
   source_text "${source_text}")
  string(REPLACE
   "                drawDebugLine(vector0, vector1, quadColor);\n                drawDebugLine(vector1, vector2, quadColor);\n                drawDebugLine(vector2, vector3, quadColor);\n                drawDebugLine(vector3, vector0, quadColor);"
   "                (void)quadColor;"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "field/field_d5/o_fld_d5.cpp")
  # D5 intentionally reads shared camera/script data from FLD_A3.PRG. For the
  # 0.040 boot-to-Ruins milestone keep that exact Saturn data source without
  # instantiating FLD_A3_data, whose virtual gameplay surface pulls in the
  # entire first-flight overlay.
  string(REPLACE
   "    // FLD_A3.PRG contains shared field infrastructure data (camera configs, etc.)\n    if (gFLD_A3 == NULL)\n    {\n        gFLD_A3 = new FLD_A3_data();\n    }\n    gFieldCameraConfigEA = { 0x6092EF0, gFLD_A3 };\n    gFieldDragonAnimTableEA = { 0x06094134, gFLD_A3 };\n    gFieldCameraDrawFunc = &cameraFollowMode_default;\n    gCurrentFieldOverlay = gFLD_A3;"
   "    // FLD_A3.PRG contains shared field infrastructure data (camera configs, etc.)\n    static sFieldOverlay* lagiSharedA3Data = nullptr;\n    if (lagiSharedA3Data == nullptr)\n    {\n        lagiSharedA3Data = new sFieldOverlay(\"FLD_A3.PRG\");\n    }\n    gFieldCameraConfigEA = { 0x6092EF0, lagiSharedA3Data };\n    gFieldDragonAnimTableEA = { 0x06094134, lagiSharedA3Data };\n    gFieldCameraDrawFunc = &cameraFollowMode_default;\n    gCurrentFieldOverlay = lagiSharedA3Data;"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "o_title.cpp")
  set(source_text "#include \"lagi/title_cdda.h\"\n${source_text}")
  set(cdda_title_anchor "        //fileInfoStruct.m_1 = 3;\n        //fileInfoStruct.m_2 = 0;\n        //fileInfoStruct.m_4 = 0xF;")
  string(FIND "${source_text}" "${cdda_title_anchor}" cdda_title_found)
  if(cdda_title_found LESS 0)
   message(FATAL_ERROR "Native title CD request boundary changed")
  endif()
  string(REPLACE "${cdda_title_anchor}" "        lagiAzelTitleCddaPlay(); // original title track 3, repeat" source_text "${source_text}")
 elseif(relative_path STREQUAL "dummy.cpp")
  set(source_text "#include \"lagi/title_cdda.h\"\n${source_text}")
  string(REPLACE "#include \"titleScreen.h\"" "#include \"titleScreen.h\"\n#include \"audio/soundDriver.h\"" source_text "${source_text}")
  set(native_sound_stop_stub "void soundFunc(int) { PDS_unimplemented(\"soundFunc\"); }")
  string(FIND "${source_text}" "${native_sound_stop_stub}" native_sound_stop_found)
  if(native_sound_stop_found LESS 0)
   message(FATAL_ERROR "Native soundFunc stop boundary changed")
  endif()
  # MAIN 0602C32A tail-calls enqueuePlaySoundEffect(sound,2,0,0).
  # Every authored tunnel entry already calls this for sounds 100 and 101.
  string(REPLACE "${native_sound_stop_stub}" "void soundFunc(int sound) { enqueuePlaySoundEffect(sound,2,0,0); }" source_text "${source_text}")
  set(cdda_stop_stub "void titleScreenDrawSub3(u32) { PDS_unimplemented(\"titleScreenDrawSub3\"); }")
  string(FIND "${source_text}" "${cdda_stop_stub}" cdda_stop_found)
  if(cdda_stop_found LESS 0)
   message(FATAL_ERROR "Native title CD stop stub changed")
  endif()
  string(REPLACE "${cdda_stop_stub}" "void titleScreenDrawSub3(u32 command) { lagiAzelTitleCddaStop(command == 1 ? 0 : 22050); }" source_text "${source_text}")
 elseif(relative_path STREQUAL "titleScreen.cpp")
  # Hardware-validated front-end sequencing correction for the generated Vita
  # copy. The reconstructed title menu currently queues the selected module in
  # the same frame that it starts the 30-frame fade to black. The root task
  # then replaces the title before that fade completes, allowing the incoming
  # movie to start its fade-to-neutral early. Real Saturn capture completes the
  # black fade first. Keep ownership in Azel: use title-menu state 2 solely to
  # wait for Azel's own fade control, then queue the already-selected task.
  string(REPLACE
   "                clearVdp2TextMemory();\n                initialTaskStatus.m_pendingTask = pWorkArea->m_menu[pWorkArea->m_currentSelection].m_createTask;\n\n                titleScreenDrawSub3(2);\n\n                // fade out to black\n                fadePalette(&g_fadeControls.m0_fade0, convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color), 0x8000, 30);\n                return;"
   "                clearVdp2TextMemory();\n\n                titleScreenDrawSub3(2);\n\n                // fade out to black\n                fadePalette(&g_fadeControls.m0_fade0, convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color), 0x8000, 30);\n                pWorkArea->m_status = 2;\n                return;"
   source_text "${source_text}")

  string(REPLACE
   "            break;\n\n        default:\n            assert(0);\n            break;\n        }\n    }\n\n    u16 m_status;"
   "            break;\n\n        case 2:\n            if (g_fadeControls.m0_fade0.m20_stopped == 0)\n                return;\n            initialTaskStatus.m_pendingTask = pWorkArea->m_menu[pWorkArea->m_currentSelection].m_createTask;\n            return;\n\n        default:\n            assert(0);\n            break;\n        }\n    }\n\n    u16 m_status;"
   source_text "${source_text}")

  # Upstream still has the Sega/Team Andromeda logo module as an assert-only
  # reconstruction stub. Until that static logo presentation is restored,
  # keep Azel's front-end attract loop alive by returning to the native title
  # movie wrapper instead of aborting after the title timeout.
  string(REPLACE
   "p_workArea startSegaLogoModule(p_workArea workArea)\n{\n    assert(false);\n    return NULL;\n}"
   "p_workArea startSegaLogoModule(p_workArea workArea)\n{\n    return startTitleScreenVideo(workArea);\n}"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "menu_dragonMorph.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_falloff_generator.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_falloff_generator.cmake")
  lagi_adapt_native_falloff_generator("${source_text}" source_text)
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")
  set(preview_draw_old [=[void s_dragonMenuDragonWorkArea::dragonMenuDragonDraw(s_dragonMenuDragonWorkArea* pWorkArea)
{
    submitModelAndShadowModelToRendering(&gDragonState->m28_dragon3dModel, gDragonState->m14_modelIndex, gDragonState->m18_shadowModelIndex, &pWorkArea->modelTranslation, &pWorkArea->modelRotation, 0);
}]=])
  set(preview_draw_new [=[void s_dragonMenuDragonWorkArea::dragonMenuDragonDraw(s_dragonMenuDragonWorkArea* pWorkArea)
{
    // LAGI_MENU_PREVIEW_NATIVE_VIEW: this draw owns its native root view.
    lagi::azel_bridge::begin_view_relative_submission_scope(true);
    submitModelAndShadowModelToRendering(&gDragonState->m28_dragon3dModel, gDragonState->m14_modelIndex, gDragonState->m18_shadowModelIndex, &pWorkArea->modelTranslation, &pWorkArea->modelRotation, 0);
    lagi::azel_bridge::end_view_relative_submission_scope();
}]=])
  string(FIND "${source_text}" "${preview_draw_old}" preview_draw_offset)
  if(preview_draw_offset LESS 0)
   message(FATAL_ERROR "Native menu preview view-scope adapter no longer matches")
  endif()
  string(REPLACE "${preview_draw_old}" "${preview_draw_new}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_dragon_publication.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_dragon_publication.cmake")
  lagi_adapt_dragon_menu_borrow("${source_text}" source_text)

 elseif(relative_path STREQUAL "3dEngine.cpp")
  # Native 0601FDF8/0601FE06 retain the stack pointer; 0601FE14 pops it.
  set(point_push_old [=[    u16* r2 = projectionStackTop;
    *(--r2) = loc_601FA9E;
    projectionStack[0] = *r2;]=])
  set(point_push_new [=[    assert(projectionStackTop > projectionStack);
    *--projectionStackTop = loc_601FA9E; // LAGI_NATIVE_SELECTOR_PUSH]=])
  string(FIND "${source_text}" "${point_push_old}" point_push_offset)
  if(point_push_offset LESS 0)
   message(FATAL_ERROR "Native projection selector push adapter missing")
  endif()
  string(REPLACE "${point_push_old}" "${point_push_new}" source_text "${source_text}")
  set(point_pop_old [=[    // popProjectionStack + Saturn VDP slave sync (not applicable on PC)
    Unimplemented();]=])
  set(point_pop_new [=[    assert(projectionStackTop < projectionStack + 8);
    loc_601FA9E = *projectionStackTop++; // LAGI_NATIVE_SELECTOR_POP]=])
  string(FIND "${source_text}" "${point_pop_old}" point_pop_offset)
  if(point_pop_offset LESS 0)
   message(FATAL_ERROR "Native projection selector pop adapter missing")
  endif()
  string(REPLACE "${point_pop_old}" "${point_pop_new}" source_text "${source_text}")
  set(point_activate_old [=[    PDS_unimplemented("dragonFieldTaskDrawSub1Sub0");]=])
  set(point_activate_new [=[    assert(projectionStackTop > projectionStack);
    *--projectionStackTop = loc_601FA9E;
    // 0601FDD0: A000 | ((0601FCDC - 0601FAA2) >> 1).
    loc_601FA9E = 0xA11D; // LAGI_NATIVE_POINT_SELECTOR]=])
  string(FIND "${source_text}" "${point_activate_old}" point_activate_offset)
  if(point_activate_offset LESS 0)
   message(FATAL_ERROR "Native point selector activation adapter missing")
  endif()
  string(REPLACE "${point_activate_old}" "${point_activate_new}" source_text "${source_text}")

 elseif(relative_path STREQUAL "battle/BTL_T0/BTL_T0.cpp")
  # BTL_T0 06059044: preserve the original phase-1 helper dispatch.
  # In particular phase 2 must confirm/destroy the input child, not merely
  # scroll text while leaving mode F and its input lock active.
  set(tutorial_movement_old [=[    case 1:
    case 0x13:
        tutorialController_checkD56cAndSetMode2(pThis);
        break;
    case 2:
    case 0x14:
        tutorialController_scrollAndAdvance(pThis);]=])
  set(tutorial_movement_new [=[    case 1:
    case 4:
    case 0x13:
        tutorialController_checkD56cAndSetMode2(pThis);
        break;
    case 9:
    case 0x14:
        tutorialController_scrollAndAdvance(pThis);]=])
  set(tutorial_movement_confirm_old [=[    case 4:
    case 9:
    case 0xa:
    case 0x15:
        tutorialController_timerAndConfirm(pThis);]=])
  set(tutorial_movement_confirm_new [=[    case 2:
    case 0xa:
    case 0x15:
        tutorialController_timerAndConfirm(pThis);]=])
  set(tutorial_movement_scroll_old [=[    case 6:
        tutorialController_checkD56cAndSetMode2(pThis);
        break;
    case 7:]=])
  set(tutorial_movement_scroll_new [=[    case 6:
        tutorialController_scrollAndAdvance(pThis);
        break;
    case 7:]=])
  foreach(anchor IN ITEMS tutorial_movement tutorial_movement_confirm tutorial_movement_scroll)
   string(FIND "${source_text}" "${${anchor}_old}" found)
   if(found LESS 0)
    message(FATAL_ERROR "Native movement lesson boundary changed: ${anchor}")
   endif()
   string(REPLACE "${${anchor}_old}" "${${anchor}_new}" source_text "${source_text}")
  endforeach()
  set(tutorial_water_old [=[    static void Update(sBTL_T0_WaterEffect* pThis)
    {
        Unimplemented();
    }]=])
  set(tutorial_water_layout "    u8  m0_pad[0x10];   // 0x00..0x0F")
  set(tutorial_water_draw_old [=[    static void Draw(sBTL_T0_WaterEffect* pThis)
    {
        Unimplemented();
    }]=])
  foreach(tutorial_water_anchor IN ITEMS tutorial_water_old tutorial_water_layout tutorial_water_draw_old)
   string(FIND "${source_text}" "${${tutorial_water_anchor}}" tutorial_water_offset)
   if(tutorial_water_offset LESS 0)
    message(FATAL_ERROR "Native tutorial water boundary changed: ${tutorial_water_anchor}")
   endif()
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_water_update.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_water_draw.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_water_update.inc" tutorial_water_update)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_water_draw.inc" tutorial_water_draw)
  # Make the class complete before the helper dereferences its named fields.
  string(REPLACE "struct sBTL_T0_WaterEffect :"
   "struct sBTL_T0_WaterEffect;\nstatic void lagiTutorialWaterUpdate(sBTL_T0_WaterEffect*);\nstatic void lagiTutorialWaterDraw(sBTL_T0_WaterEffect*);\nstruct sBTL_T0_WaterEffect :" source_text "${source_text}")
  string(REPLACE "${tutorial_water_old}"
   "    static void Update(sBTL_T0_WaterEffect* pThis) { lagiTutorialWaterUpdate(pThis); }" source_text "${source_text}")
  string(REPLACE "${tutorial_water_draw_old}"
   "    static void Draw(sBTL_T0_WaterEffect* pThis) { lagiTutorialWaterDraw(pThis); }" source_text "${source_text}")
  string(REPLACE "${tutorial_water_layout}"
   "    u8 m0_pad[8];\n    s32 m8_offsetX;\n    s32 mC_offsetY;" source_text "${source_text}")
  string(REPLACE "// 060544a2\nstatic void BTL_T0_createWaterEffect"
   "${tutorial_water_update}\n${tutorial_water_draw}\n// 060544a2\nstatic void BTL_T0_createWaterEffect" source_text "${source_text}")
  set(tutorial_condition_begin "static void tutorialController_checkTextCondition(sTutorialControllerTask* pThis)")
  set(tutorial_condition_end "// 0605a134")
  string(FIND "${source_text}" "${tutorial_condition_begin}" tutorial_condition_start)
  string(FIND "${source_text}" "${tutorial_condition_end}" tutorial_condition_stop)
  if(tutorial_condition_start LESS 0 OR tutorial_condition_stop LESS tutorial_condition_start)
   message(FATAL_ERROR "Native tutorial text condition boundary changed")
  endif()
  math(EXPR tutorial_condition_length "${tutorial_condition_stop}-${tutorial_condition_start}")
  string(SUBSTRING "${source_text}" ${tutorial_condition_start} ${tutorial_condition_length} tutorial_condition_old)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_text_condition.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_text_condition.inc" tutorial_condition_native)
  string(REPLACE "${tutorial_condition_old}" "${tutorial_condition_native}\n" source_text "${source_text}")
  string(REPLACE "#include \"BTL_T0.h\"" "#include \"battle/BTL_T0/BTL_T0.h\"" source_text "${source_text}")
  set(tutorial_font_old [=[    s32 idx = (param_1 == '\0') ? 0x18 : 0x17;
    setActiveFont((s32)(s8)((u8*)pText)[idx]);]=])
  string(FIND "${source_text}" "${tutorial_font_old}" tutorial_font_offset)
  if(tutorial_font_offset LESS 0)
   message(FATAL_ERROR "Native tutorial font member boundary changed")
  endif()
  string(REPLACE "${tutorial_font_old}"
   "    setActiveFont(param_1 == '\\0' ? pText->m18 : pText->m17); // Native work-area fields, not host task-header bytes."
   source_text "${source_text}")
  set(tutorial_panel_begin "static void tutorialDisplay_draw(sTutorialDisplayTask* pThis)")
  set(tutorial_panel_end "// 0605ace6")
  string(FIND "${source_text}" "${tutorial_panel_begin}" tutorial_panel_start)
  string(FIND "${source_text}" "${tutorial_panel_end}" tutorial_panel_stop)
  if(tutorial_panel_start LESS 0 OR tutorial_panel_stop LESS tutorial_panel_start)
   message(FATAL_ERROR "Native tutorial panel boundary changed")
  endif()
  math(EXPR tutorial_panel_length "${tutorial_panel_stop}-${tutorial_panel_start}")
  string(SUBSTRING "${source_text}" ${tutorial_panel_start} ${tutorial_panel_length} tutorial_panel_old)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_panel.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_tutorial_panel.inc" tutorial_panel_native)
  string(REPLACE "${tutorial_panel_old}" "${tutorial_panel_native}\n" source_text "${source_text}")

 elseif(relative_path STREQUAL "dragonRider.cpp")
  # MAIN0600B09C and 0600B188 point rider types 6/7 at the loaded dragon
  # bundle (native destination 00220EA4), with animation slots E0/124.
  set(rider_bundle_anchor [=[    else
    {
        assert(0);
    }

    s_fileBundle* pBundle = pLoadRiderWorkArea->m0_riderBundle;]=])
  set(rider_bundle_replacement [=[    else
    {
        pLoadRiderWorkArea->m0_riderBundle = gDragonState->m0_pDragonModelBundle;
        pAnimation = pLoadRiderWorkArea->m0_riderBundle->getAnimation(riderType == 6 ? 0xE0 : 0x124);
    }

    s_fileBundle* pBundle = pLoadRiderWorkArea->m0_riderBundle;]=])
  string(FIND "${source_text}" "${rider_bundle_anchor}" rider_bundle_position)
  if(rider_bundle_position LESS 0)
   message(FATAL_ERROR "Azel embedded rider bundle boundary changed")
  endif()
  string(REPLACE "${rider_bundle_anchor}" "${rider_bundle_replacement}" source_text "${source_text}")
  # The primary loader writes the embedded weapon model in the branch delay slot.
  string(REPLACE
   "    pRider1State = pLoadRiderWorkArea;"
   "    pLoadRiderWorkArea->m14_weaponModelIndex = riderType >= 6 ? 0xBC : 0;\n    pRider1State = pLoadRiderWorkArea;"
   source_text "${source_text}")
  string(REPLACE "#include \"commonOverlay.h\""
   "#include \"commonOverlay.h\"\n\nvoid invalidateVdp1TextureRange(u32 vdp1Offset, u32 size);"
   source_text "${source_text}")
  # Changing riders overwrites the same VDP1 addresses. Drop cached
  # textures for the bytes written by a successful character load.
  foreach(rider_vram IN ITEMS 16000 17400)
   set(rider_cgb_load "            loadFile(r13->m_CGBName, getVdp1Pointer(0x25C${rider_vram}), 0);")
   string(FIND "${source_text}" "${rider_cgb_load}" rider_cgb_position)
   if(rider_cgb_position LESS 0)
    message(FATAL_ERROR "Azel rider texture load boundary changed at ${rider_vram}")
   endif()
   string(REPLACE "${rider_cgb_load}"
    "            if (loadFile(r13->m_CGBName, getVdp1Pointer(0x25C${rider_vram}), 0) == 0)\n                invalidateVdp1TextureRange(0x${rider_vram}, getFileSize(r13->m_CGBName));"
    source_text "${source_text}")
  endforeach()
  # COMMON rider definition 6 uses hotpoints at 00202F00.
  string(REPLACE
   "    gRiderTable[1].m_pExtraData = readRiderDefinitionSub(gCommonFile->getSaturnPtr(0x2020fc));"
   "    gRiderTable[1].m_pExtraData = readRiderDefinitionSub(gCommonFile->getSaturnPtr(0x2020fc));\n    gRiderTable[6].m_pExtraData = readRiderDefinitionSub(gCommonFile->getSaturnPtr(0x202f00));"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldDragon.cpp")
  set(map_exploration_old [=[static void fieldTerrainCallback(s32 subFieldIndex, sVec3_FP* pPos, sVec3_FP* pAngle)
{
    // Table at 0x0020a388 indexed by current field index
    // Many entries are null (e.g., field 8, 0xC, 0xD, 0xE)
    // When null, this is a no-op
    Unimplemented();
}]=])
  string(FIND "${source_text}" "${map_exploration_old}" map_exploration_offset)
  if(map_exploration_offset LESS 0)
   message(FATAL_ERROR "Native field map exploration callback boundary changed")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_map_exploration.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_map_exploration.inc" map_exploration_native)
  string(REPLACE "${map_exploration_old}" "${map_exploration_native}" source_text "${source_text}")
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"commonOverlay.h\"" source_text "${source_text}")
  set(actor_base_anchor "            dragonFieldTaskDrawSub1Sub0();")
  string(FIND "${source_text}" "${actor_base_anchor}" actor_base_offset)
  if(actor_base_offset LESS 0)
   message(FATAL_ERROR "Field actor additive base-light anchor no longer matches")
  endif()
  string(REPLACE "${actor_base_anchor}" [=[            dragonFieldTaskDrawSub1Sub0();
            // LAGI_FIELD_ACTOR_ADDITIVE_BASE: same ordinary light as cleanup.
            sVec3_FP baseDirection, baseLight;
            baseDirection[0] = -MTH_Mul_5_6(fixedPoint(0x10000), getCos(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()), getSin(pTypedWorkArea->mC4.getInteger()));
            baseDirection[1] = MTH_Mul(fixedPoint(0x10000), getSin(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()));
            baseDirection[2] = -MTH_Mul_5_6(fixedPoint(0x10000), getCos(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()), getCos(pTypedWorkArea->mC4.getInteger()));
            transformVecByCurrentMatrix(baseDirection, baseLight);
            lagi::azel_bridge::capture_field_actor_base_light(baseLight[0].asS32(),baseLight[1].asS32(),baseLight[2].asS32(),pTypedWorkArea->mC8_normalLightColor.toU32());]=]
   source_text "${source_text}")
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\"\n#include \"lagi/platform.h\""
   source_text "${source_text}")
  # User-requested extension: retain this frame's accepted special point
  # parameters for field environment consumers, without widening the native
  # projection-selector lifetime or changing dragon/rider rendering.
  set(environment_point_anchor [=[        generateLightFalloffMap(pTypedWorkArea->mCB_falloffColor0.toU32(), pTypedWorkArea->mCE_falloffColor1.toU32(), pTypedWorkArea->mD1_falloffColor2.toU32());]=])
  string(FIND "${source_text}" "${environment_point_anchor}" environment_point_offset)
  if(environment_point_offset LESS 0)
   message(FATAL_ERROR "Field environment point capture setup no longer matches")
  endif()
  string(REPLACE "${environment_point_anchor}"
   "${environment_point_anchor}\n        if (pTypedWorkArea->m_EB_useSpecialColor)\n            lagi::azel_bridge::capture_field_environment_point_light(); // LAGI_FIELD_ENVIRONMENT_POINT_SOURCE"
   source_text "${source_text}")
  # Native 06074020 calls 06036034 (point transform with translation).
  # The reconstructed vector-only transform left the light in a different
  # space from submitted view/model origins, producing outside-range zeros.
  set(point_position_old "transformVecByCurrentMatrix(varC, lightLocation);\n\n            dragonFieldTaskDrawSub1Sub1")
  set(point_position_new "transformAndAddVecByCurrentMatrix(&varC, &lightLocation); // LAGI_NATIVE_POINT_POSITION\n\n            dragonFieldTaskDrawSub1Sub1")
  string(FIND "${source_text}" "${point_position_old}" point_position_anchor)
  if(point_position_anchor LESS 0)
   message(FATAL_ERROR "Native point position transform anchor changed")
  endif()
  string(REPLACE "${point_position_old}" "${point_position_new}" source_text "${source_text}")
  # Collection trail and sparkle already publish camera-space coordinates into
  # the native dragon work area. Keep the original transform as the fallback.
  set(animated_point_anchor "transformAndAddVecByCurrentMatrix(&varC, &lightLocation); // LAGI_NATIVE_POINT_POSITION")
  string(FIND "${source_text}" "${animated_point_anchor}" animated_point_found)
  if(animated_point_found LESS 0)
   message(FATAL_ERROR "Animated collection light position anchor changed")
  endif()
  string(REPLACE "${animated_point_anchor}"
   "${animated_point_anchor}
            // Azel's special-light lifetime is already gated by m_EB.
            // Do not tie its position to the unrelated sparkle-scale value.
            // The same world-space position is transformed to view space
            // by drawProjectedParticleWithGouraud. The native point-light
            // evaluator expects that view space, not the raw world coordinates.
            transformAndAddVecByCurrentMatrix(
                &pTypedWorkArea->mD8_sparklePosition, &lightLocation); // LAGI_COLLECTION_ANIMATED_LIGHT
            static unsigned lagiCollectionLightReports = 0;
            if (lagiCollectionLightReports < 16) {
                lagi::platform::logging::writef(\"[CollectionLight] world=%08X,%08X,%08X view=%08X,%08X,%08X scale=%08X\\n\",
                    unsigned(pTypedWorkArea->mD8_sparklePosition[0].asS32()),
                    unsigned(pTypedWorkArea->mD8_sparklePosition[1].asS32()),
                    unsigned(pTypedWorkArea->mD8_sparklePosition[2].asS32()),
                    unsigned(lightLocation[0].asS32()), unsigned(lightLocation[1].asS32()),
                    unsigned(lightLocation[2].asS32()), unsigned(pTypedWorkArea->mE4_sparkleScale.asS32()));
                ++lagiCollectionLightReports;
            } // LAGI_COLLECTION_LIGHT_TRACE"
   source_text "${source_text}")
  # Original FLD_A3 06074026 loads R7=00014000 before calling
  # point-light setup at 0601E200. The reconstruction omitted R7.
  set(lagi_point_setup_original "dragonFieldTaskDrawSub1Sub1(lightLocation[0], lightLocation[1], lightLocation[2]);")
  set(lagi_point_setup_restored "dragonFieldTaskDrawSub1Sub1(lightLocation[0], lightLocation[1], lightLocation[2], 0x14000u);")
  string(FIND "${source_text}" "${lagi_point_setup_original}" lagi_point_setup_offset)
  if(lagi_point_setup_offset EQUAL -1)
   message(FATAL_ERROR "Native collection point-light argument adapter did not apply")
  endif()
  string(REPLACE "${lagi_point_setup_original}" "${lagi_point_setup_restored}"
   source_text "${source_text}")
  # Original FLD_A3 060741CC..06074290 pops the selector and restores the
  # ordinary directional vector/color after the dragon draw, under EC/EB.
  set(point_restore_old [=[        PDS_unimplemented("dragonFieldTaskDrawSub3 for setup light during dragon rendering");]=])
  set(point_restore_new [=[        dragonFieldTaskDrawSub3Sub1(); // LAGI_NATIVE_FIELD_LIGHT_RESTORE
        sVec3_FP direction;
        direction[0] = -MTH_Mul_5_6(fixedPoint(0x10000), getCos(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()), getSin(pTypedWorkArea->mC4.getInteger()));
        direction[1] = MTH_Mul(fixedPoint(0x10000), getSin(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()));
        direction[2] = -MTH_Mul_5_6(fixedPoint(0x10000), getCos(pTypedWorkArea->mC0_lightRotationAroundDragon.getInteger()), getCos(pTypedWorkArea->mC4.getInteger()));
        sVec3_FP lightLocation;
        transformVecByCurrentMatrix(direction, lightLocation);
        setupLight(lightLocation[0], lightLocation[1], lightLocation[2], pTypedWorkArea->mC8_normalLightColor.toU32());]=])
  string(FIND "${source_text}" "${point_restore_old}" point_restore_offset)
  if(point_restore_offset LESS 0)
   message(FATAL_ERROR "Native field light restoration adapter missing")
  endif()
  string(REPLACE "${point_restore_old}" "${point_restore_new}" source_text "${source_text}")

 elseif(relative_path STREQUAL "field/fieldCamera.cpp")
  # Original A5 0606A658..69A: with no camera script, mode 0 holds
  # its authored position and tracks the live dragon. Upstream leaves a stub.
  set(fixed_camera_begin "static void cameraFollowMode_scriptTarget(sFieldCameraStatus* r4)\n{")
  set(fixed_camera_end "// 06062ac0")
  string(FIND "${source_text}" "${fixed_camera_begin}" fixed_camera_start)
  string(FIND "${source_text}" "${fixed_camera_end}" fixed_camera_stop)
  if(fixed_camera_start LESS 0 OR fixed_camera_stop LESS fixed_camera_start)
   message(FATAL_ERROR "Shared script-target camera boundaries changed")
  endif()
  math(EXPR fixed_camera_length "${fixed_camera_stop}-${fixed_camera_start}")
  string(SUBSTRING "${source_text}" ${fixed_camera_start} ${fixed_camera_length} fixed_camera_old_body)
  set(fixed_camera_stub [=[        else
        {
            assert(0);
        }]=])
  set(fixed_camera_tracking [=[        else
        {
            const sVec3_FP delta=pDragonTask->m8_pos-r4->m0_position;
            sVec2_FP lookAt;
            computeLookAt(delta,lookAt);
            r4->mC_rotation[0]=lookAt[0];
            r4->mC_rotation[1]=lookAt[1];
            r4->m24_distanceToDestination=vecDistance(r4->m0_position,pDragonTask->m8_pos);
        }]=])
  string(FIND "${fixed_camera_old_body}" "${fixed_camera_stub}" fixed_camera_stub_found)
  if(fixed_camera_stub_found LESS 0)
   message(FATAL_ERROR "Shared script-target camera fallback changed")
  endif()
  string(REPLACE "${fixed_camera_stub}" "${fixed_camera_tracking}" fixed_camera_new_body "${fixed_camera_old_body}")
  string(REPLACE "${fixed_camera_old_body}" "${fixed_camera_new_body}" source_text "${source_text}")
  if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
   string(FIND "${source_text}" "static void cameraFollowMode_posFromDragon(sFieldCameraStatus* r11, s_dragonTaskWorkArea* stack_4)" garil_camera_found)
   if(garil_camera_found LESS 0)
    message(FATAL_ERROR "Native camera altitude producer boundary changed")
   endif()
   string(APPEND source_text "\nvoid lagiAzelPrepareGarilCamera(sFieldCameraStatus* camera, s_dragonTaskWorkArea* dragon) { cameraFollowMode_posFromDragon(camera, dragon); }\n")
  endif()
  # Field Phase 4: capture Azel's exact active view matrix after it has been
  # applied to pCurrentMatrix. The bridge removes it from field submissions
  # and Neptune reapplies it once at presentation.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")
  string(REPLACE
   "    copyMatrix(pCurrentMatrix, &pTypedWorkArea->m384_viewMatrix);"
   "    copyMatrix(pCurrentMatrix, &pTypedWorkArea->m384_viewMatrix);\n    lagi::azel_bridge::capture_native_scene_view_matrix();"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "battle/homingLaser.cpp")
  # Battle homing lasers: Azel's interpolated moving laser position and its
  # own VDP1 trail palette are the authoritative source.
  set(source_text "#include \"lagi/lagi_render_bridge.h\"\n#include <cstdint>\n${source_text}")
  set(lagi_battle_laser_anchor [=[void sHomingLaserTask_Draw(sHomingLaserTask* pThis)
{
    for (int i = 9; i >= 0; i--)]=])
  string(FIND "${source_text}" "${lagi_battle_laser_anchor}" lagi_battle_laser_found)
  if(lagi_battle_laser_found LESS 0)
   message(FATAL_ERROR "Battle homing laser draw producer changed")
  endif()
  string(REPLACE "${lagi_battle_laser_anchor}" [=[void sHomingLaserTask_Draw(sHomingLaserTask* pThis)
{
    if (pThis->mF0.m10_laserData &&
        !pThis->mF0.m10_laserData->m1C_colors.empty()) {
        // The drawn homing trail uses m18_color when present. Its red-side
        // vertex is the hue at the moving head; the static first entry is
        // yellow and is not the colour shown by multi-target lasers.
        const u16 rgb555 = !pThis->mF0.m18_color.empty()
            ? pThis->mF0.m18_color[0][2]
            : pThis->mF0.m10_laserData->m1C_colors[0][2];
        const u32 rgb888 = lagi::battle_gouraud555_hue_at_peak(rgb555, 248u);
        const auto& position=pThis->m10_laserPosition;
        lagi::azel_bridge::record_transient_battle_attack_light(
            static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(pThis)),
            position[0].asS32(),position[1].asS32(),position[2].asS32(),
            rgb888); // LAGI_BATTLE_HOMING_POINT
    }
    for (int i = 9; i >= 0; i--)]=] source_text "${source_text}")

  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_laser_target_snapshot.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_laser_target_snapshot.cmake")
  endif()

 elseif(relative_path STREQUAL "battle/gunShotRootTask.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gun_target_snapshot.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gun_target_snapshot.cmake")
  endif()
  # Gunshot draw tasks provide the moving segment head and weapon-specific
  # native VDP1 Gouraud table. Avoid weapon-based hardcoded RGB choices.
  set(source_text "#include \"lagi/lagi_render_bridge.h\"\n#include <cstdint>\n${source_text}")
  set(lagi_battle_gun_anchor [=[        sGunShotTask_SetupSpriteData(pThis);

        if (!(pThis->m65 & 4))]=])
  string(FIND "${source_text}" "${lagi_battle_gun_anchor}" lagi_battle_gun_found)
  if(lagi_battle_gun_found LESS 0)
   message(FATAL_ERROR "Battle gunshot draw producer changed")
  endif()
  string(REPLACE "${lagi_battle_gun_anchor}" [=[        sGunShotTask_SetupSpriteData(pThis);
        if (pThis->m10_colorSetup && !pThis->m10_colorSetup->empty()) {
            const u16 rgb555 = (*pThis->m10_colorSetup)[0][0];
            const u32 rgb888 =
                ((u32(rgb555 & 31) << 3) << 16) |
                ((u32((rgb555 >> 5) & 31) << 3) << 8) |
                (u32((rgb555 >> 10) & 31) << 3);
            lagi::azel_bridge::record_transient_battle_attack_light(
                static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(pThis)),
                pThis->m14[0].asS32(),pThis->m14[1].asS32(),
                pThis->m14[2].asS32(),rgb888); // LAGI_BATTLE_GUN_POINT
        }

        if (!(pThis->m65 & 4))]=] source_text "${source_text}")

 elseif(relative_path STREQUAL "field/field_a3/o_fld_a3.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_screen_scenery.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_screen_scenery.inc" screen_scenery)
  set(screen_draw_anchor "void s_visdibilityCellTask::gridCellDraw_normal(s_visdibilityCellTask* pTypedWorkAread)")
  set(screen_draw_old "    if (pTypedWorkAread->m10_pCell3)\n    {\n        assert(0);\n    }")
  set(screen_load_old "    pNewData3->m8 = readGrid3(grid3, pNewData3->m10_gridSize[0], pNewData3->m10_gridSize[1]);")
  foreach(screen_boundary IN ITEMS screen_draw_anchor screen_draw_old screen_load_old)
   string(FIND "${source_text}" "${${screen_boundary}}" screen_found)
   if(screen_found LESS 0)
    message(FATAL_ERROR "Shared third scenery grid boundary changed: ${screen_boundary}")
   endif()
  endforeach()
  string(REPLACE "${screen_draw_anchor}" "${screen_scenery}\n${screen_draw_anchor}" source_text "${source_text}")
  string(REPLACE "${screen_draw_old}" "    lagiDrawFieldScreenScenery(pTypedWorkAread, r15);" source_text "${source_text}")
  string(REPLACE "${screen_load_old}" "    pNewData3->m8 = nullptr;\n    lagiScreenSceneryLayout = pNewData3;\n    lagiScreenSceneryCells = readGrid2(grid3, pNewData3->m10_gridSize[0], pNewData3->m10_gridSize[1]);" source_text "${source_text}")
  # FLD_A5 0607C2D0 reloads the saved dragon and both riders when the
  # field task's +3E reload flag is 1. The shared initializer owns this
  # flag, along with the native HP/BP refill and completion state.
  set(field_player_reload_old [=[        assert(0);
        //updateDragonIfCursorChanged(mainGameState.gameStats.dragonLevel);
        //loadRiderIfChanged(mainGameState.gameStats.rider1);
        //loadRider2IfChanged(mainGameState.gameStats.rider1);]=])
  set(field_player_reload_new [=[        updateDragonIfCursorChanged(mainGameState.gameStats.m1_dragonLevel);
        loadRiderIfChanged(mainGameState.gameStats.m2_rider1);
        loadRider2IfChanged(mainGameState.gameStats.m3_rider2);]=])
  string(FIND "${source_text}" "${field_player_reload_old}" field_player_reload_position)
  if(field_player_reload_position LESS 0)
   message(FATAL_ERROR "Azel field player reload boundary changed")
  endif()
  string(REPLACE "${field_player_reload_old}" "${field_player_reload_new}" source_text "${source_text}")
  set(garil_rider_snapshot_anchor [=[    if (gDragonState->mC_dragonType == DR_LEVEL_8_FLOATER)
    {
        assert(0);
    }
    else
    {
        createSubTaskWithArg<s_dragonTaskWorkArea, s32>(pWorkArea, param);
    }]=])
  set(garil_rider_snapshot "    if (getFieldTaskPtr()->m2C_currentFieldIndex == 3)
    {
        PDS_Log(\"[GarilFieldRiders] sub=%d entry=%d reload=%u dragon=%d saved=%u/%u loaded=%d/%d\\n\",
            int(getFieldTaskPtr()->m2E_currentSubFieldIndex),
            int(getFieldTaskPtr()->m30_fieldEntryPoint),
            unsigned(getFieldTaskPtr()->updateDragonAndRiderOnInit),
            int(gDragonState->mC_dragonType),
            unsigned(mainGameState.gameStats.m2_rider1),
            unsigned(mainGameState.gameStats.m3_rider2),
            pRider1State ? int(pRider1State->mC_riderType) : -1,
            pRider2State ? int(pRider2State->mC_riderType) : -1);
    }

${garil_rider_snapshot_anchor}")
  string(FIND "${source_text}" "${garil_rider_snapshot_anchor}" garil_rider_snapshot_position)
  if(garil_rider_snapshot_position LESS 0)
   message(FATAL_ERROR "Garil rider snapshot boundary changed")
  endif()
  string(REPLACE "${garil_rider_snapshot_anchor}" "${garil_rider_snapshot}" source_text "${source_text}")
  if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
   set(source_text "#include \"lagi/garil_script_native.h\"\n#include \"lagi/garil_script_choice.h\"\n${source_text}")
   set(garil_choice_anchor "        case 31: // used for dialog \"do you want to save\"")
   string(FIND "${source_text}" "${garil_choice_anchor}" garil_choice_found)
   if(garil_choice_found LESS 0)
    message(FATAL_ERROR "Shared field choice opcode boundary changed")
   endif()
   string(REPLACE "${garil_choice_anchor}"
    "        case 30: { // original A5 signed-count dialog action\n            const auto step=lagiAzelRunGarilChoice30(this,pScript);\n            if(step==LagiGarilChoiceStep::Continue) continue;\n            if(step==LagiGarilChoiceStep::Yield) return pScript;\n            assert(0); // foreign overlay opcode remains unrecovered\n            return m4_currentScript;\n        }\n${garil_choice_anchor}"
    source_text "${source_text}")
   set(garil_action_anchor "        m54_currentResult = gCurrentFieldOverlay->executeNative(readSaturnEA(r14), readSaturnS32(r14 + 4));")
   string(FIND "${source_text}" "${garil_action_anchor}" garil_action_found)
   if(garil_action_found LESS 0)
    message(FATAL_ERROR "Shared field native-action dispatch boundary changed")
   endif()
   string(REPLACE "${garil_action_anchor}"
    "        if (lagiAzelTryGarilScriptAction(readSaturnEA(r14), readSaturnS32(r14 + 4), m54_currentResult)) break;\n${garil_action_anchor}"
    source_text "${source_text}")
   set(garil_action0_anchor "        m54_currentResult = gCurrentFieldOverlay->executeNative(readSaturnEA(r14));")
   string(FIND "${source_text}" "${garil_action0_anchor}" garil_action0_found)
   if(garil_action0_found LESS 0)
    message(FATAL_ERROR "Shared field zero-argument native-action dispatch boundary changed")
   endif()
   string(REPLACE "${garil_action0_anchor}"
    "        if (lagiAzelTryGarilScriptAction(readSaturnEA(r14), m54_currentResult)) break;\n${garil_action0_anchor}"
    source_text "${source_text}")
  endif()
  set(source_text "#include \"lagi/platform.h\"\n#include \"lagi/lagi_render_bridge.h\"\nstruct s_itemBoxType1;\n#include \"field/fieldItemBox_type2.h\"\n#include <cstdint>\n${source_text}")
  # Follow the existing Azel trail sprite and final sparkle with the native
  # A11D special light; no new path, light color or attenuation calculation.
  set(trail_light_declaration [=[void s_LCSLaser::InitTrail(s_LCSLaser* pThis, sLaserArgs* arg)]=])
  string(FIND "${source_text}" "${trail_light_declaration}" trail_light_found)
  if(trail_light_found LESS 0)
   message(FATAL_ERROR "Collection trail light initialization anchor changed")
  endif()
  string(REPLACE "${trail_light_declaration}"
   "static void lagiStartCollectionTrailLight(s32 colorIndex); // LAGI_TRAIL_LIGHT_FORWARD
static bool lagiCollectionTrailHasLight(const s_LCSLaser* trail) {
    return trail->m24_receivedItemId >= 0 ||
        (trail->m1C && trail->m1C->m4_callback == &LCSItemBox_CallbackSavePoint);
} // LAGI_SAVE_POINT_TRAIL_LIGHT
${trail_light_declaration}"
   source_text "${source_text}")
  # Trail and sparkle both publish world-space positions. As with native
  # particle drawing, transform them by the view matrix when setting A11D.
  set(trail_light_init_anchor [=[    pThis->m154++;
    particleInitSub(&pThis->m58, (pThis->m0.m4_characterArea - (0x25C00000)) >> 3, &gFLD_A3->m_0x06095330_animatedQuad);]=])
  string(FIND "${source_text}" "${trail_light_init_anchor}" trail_init_found)
  if(trail_init_found LESS 0)
   message(FATAL_ERROR "Collection trail light initial position anchor changed")
  endif()
  string(REPLACE "${trail_light_init_anchor}"
   "${trail_light_init_anchor}
    if (lagiCollectionTrailHasLight(pThis)) {
        auto* dragon = getFieldTaskPtr()->m8_pSubFieldData->m338_pDragonTask;
        dragon->mD8_sparklePosition = pThis->m6C[0];
        dragon->mE4_sparkleScale = 0x10000;
        lagiStartCollectionTrailLight(pThis->m27); // LAGI_TRAIL_LIGHT_START
    }"
   source_text "${source_text}")
  set(trail_light_update_anchor [=[        pThis->m2C_laserUpdate(pThis);
        pThis->m158--;
    }
}

static const std::array<s_RGB8, 7> s_LCSLaser_DeleteTrailSub0Data0]=])
  string(FIND "${source_text}" "${trail_light_update_anchor}" trail_update_found)
  if(trail_update_found LESS 0)
   message(FATAL_ERROR "Collection trail light update boundary changed")
  endif()
  string(REPLACE "${trail_light_update_anchor}" [=[        pThis->m2C_laserUpdate(pThis);
        if (lagiCollectionTrailHasLight(pThis)) {
            // Same indexed sprite position as LaserTrailDraw, not a
            // separately integrated or guessed travel path.
            const s32 index = (pThis->m154 - 1) & 0xF;
            auto* dragon = getFieldTaskPtr()->m8_pSubFieldData->m338_pDragonTask;
            dragon->mD8_sparklePosition = pThis->m6C[index & 0xF]; // LAGI_TRAIL_LIGHT_FOLLOW
        }
        pThis->m158--;
    }
}

static const std::array<s_RGB8, 7> s_LCSLaser_DeleteTrailSub0Data0]=] source_text "${source_text}")
  # The native trail update writes a point and increments m154. Both
  # the primary projected sprite and its spawned trail particles must use the
  # last written slot, including during the first 16 ring-buffer updates.
  set(trail_draw_index_old [=[    s32 trailIndex;
    if (pThis->m154 < 0x11)
    {
        trailIndex = pThis->m154;
    }
    else
    {
        trailIndex = (pThis->m154 - 1) & 0xF;
    }]=])
  string(REGEX MATCHALL "if \\(pThis->m154 < 0x11\\)" invalid_trail_heads "${source_text}")
  list(LENGTH invalid_trail_heads invalid_trail_count)
  if(NOT invalid_trail_count EQUAL 2)
   message(FATAL_ERROR "Expected exactly two native trail particle index consumers")
  endif()
  set(trail_particle_index_old [=[    // Select trail ring buffer index based on build-up state
    s32 trailIndex;
    if (pThis->m154 < 0x11)
    {
        // During buildup: use sequential index
        trailIndex = pThis->m154;
    }
    else
    {
        // After buildup: use wrapped index
        trailIndex = (pThis->m154 - 1) & 0xF;
    }]=])
  string(FIND "${source_text}" "${trail_particle_index_old}" trail_particle_index_found)
  if(trail_particle_index_found LESS 0)
   message(FATAL_ERROR "Collection trail particle position anchor changed")
  endif()
  string(REPLACE "${trail_particle_index_old}"
   "    s32 trailIndex = (pThis->m154 - 1) & 0xF; // LAGI_NATIVE_TRAIL_LAST_WRITTEN"
   source_text "${source_text}")
  string(REPLACE "${trail_draw_index_old}"
   "    s32 trailIndex = (pThis->m154 - 1) & 0xF; // LAGI_NATIVE_TRAIL_LAST_WRITTEN"
   source_text "${source_text}")
  # Field LCS beam heads reuse the native color-index palette and actual last
  # written m6C position. Emit once per beam task update; no simulated path.
  # CMake processes the mounted Azel source, never extern/Azel directly.
  set(field_laser_update_anchor [=[    pThis->m144 = var4 - r5;
}]=])
  string(FIND "${source_text}" "${field_laser_update_anchor}" field_laser_update_found)
  if(field_laser_update_found LESS 0)
   message(FATAL_ERROR "Native LCS beam-head light update boundary changed")
  endif()
  string(REPLACE "${field_laser_update_anchor}" [=[    pThis->m144 = var4 - r5;
    static unsigned lagiFieldLaserSourceReports = 0;
    if (lagiFieldLaserSourceReports < 28) {
        lagi::platform::logging::writef(
            "[FieldLaserSource] index=%u head=%08X,%08X,%08X id=%u\n",
            unsigned(pThis->m27),
            unsigned(var4[0].asS32()), unsigned(var4[1].asS32()),
            unsigned(var4[2].asS32()), unsigned(pThis->m154));
        ++lagiFieldLaserSourceReports;
    }
    if (pThis->m27 < 7) {
        // Azel owns m6C and m154. The beam itself uses the live LCS
        // Gouraud gradient, not the separate collection-light palette.
        const auto& beamHead = pThis->m6C[(pThis->m154 - 1) & 0xF];
        lagi::azel_bridge::record_transient_field_laser_light(
            static_cast<u64>(reinterpret_cast<uintptr_t>(pThis)),
            beamHead[0].asS32(), beamHead[1].asS32(),
            beamHead[2].asS32(),
            lagi::gouraud555_gradient_hue_at_peak(
                *getFieldTaskPtr()->m8_pSubFieldData->m340_pLCS->m9C0,
                31u)); // LAGI_FIELD_LASER_LIGHT
    }
}]=] source_text "${source_text}")
  set(trail_light_palette_anchor "void s_LCSLaser_DeleteTrailSub0(s32 r4)")
  string(FIND "${source_text}" "${trail_light_palette_anchor}" trail_palette_found)
  if(trail_palette_found LESS 0)
   message(FATAL_ERROR "Collection trail light color palette anchor changed")
  endif()
  string(REPLACE "${trail_light_palette_anchor}" [=[static s_RGB8 lagiSaturatedCollectionLightColor(s32 colorIndex)
{
    const s_RGB8& source = s_LCSLaser_DeleteTrailSub0Data0[colorIndex];
    if (colorIndex == 2) {
        // Azel's class-2 collection swatch is red-dominant (19,0A,0E).
        // The live LCS gradient is unrelated to this item's color and can
        // resolve to neutral white. Keep this class red, including all Blast
        // Chip variants, at the existing 31-channel effect-light peak.
        const s_RGB8 red = {s8(source.m0 ? 31 : 0), 0, 0};
        static unsigned redReports = 0;
        if (redReports++ < 8)
            lagi::platform::logging::writef(
                "[CollectionRedLight] class=%d native=%u,%u,%u applied=%u,%u,%u\n",
                int(colorIndex), unsigned(u8(source.m0)),
                unsigned(u8(source.m1)), unsigned(u8(source.m2)),
                unsigned(u8(red.m0)), unsigned(u8(red.m1)),
                unsigned(u8(red.m2)));
        return red;
    }
    const u32 rgb = lagi::saturate_rgb888_peak(
        (u32(u8(source.m0)) << 16) | (u32(u8(source.m1)) << 8) |
        u32(u8(source.m2)));
    return {s8(rgb >> 16), s8(rgb >> 8), s8(rgb)};
}
static void lagiStartCollectionTrailLight(s32 colorIndex)
{
    if (colorIndex < 0 || colorIndex >= 7) return;
    auto* dragon = getFieldTaskPtr()->m8_pSubFieldData->m338_pDragonTask;
    dragon->m_E8_specialColor = lagiSaturatedCollectionLightColor(colorIndex);
    dragon->m_EB_useSpecialColor = 1;
}
void s_LCSLaser_DeleteTrailSub0(s32 r4)]=]
   source_text "${source_text}")
  string(REPLACE
   "pDragonTask->m_E8_specialColor = s_LCSLaser_DeleteTrailSub0Data0[r4];"
   "pDragonTask->m_E8_specialColor = lagiSaturatedCollectionLightColor(r4); // LAGI_COLLECTION_LIGHT_SATURATION"
   source_text "${source_text}")
  set(script_fade_trace "void scriptFunction_6067E68_fadeOut(s32 arg0)\n{")
  string(FIND "${source_text}" "${script_fade_trace}" script_fade_found)
  if(script_fade_found LESS 0)
   message(FATAL_ERROR "Field script fade timeline boundary changed")
  endif()
  string(REPLACE "${script_fade_trace}"
   "${script_fade_trace}\n    static unsigned timelineBudget=16;\n    if(timelineBudget){--timelineBudget;lagi::platform::logging::writef(\"[FieldExitTimeline] event=scriptFade duration=%d field=%d sub=%d\\n\",int(arg0*2),int(getFieldTaskPtr()->m2C_currentFieldIndex),int(getFieldTaskPtr()->m2E_currentSubFieldIndex));}"
   source_text "${source_text}")
  set(cart_smoke_old "config.m0_pPosition = (sVec3_FP*)pThis; // uses m0_position at offset 0")
  string(FIND "${source_text}" "${cart_smoke_old}" cart_smoke_found)
  if(cart_smoke_found LESS 0)
   message(FATAL_ERROR "Native cart smoke position boundary changed")
  endif()
  string(REPLACE "${cart_smoke_old}"
   "config.m0_pPosition = &pThis->m0_position; // Typed native payload, not C++ task header."
   source_text "${source_text}")
  set(navigator_default_old [=[        //06079234
        assert(0);]=])
  set(navigator_default_new [=[        // LAGI_NATIVE_NAVIGATOR_DEFAULT: 06079234, 060792BA.
        r14->m4_currentChoice = r5;
        createMultiChoiceSub1();
        r14->m0_choiceTable[r5] = 9;]=])
  string(FIND "${source_text}" "${navigator_default_old}" navigator_default_match)
  if(navigator_default_match LESS 0)
   message(FATAL_ERROR "Native navigator default-choice anchor changed")
  endif()
  string(REPLACE "${navigator_default_old}" "${navigator_default_new}" source_text "${source_text}")
  # Native 06073172: table at 060525D8 -> slot 2 -> first byte != 0.
  set(navigator_dispatch_anchor "    case 0x060730bc: // 060730bc - destination multichoice dialog")
  string(FIND "${source_text}" "${navigator_dispatch_anchor}" navigator_dispatch_match)
  if(navigator_dispatch_match LESS 0)
   message(FATAL_ERROR "Native navigator selected-text dispatch anchor changed")
  endif()
  string(REPLACE "${navigator_dispatch_anchor}"
   "    case 0x06073172: // LAGI_NATIVE_NAVIGATOR_SELECTED_TEXT\n        return lagiGlobalStringTableEntryHasText(2) ? 1 : 0;\n    case 0x06073120: // LAGI_NATIVE_NAVIGATOR_OPEN\n        return lagiOpenFieldNavigatorDialog();\n    case 0x06072f3c: // LAGI_NATIVE_NAVIGATOR_FINISH\n        return lagiFinishFieldNavigatorDialog();\n${navigator_dispatch_anchor}"
   source_text "${source_text}")
  set(navigator_text_old "selText = *(const char**)((u8*)pRadar->m1C_encounterList + pRadar->m18_currentSelection * 0x14);")
  set(navigator_text_new "selText = lagiFieldNavigatorText(*(u32*)((u8*)pRadar->m1C_encounterList + pRadar->m18_currentSelection * 0x14));")
  set(navigator_back_old "pAlloc[0] = 0; // placeholder for string pointer")
  set(navigator_back_new "pAlloc[0] = lagiFieldNavigatorDefaultTextEA(); // 06069214..1E")
  foreach(anchor IN ITEMS navigator_text_old navigator_back_old)
   string(FIND "${source_text}" "${${anchor}}" navigator_text_match)
   if(navigator_text_match LESS 0)
    message(FATAL_ERROR "Native navigator address anchor changed: ${anchor}")
   endif()
  endforeach()
  string(REPLACE "${navigator_text_old}" "${navigator_text_new}" source_text "${source_text}")
  string(REPLACE "${navigator_back_old}" "${navigator_back_new}" source_text "${source_text}")
  string(PREPEND source_text "#include \"lagi/lagi_particle_color_adapter.h\"\n")
  # Native FLD_A3: 0607AC3C indexes the trail table by frame*4 and
  # 0607AD44 selects an eight-byte orb block at 06094F64 by color type.
  # Restore omitted arguments, not renderer-side item color guesses.
  string(REPLACE
   "drawProjectedParticleWithGouraud(&pThis->m8_animQuad, &pThis->m10_position);"
   "lagiDrawParticleWithColorTable(&pThis->m8_animQuad, &pThis->m10_position, pThis->m1C_gouraudData, 4u);"
   source_text "${source_text}")
  string(REPLACE
   "drawProjectedParticleWithGouraud(&pThis->m58, &drawPos);"
   "lagiDrawParticleWithColorTable(&pThis->m58, &drawPos, gFLD_A3->getSaturnPtr(0x06094F64) + static_cast<unsigned>(pThis->m27) * 8u, 0u);"
   source_text "${source_text}")
  string(REGEX MATCHALL "lagiDrawParticleWithColorTable" lagi_collection_color_calls "${source_text}")
  list(LENGTH lagi_collection_color_calls lagi_collection_color_count)
  if(NOT lagi_collection_color_count EQUAL 2)
   message(FATAL_ERROR "Native collection color argument adapters did not apply")
  endif()
  string(PREPEND source_text "#include \"lagi/lagi_render_bridge.h\"\n")
  string(REPLACE
   "    r5->m14_index = index;"
   "    r5->m14_index = index;\n    if (r5->m0_memoryLayout.m0_mainMemoryBundle && r4->m30->m0_environmentGrid.size()) {\n        const auto bundleSlot = static_cast<std::int8_t>(std::min(2, static_cast<int>(r4->m30->mC)));\n        for (const auto& object : r4->m30->m0_environmentGrid[index]) {\n            for (unsigned lod = 0; lod < 4; ++lod) {\n                const auto offset = object.m0_modelsOffets[lod];\n                if (offset) lagi::azel_bridge::register_native_model_resource(bundleSlot, offset, r5->m0_memoryLayout.m0_mainMemoryBundle->get3DModel(offset));\n            }\n        }\n    }"
   source_text "${source_text}")
  if(NOT source_text MATCHES "register_native_model_resource")
   message(FATAL_ERROR "Field resource registration hook did not apply")
  endif()
  # Flight Phase 1 diagnostics: prove Azel reaches and initializes FLD_A3
  # before any field-specific Neptune presentation is enabled.
  string(REPLACE
   "bool initField(p_workArea workArea, const s_MCB_CGB* fieldFileList, u32 arg)\n{\n    reset3dEngine();"
   "bool initField(p_workArea workArea, const s_MCB_CGB* fieldFileList, u32 arg)\n{\n    PDS_Log(\"[LagiFlight] initField begin field=%d sub=%d arg=%u\\n\", getFieldTaskPtr()->m2C_currentFieldIndex, getFieldTaskPtr()->m2E_currentSubFieldIndex, (unsigned)arg);\n    reset3dEngine();"
   source_text "${source_text}")
  string(REPLACE
   "    loadCommonFieldResources();\n\n    setupFileList(fieldFileList);"
   "    loadCommonFieldResources();\n    PDS_Log(\"[LagiFlight] initField common-resources ready\\n\");\n\n    setupFileList(fieldFileList);\n    PDS_Log(\"[LagiFlight] initField file-list ready\\n\");"
   source_text "${source_text}")
  string(REPLACE
   "    loadFileFromFileList(0);\n    createFieldScriptTask(workArea);\n    createFieldOverlaySubTask(workArea);\n    initFieldDragon(workArea, arg);\n    createFieldOverlaySubTask2(workArea);\n    createFieldCameraTask(workArea);\n    createRandomBattleTask(workArea);\n    resetProjectVector();"
   "    loadFileFromFileList(0);\n    PDS_Log(\"[LagiFlight] initField file0 loaded\\n\");\n    createFieldScriptTask(workArea);\n    PDS_Log(\"[LagiFlight] initField script-task created\\n\");\n    createFieldOverlaySubTask(workArea);\n    PDS_Log(\"[LagiFlight] initField overlay-task created\\n\");\n    initFieldDragon(workArea, arg);\n    PDS_Log(\"[LagiFlight] initField dragon-task created\\n\");\n    createFieldOverlaySubTask2(workArea);\n    PDS_Log(\"[LagiFlight] initField overlay-task2 created\\n\");\n    createFieldCameraTask(workArea);\n    PDS_Log(\"[LagiFlight] initField camera-task created\\n\");\n    createRandomBattleTask(workArea);\n    PDS_Log(\"[LagiFlight] initField encounter-task created\\n\");\n    resetProjectVector();"
   source_text "${source_text}")
  string(REPLACE
   "    pauseEngine[2] = 1;\n\n    return true;"
   "    pauseEngine[2] = 1;\n    PDS_Log(\"[LagiFlight] initField complete\\n\");\n\n    return true;"
   source_text "${source_text}")
  string(REPLACE
   "p_workArea overlayStart_FLD_A3(p_workArea workArea, u32 arg)\n{\n    // Custom loader thing"
   "p_workArea overlayStart_FLD_A3(p_workArea workArea, u32 arg)\n{\n    PDS_Log(\"[LagiFlight] overlayStart_FLD_A3 enter field=%d sub=%d entry=%d prevSub=%d arg=%u\\n\", getFieldTaskPtr()->m2C_currentFieldIndex, getFieldTaskPtr()->m2E_currentSubFieldIndex, getFieldTaskPtr()->m30_fieldEntryPoint, getFieldTaskPtr()->m32_previousSubField, (unsigned)arg);\n    // Custom loader thing"
   source_text "${source_text}")
  string(REPLACE
   "    if (!initField(workArea, fieldFileList, arg))\n    {\n        return NULL;\n    }"
   "    if (!initField(workArea, fieldFileList, arg))\n    {\n        PDS_Log(\"[LagiFlight] overlayStart_FLD_A3 initField FAILED\\n\");\n        return NULL;\n    }\n    PDS_Log(\"[LagiFlight] overlayStart_FLD_A3 initField ok\\n\");"
   source_text "${source_text}")
  string(REPLACE
   "    //0605404C\n    loadFileFromFileList(1);"
   "    //0605404C\n    loadFileFromFileList(1);\n    PDS_Log(\"[LagiFlight] overlayStart_FLD_A3 secondary field file loaded\\n\");"
   source_text "${source_text}")

  # Azel/Saturn work areas begin cleared. Make the field-script task's
  # no-active-script invariant explicit on Vita so New Game cannot enter the
  # interpreter with stale/poisoned state before a script is queued.
  string(REPLACE
   "void s_fieldScriptWorkArea::Init(s_fieldScriptWorkArea* pFieldScriptWorkArea)\n{\n    s_fieldTaskWorkArea* pFieldTaskWorkArea = getFieldTaskPtr();"
   "void s_fieldScriptWorkArea::Init(s_fieldScriptWorkArea* pFieldScriptWorkArea)\n{\n    pFieldScriptWorkArea->m4_currentScript = sSaturnPtr::getNull();\n    pFieldScriptWorkArea->m30_cinematicBarTask = nullptr;\n    pFieldScriptWorkArea->m34 = 0;\n    pFieldScriptWorkArea->m38_dialogStringTask = nullptr;\n    pFieldScriptWorkArea->m3C_multichoiceTask = nullptr;\n    pFieldScriptWorkArea->m40_receivedItemTask = nullptr;\n    pFieldScriptWorkArea->m44_multiChoiceData = nullptr;\n    pFieldScriptWorkArea->m48_cutsceneTask = nullptr;\n    pFieldScriptWorkArea->m4C_PCMTask = nullptr;\n    pFieldScriptWorkArea->m50_scriptDelay = 0;\n    pFieldScriptWorkArea->m54_currentResult = 0;\n    pFieldScriptWorkArea->m58_debugFastForward = 0;\n    pFieldScriptWorkArea->m5C = 0;\n    pFieldScriptWorkArea->m60_canSkipScript = 0;\n    pFieldScriptWorkArea->m64_isExitingField = 0;\n    pFieldScriptWorkArea->m80 = nullptr;\n    pFieldScriptWorkArea->m84 = nullptr;\n    s_fieldTaskWorkArea* pFieldTaskWorkArea = getFieldTaskPtr();"
   source_text "${source_text}")

  # Field scripts own the decision to play PCM; Lagi supplies the platform
  # service. Avoid the upstream desktop SoLoud backend on Vita.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\"\nextern void lagiAzelFieldPlayPCM(const char* filename);"
   source_text "${source_text}")
  string(REPLACE
   "    playPCMFile(pPcmName);"
   "    lagiAzelFieldPlayPCM(pPcmName);"
   source_text "${source_text}")
  # Attribute each authored Garil cliff placement before the grid can reject it.
  string(PREPEND source_text "#include \"lagi/platform.h\"\n")
  set(garil_grid_clip_anchor "            if (!r13->m12FC_isObjectClipped(&r14->m4, r15))\n            {\n                u32 var_54 = 0;")
  string(FIND "${source_text}" "${garil_grid_clip_anchor}" garil_grid_clip_found)
  if(garil_grid_clip_found LESS 0)
   message(FATAL_ERROR "Garil grid visibility trace anchor changed")
  endif()
  set(garil_grid_clip_trace [=[            const bool clipped = r13->m12FC_isObjectClipped(&r14->m4, r15) != 0;
            const u32 objectEa = r14->EA.m_offset;
            if (objectEa >= 0x0608D7EC && objectEa < 0x0608E23C &&
                getFieldTaskPtr()->m2C_currentFieldIndex == 3 &&
                getFieldTaskPtr()->m2E_currentSubFieldIndex == 0)
            {
                bool cliff = false;
                for (unsigned lod = 0; lod < 4; ++lod)
                {
                    const u32 offset = r14->m0_modelsOffets[lod];
                    cliff |= offset >= 0x4A0 && offset <= 0x4C0 && (offset & 3) == 0;
                }
                if (cliff)
                {
                    static unsigned char seen[0xA50]{};
                    auto& flags = seen[objectEa - 0x0608D7EC];
                    const unsigned flag = clipped ? 1u : 2u;
                    if (!(flags & flag))
                    {
                        flags |= flag;
                        lagi::platform::logging::writef("[GarilGridCliff] cell=%d object=%08X clipped=%u pos=%08X,%08X,%08X rot=%04X,%04X,%04X lod=%04X,%04X,%04X,%04X\n",
                            int(pTypedWorkAread->m14_index), unsigned(objectEa), unsigned(clipped),
                            unsigned(r14->m4[0].asS32()), unsigned(r14->m4[1].asS32()), unsigned(r14->m4[2].asS32()),
                            unsigned(u16(r14->m10[0])), unsigned(u16(r14->m10[1])), unsigned(u16(r14->m10[2])),
                            unsigned(r14->m0_modelsOffets[0]), unsigned(r14->m0_modelsOffets[1]),
                            unsigned(r14->m0_modelsOffets[2]), unsigned(r14->m0_modelsOffets[3]));
                    }
                    if (clipped && !(flags & 4u))
                    {
                        flags |= 4u;
                        const u32 modelOffset = r14->m0_modelsOffets[0];
                        sProcessed3dModel* model =
                            pTypedWorkAread->m0_memoryLayout.m0_mainMemoryBundle->get3DModel(modelOffset);
                        sMatrix4x3 objectMatrix;
                        initMatrixToIdentity(&objectMatrix);
                        translateMatrix(&r14->m4, &objectMatrix);
                        rotateMatrixZYX_s16(r14->m10, &objectMatrix);
                        unsigned visibleVertices = 0;
                        unsigned firstVisible = ~0u;
                        for (unsigned vertex = 0; vertex < model->m4_numVertices; ++vertex)
                        {
                            sVec3_FP worldVertex;
                            transformAndAddVec(model->m8_vertices[vertex].toSVec3_FP(),
                                worldVertex, objectMatrix);
                            if (!r13->m12FC_isObjectClipped(&worldVertex, r15))
                            {
                                if (firstVisible == ~0u)
                                    firstVisible = vertex;
                                ++visibleVertices;
                            }
                        }
                        lagi::platform::logging::writef(
                            "[GarilGridExtent] cell=%d object=%08X model=%04X radius=%08X "
                            "vertices=%u visibleVertices=%u firstVisible=%d\n",
                            int(pTypedWorkAread->m14_index), unsigned(objectEa),
                            unsigned(modelOffset), unsigned(model->m0_radius.asS32()),
                            unsigned(model->m4_numVertices), visibleVertices,
                            firstVisible == ~0u ? -1 : int(firstVisible));
                    }
                }
            }
            if (!clipped)
            {
                u32 var_54 = 0;]=])
  string(REPLACE "${garil_grid_clip_anchor}" "${garil_grid_clip_trace}" source_text "${source_text}")

  # Phase 4 static field-grid bridge. Azel still performs clipping and LOD
  # selection; Lagi only publishes the selected rigid environment object with
  # its stable pre-view world transform.
  string(REPLACE
   "                if (r14->m0_modelsOffets[depthRangeIndex])\n                {\n                    sProcessed3dModel* pModel = pTypedWorkAread->m0_memoryLayout.m0_mainMemoryBundle->get3DModel(r14->m0_modelsOffets[depthRangeIndex]);\n                    addObjectToDrawList(pModel);\n                }"
   "                if (r14->m0_modelsOffets[depthRangeIndex])\n                {\n                    const u32 lagiModelOffset = r14->m0_modelsOffets[depthRangeIndex];\n                    sProcessed3dModel* pModel = pTypedWorkAread->m0_memoryLayout.m0_mainMemoryBundle->get3DModel(lagiModelOffset);\n\n                    sMatrix4x3 lagiWorldMatrix;\n                    initMatrixToIdentity(&lagiWorldMatrix);\n                    translateMatrix(&r14->m4, &lagiWorldMatrix);\n                    rotateMatrixZYX_s16(r14->m10, &lagiWorldMatrix);\n\n                    lagi::azel_bridge::SubmissionState lagiState{};\n                    for (unsigned int lagiRow = 0; lagiRow < 3; ++lagiRow)\n                    {\n                        for (unsigned int lagiCol = 0; lagiCol < 4; ++lagiCol)\n                        {\n                            lagiState.modelMatrix[lagiRow * 4u + lagiCol] = lagiWorldMatrix.m[lagiRow][lagiCol].asS32();\n                        }\n                    }\n                    lagiState.hasModelMatrix = true;\n                    lagiState.dynamic = false;\n                    lagi::azel_bridge::capture_current_light(lagiState);\n                    // LAGI_FLD_A3_STATIC_IDENTITY\n                    lagi::azel_bridge::set_town_submission_context(\n                        -1,\n                        static_cast<std::uint32_t>(pTypedWorkAread->m14_index),\n                        static_cast<std::uint32_t>(r14->EA.m_offset),\n                        static_cast<std::uint32_t>(lagiModelOffset),\n                        lagiState);\n\n                    addObjectToDrawList(pModel);\n                }"
   source_text "${source_text}")

  string(REPLACE
   "// LAGI_FLD_A3_STATIC_IDENTITY"
   "lagiState.fieldEnvironment = true; // LAGI_FIELD_ENVIRONMENT_POINT_TARGET\n                    // LAGI_FLD_A3_STATIC_IDENTITY"
   source_text "${source_text}")

  # o_fld_a3.cpp receives several independent generated-source patches. The
  # whole-file changed check below cannot prove that this performance-critical
  # draw-boundary replacement matched, so require its unique injected call
  # exactly once before allowing configuration to continue.
  string(REGEX MATCHALL
   "LAGI_FLD_A3_STATIC_IDENTITY"
   lagi_field_grid_static_matches
   "${source_text}")
  list(LENGTH
   lagi_field_grid_static_matches
   lagi_field_grid_static_match_count)
  if(NOT lagi_field_grid_static_match_count EQUAL 1)
   message(FATAL_ERROR
    "FLD_A3 static grid submission patch did not apply exactly once: "
    "found ${lagi_field_grid_static_match_count} matches")
  endif()

  # Native ray calls terminate in Lagi's shared VDP1 effect service.

 elseif(relative_path STREQUAL "field.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set(source_text "#include \"lagi/native_field_cells.h\"\n${source_text}")
   set(cell_dispatch_old "        gCurrentFieldOverlay->dispatchCellObjectCreation(r4, r5[i], r6);")
   string(FIND "${source_text}" "${cell_dispatch_old}" cell_dispatch_found)
   if(cell_dispatch_found LESS 0)
    message(FATAL_ERROR "Shared field cell factory dispatch boundary changed")
   endif()
   string(REPLACE "${cell_dispatch_old}"
    "        if (!lagiDispatchNativeFieldCellFactory(r4, r5[i], r6))\n${cell_dispatch_old}" source_text "${source_text}")
  endif()
  # MAIN06011EEC..06011F26 converts native statuses56/63/6D to WORLD
  # indices by ADD #-50 before the six-bit write. Upstream omitted this.
  foreach(field_route_status 86 99 109)
   set(field_route_old "mainGameState.setPackedBits(135, 6, ${field_route_status});")
   string(FIND "${source_text}" "${field_route_old}" field_route_found)
   if(field_route_found LESS 0)
    message(FATAL_ERROR "Native field WORLD-route conversion anchor changed")
   endif()
   string(REPLACE "${field_route_old}"
    "mainGameState.setPackedBits(135, 6, ${field_route_status} - 0x50);"
    source_text "${source_text}")
  endforeach()
  string(REPLACE
   "        pNewTask->m10 = 20;"
   "        pNewTask->m10 = 20;\n        pNewTask->m14_status = 0; // LAGI_FIELD_EXIT_ZERO_STATE: original cleared task contract"
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_FIELD_EXIT_ZERO_STATE")
   message(FATAL_ERROR "Native field-exit initialization anchor changed")
  endif()
  string(PREPEND source_text "#include \"lagi/lagi_render_bridge.h\"\n")
  string(REPLACE
   "}\n\nvoid getMemoryArea(s_memoryAreaOutput* pOutput, u32 areaIndex)"
   "    if (pFileData->MCB || pFileData->CGB) lagi::azel_bridge::notify_native_bundle_loaded(static_cast<std::int8_t>(slot));\n}\n\nvoid getMemoryArea(s_memoryAreaOutput* pOutput, u32 areaIndex)"
   source_text "${source_text}")
  if(NOT source_text MATCHES "notify_native_bundle_loaded")
   message(FATAL_ERROR "Native bundle generation hook did not apply")
  endif()
  string(REPLACE
   "int findMandatoryFileOnDisc(const char* fileName)"
   "__attribute__((weak)) int findMandatoryFileOnDisc(const char* fileName)"
   source_text "${source_text}")
  string(REPLACE
   "u32 getFileSizeFromFileId(const char* fileName)"
   "__attribute__((weak)) u32 getFileSizeFromFileId(const char* fileName)"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a3/o_fld_a3_1.cpp")
  # Original FLD_A3 0605B242/0605B58A loads byte0A and mask06042F1A=02.
  # The upstream translation checks bit1 (40); native code checks bit6 (02).
  string(REGEX MATCHALL "getBit\\(0xA \\* 8 \\+ 1\\)" bird_gate_matches "${source_text}")
  list(LENGTH bird_gate_matches bird_gate_count)
  if(NOT bird_gate_count EQUAL 2)
   message(FATAL_ERROR "Expected both original A3 bird gate adapters")
  endif()
  string(REPLACE "getBit(0xA * 8 + 1)" "getBit(0xA * 8 + 6)"
   source_text "${source_text}")
 elseif(LAGI_FORBIDDEN_ZONE AND relative_path MATCHES "^battle/BTL_A7/BTL_A7_(data|env)[.]cpp$")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_a7_battle.cmake")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_2_env.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_boss_line_color.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_boss_line_color.cmake")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_ceiling_beams.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_ceiling_beams.inc")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_garil_ceiling_beams.cmake")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_ceiling_beams.inc" garil_ceiling_beams)
  lagi_adapt_garil_ceiling_beams("${source_text}" "${garil_ceiling_beams}" source_text)
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_2_data.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gigralyph_dispatch.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gigralyph_dispatch.cmake")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_3_data.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_rig.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_rig.inc" lathum_rig)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_draw.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_draw.inc" lathum_draw)
  string(APPEND lathum_rig "\n${lathum_draw}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_damage.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_damage.inc" lathum_damage)
  string(APPEND lathum_rig "\n${lathum_damage}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_emergence.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_emergence.inc" lathum_emergence)
  string(APPEND lathum_rig "\n${lathum_emergence}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_reaction.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_reaction.inc" lathum_reaction)
  string(APPEND lathum_rig "\n${lathum_reaction}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_turn.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_turn.inc" lathum_turn)
  string(APPEND lathum_rig "\n${lathum_turn}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_projectile.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_projectile.inc" lathum_projectile)
  string(APPEND lathum_rig "\n${lathum_projectile}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_ring.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_ring.inc" lathum_ring)
  string(APPEND lathum_rig "\n${lathum_ring}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_one.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_one.inc" lathum_attack_one)
  string(APPEND lathum_rig "\n${lathum_attack_one}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_two.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_two.inc" lathum_attack_two)
  string(APPEND lathum_rig "\n${lathum_attack_two}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_three.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_attack_three.inc" lathum_attack_three)
  string(APPEND lathum_rig "\n${lathum_attack_three}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_death.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_death.inc" lathum_death)
  string(APPEND lathum_rig "\n${lathum_death}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_update.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_lathum_update.inc" lathum_update)
  string(APPEND lathum_rig "\n${lathum_update}")
  set(lathum_rig "#include \"audio/systemSounds.h\"\n#include \"lagi/native_vector_transition.h\"\n#include \"lagi/native_battle_speech.h\"\n#include \"lagi/native_formation_motion.h\"\n#include \"lagi/native_battle_projectiles.h\"\n#include \"battle/battleGrid.h\"\n#include \"battle/battleEngineSub0.h\"\n#include \"battle/battleManager.h\"\n#include \"battle/battleOverlay.h\"\n#include \"battle/battleDragon.h\"\n#include \"kernel/vdp1Allocator.h\"\n#include \"battle/battleIntro.h\"\n#include \"battle/battleFormationIntroEffect.h\"\n#include \"battle/particleEffect.h\"\n${lathum_rig}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/native_battle_models.h\"\n#include \"lagi/native_task_disposal.h\"\n#include \"battle/battleTargetable.h\"\n#include \"battle/battleEnemyLifeMeter.h\"\n#include \"kernel/graphicalObject.h\"\n#include \"kernel/fileBundle.h\"\n#include \"kernel/animation.h\"\n#include \"mainMenuDebugTasks.h\"\n#include \"battle/battleTextDisplay.h\"\n#include \"battle/battleEngine.h\"\n#include \"battle/battleDamageDisplay.h\"\n#include <array>\n${source_text}")
  set(lathum_init_old "static void Init(sBTL_A5_3_LathumFormation* pThis) { Unimplemented(); }")
  string(FIND "${source_text}" "${lathum_init_old}" lathum_init_found)
  if(lathum_init_found LESS 0)
   message(FATAL_ERROR "Original Lathum initialization boundary changed")
  endif()
  string(REPLACE "struct sBTL_A5_3_LathumFormation : public s_workAreaTemplate<sBTL_A5_3_LathumFormation>" "${lathum_rig}\nstruct sBTL_A5_3_LathumFormation : public s_workAreaTemplateWithCopy<sBTL_A5_3_LathumFormation>" source_text "${source_text}")
  string(REPLACE "${lathum_init_old}" "static void Init(sBTL_A5_3_LathumFormation* pThis) { if (!lagiInitializeLathumRig(pThis,pThis->rig)) pThis->getTask()->markFinished(); }" source_text "${source_text}")
  set(lathum_update_old "static void Update(sBTL_A5_3_LathumFormation* pThis) { Unimplemented(); }")
  string(FIND "${source_text}" "${lathum_update_old}" lathum_update_found)
  if(lathum_update_found LESS 0)
   message(FATAL_ERROR "Original Lathum update boundary changed")
  endif()
  string(REPLACE "${lathum_update_old}" "static void Update(sBTL_A5_3_LathumFormation* pThis) { auto* overlay=gBattleManager->m10_battleOverlay; lagiUpdateLathumRig(pThis,pThis->rig,*overlay->m4_battleEngine,*overlay->m8_gridTask,*overlay->m18_dragon); }" source_text "${source_text}")
  set(lathum_draw_old "static void Draw(sBTL_A5_3_LathumFormation* pThis) { Unimplemented(); }")
  string(FIND "${source_text}" "${lathum_draw_old}" lathum_draw_found)
  if(lathum_draw_found LESS 0)
   message(FATAL_ERROR "Original Lathum draw boundary changed")
  endif()
  string(REPLACE "${lathum_draw_old}" "static void Draw(sBTL_A5_3_LathumFormation* pThis) { lagiDrawLathumRig(pThis,pThis->rig); }" source_text "${source_text}")
  set(lathum_storage_old "    u8 m_pad[0x18C - sizeof(s_workAreaTemplate<sBTL_A5_3_LathumFormation>)];")
  string(FIND "${source_text}" "${lathum_storage_old}" lathum_storage_found)
  if(lathum_storage_found LESS 0)
   message(FATAL_ERROR "Original Lathum host storage boundary changed")
  endif()
  string(REPLACE "${lathum_storage_old}" "    LagiLathumRig rig;" source_text "${source_text}")
  set(lathum_factory_old "        createSubTask<sBTL_A5_3_LathumFormation>((p_workArea)pParent);")
  string(FIND "${source_text}" "${lathum_factory_old}" lathum_factory_found)
  if(lathum_factory_found LESS 0)
   message(FATAL_ERROR "Original Lathum typed factory boundary changed")
  endif()
  string(REPLACE "${lathum_factory_old}" "        {\n            auto* actor=createSubTaskWithCopy<sBTL_A5_3_LathumFormation>(pParent);\n            lagi::tasks::register_work_area_disposer(actor,[](void* p){delete static_cast<sBTL_A5_3_LathumFormation*>(p);});\n        }" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/o_fld_a5_0.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(source_text "#include \"lagi/garil_mound.h\"\n${source_text}")
  set(mound_setup_old "    setupField2(pDT3, fieldA5_0_startTasks);")
  string(FIND "${source_text}" "${mound_setup_old}" mound_setup_found)
  if(mound_setup_found LESS 0)
   message(FATAL_ERROR "Original Garil cell object setup boundary changed")
  endif()
  string(REPLACE "${mound_setup_old}" "    lagiSetupGarilMoundField(pDT3, fieldA5_0_startTasks);" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/o_fld_a5.cpp")
  set(garil_ruin_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_sub4_ruin.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${garil_ruin_path}")
  file(READ "${garil_ruin_path}" garil_ruin_source)
  set(garil_ruin_old [=[// Particle system entity (size 0x150)
struct sA5ParticleEntity : public s_workAreaTemplate<sA5ParticleEntity>
{
    u8 m0_data[0x150]; // size 0x150
};
static void a5ParticleEntity_Init(sA5ParticleEntity* p) { Unimplemented(); } // 0605E99C
static void a5ParticleEntity_Update(sA5ParticleEntity* p) { Unimplemented(); } // 0605E8EE
static void a5ParticleEntity_Draw(sA5ParticleEntity* p) { Unimplemented(); } // 0605E7E8]=])
  string(FIND "${source_text}" "${garil_ruin_old}" garil_ruin_found)
  if(garil_ruin_found LESS 0)
   message(FATAL_ERROR "Garil subarea 4 ruin task boundary changed")
  endif()
  string(REPLACE "${garil_ruin_old}" "${garil_ruin_source}" source_text "${source_text}")
  set(garil_tornado_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_sub4_tornado.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${garil_tornado_path}")
  file(READ "${garil_tornado_path}" garil_tornado_source)
  set(garil_tornado_old [=[struct sA5LightEffectSubtask : public s_workAreaTemplate<sA5LightEffectSubtask>
{
    u8 m0_data[0x4C];
    // size 0x4C
};
static void a5LightEffectSubtask_Init(sA5LightEffectSubtask*) { Unimplemented(); }  // 0605FF00
static void a5LightEffectSubtask_Update(sA5LightEffectSubtask*) { Unimplemented(); } // 0605FF5C
static void a5LightEffectSubtask_Draw(sA5LightEffectSubtask*) { Unimplemented(); }   // 06060114

]=])
  string(FIND "${source_text}" "${garil_tornado_old}" garil_tornado_found)
  if(garil_tornado_found LESS 0)
   message(FATAL_ERROR "Garil native tornado task boundary changed")
  endif()
  string(REPLACE "${garil_tornado_old}" "${garil_tornado_source}\n" source_text "${source_text}")
  string(REPLACE "(sVec3_FP*)&pEffect->m0_data[8]" "&pEffect->position" source_text "${source_text}")
  string(PREPEND source_text "#include \"processModel.h\"\n#include \"3dModels.h\"\n#include \"lagi/lagi_render_bridge.h\"\n#include \"lagi/platform.h\"\n")
  set(oasis_baldor_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_baldor.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${oasis_baldor_path}")
  file(READ "${oasis_baldor_path}" oasis_baldor_source)
  set(oasis_baldor_old [=[void createA5_baldorWormBody(p_workArea parent)
{
    Unimplemented(); // createSubTaskFromFunction size 0x138, loads Baldor body with 3D models/animation
}]=])
  string(FIND "${source_text}" "${oasis_baldor_old}" oasis_baldor_found)
  if(oasis_baldor_found LESS 0)
   message(FATAL_ERROR "Green Oasis Baldor constructor boundary changed")
  endif()
  string(REPLACE "${oasis_baldor_old}" "${oasis_baldor_source}" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/garil_story_worm.h\"\n#include \"kernel/monsterPart.h\"\n#include \"3dEngine.h\"\n${source_text}")
  set(a5_horizon_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_a5_horizon.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${a5_horizon_path}")
  file(READ "${a5_horizon_path}" a5_horizon_source)
  set(a5_horizon_task "static void createA5_encounterConfigInner")
  set(a5_horizon_callbacks "{ &a5EncounterConfigInit, nullptr, nullptr, nullptr }")
  string(FIND "${source_text}" "${a5_horizon_task}" a5_horizon_task_position)
  string(FIND "${source_text}" "${a5_horizon_callbacks}" a5_horizon_callbacks_position)
  if(a5_horizon_task_position LESS 0 OR a5_horizon_callbacks_position LESS 0)
   message(FATAL_ERROR "Original Garil horizon task boundary changed")
  endif()
  string(REPLACE "    s16 m10_radarOffset;" "    s32 m8_scrollX;\n    s32 mC_horizonY;\n    s16 m10_radarOffset;"
   source_text "${source_text}")
  string(REPLACE "${a5_horizon_task}" "${a5_horizon_source}\n${a5_horizon_task}" source_text "${source_text}")
  string(REPLACE "${a5_horizon_callbacks}" "{ &a5EncounterConfigInit, &lagiA5HorizonUpdate, &lagiA5HorizonDraw, nullptr }"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldItemBox_type0.cpp")
  set(oasis_decor_old [=[    PDS_unimplemented("LCSItemBox_Callback0Sub0");]=])
  string(FIND "${source_text}" "${oasis_decor_old}" oasis_decor_found)
  if(oasis_decor_found LESS 0)
   message(FATAL_ERROR "Green Oasis item-box impact boundary changed")
  endif()
  string(REPLACE "${oasis_decor_old}" [=[    const auto* field = getFieldTaskPtr();
    if (field && field->m2C_currentFieldIndex == 3 && field->m2E_currentSubFieldIndex == 2) {
        extern void lagiEmitOasisItemBoxDust(const sVec3_FP&);
        lagiEmitOasisItemBoxDust(pThis->m3C_pos);
        return;
    }
    PDS_unimplemented("LCSItemBox_Callback0Sub0");]=] source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/o_fld_a5_2.cpp")
  set(oasis_pits_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_sand_pits.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${oasis_pits_path}")
  file(READ "${oasis_pits_path}" oasis_pits_source)
  set(oasis_setup "    setupField2(pDT3, fieldA5_2_startTasks);")
  string(FIND "${source_text}" "${oasis_setup}" oasis_setup_position)
  if(oasis_setup_position LESS 0)
   message(FATAL_ERROR "Green Oasis field placement boundary changed")
  endif()
  string(REPLACE "${oasis_setup}" "    lagiSetupGreenOasisField(pDT3, fieldA5_2_startTasks);" source_text "${source_text}")
  string(REPLACE "// 0605a768" "${oasis_pits_source}\n// 0605a768" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/native_field_cells.h\"\n#include \"field/fieldVisibilityGrid.h\"\n#include \"kernel/fileBundle.h\"\n#include \"kernel/vdp1AnimatedQuad.h\"\n#include \"field/fieldModelRender.h\"\n#include \"3dEngine.h\"\n${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/o_fld_a5_4.cpp")
  set(garil_sub4_setup "    setupField2(pDT3, fieldA5_4_startTasks);")
  string(FIND "${source_text}" "${garil_sub4_setup}" garil_sub4_setup_position)
  if(garil_sub4_setup_position LESS 0)
   message(FATAL_ERROR "Garil subarea 4 field-cell setup boundary changed")
  endif()
  string(REPLACE "${garil_sub4_setup}" "    lagiSetupGarilSub4Field(pDT3, fieldA5_4_startTasks);" source_text "${source_text}")
  string(REPLACE "// 0605a816" "extern void lagiSetupGarilSub4Field(s_DataTable3*, void(*)(p_workArea));\n\n// 0605a816" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldDebrisScatter.cpp")
  set(debris_pose_old [=[    // Get pose data for initial bone positions
    s_3dModel* pModel = nullptr;
    // The parent task should have a s_3dModel - find it
    // For the crashed ship, the model is at offset 0x40 in the parent struct
    // We pass it through the params indirectly via position/rotation]=])
  string(FIND "${source_text}" "${debris_pose_old}" debris_pose_found)
  if(debris_pose_found LESS 0)
   message(FATAL_ERROR "Shared debris static pose initialization boundary changed")
  endif()
  string(REPLACE "${debris_pose_old}" [=[    // The descriptor owns the hierarchy/pose keys; no parent-layout cast.
    s_3dModel lagiPoseModel;
    if(!init3DModelRawData(parent,&lagiPoseModel,0,pBundle,params->m34_modelOffset,
        nullptr,pBundle->getStaticPose(params->m36_poseOffset,numBones),nullptr,nullptr)) {
        pTask->getTask()->markFinished();return nullptr;
    }
    stepAnimation(&lagiPoseModel);]=] source_text "${source_text}")
  set(debris_bones_old "initBonesFromHierarchy(pTask, pHierarchy, boneIdx, rootMatrix, nullptr);")
  string(FIND "${source_text}" "${debris_bones_old}" debris_bones_found)
  if(debris_bones_found LESS 0)
   message(FATAL_ERROR "Shared debris posed hierarchy binding changed")
  endif()
  string(REPLACE "${debris_bones_old}" "initBonesFromHierarchy(pTask, pHierarchy, boneIdx, rootMatrix, &lagiPoseModel);" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"mainMenuDebugTasks.h\"\n${source_text}")
 elseif(LAGI_FORBIDDEN_ZONE AND relative_path STREQUAL "field/battleStart.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCallbackBoundary.cmake")
  # The field tasks were paused, but the battle replaced their sound bank.
  # Rebind the active loop once when that bank is ready. Ownership stays
  # with the segments, including the original last-owner stop.
  set(resume_audio [=[playPCM(pThis, soundBank);
                auto* field = getFieldTaskPtr();
                if (field->m2C_currentFieldIndex == 4 && field->m2E_currentSubFieldIndex == 0) {
                    auto* a7 = getFieldSpecificData_A7();
                    if (a7 && a7->m278 != 0) {
                        lagi::platform::logging::writef("[A7Water] resume owners=%u\n", unsigned(a7->m278));
                        playSystemSoundEffect(0x70);
                    }
                }]=])
  lagi_field_callback_replace_exact("${source_text}" "playPCM(pThis, soundBank);"
    "${resume_audio}" "A7 resume travel audio" source_text)
  string(REPLACE "#include \"battleStart.h\"" "#include \"battleStart.h\"\n#include \"field/field_a7/o_fld_a7.h\"\n#include \"lagi/platform.h\"" source_text "${source_text}")
 elseif(LAGI_FORBIDDEN_ZONE AND relative_path MATCHES "^field/field_a7/(o_fld_a7|a7_skyTransporter|a7_skyTransporterSegment|a7_beamChargeWobble|a7_effectTask|o_fld_a7_common)[.]cpp$")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_forbidden_zone.cmake")
 elseif(relative_path STREQUAL "field/fieldHorizon.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_field_horizon.cmake")
 elseif(relative_path STREQUAL "field/fieldAnimRingSubTask.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_anim_ring_draw.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_anim_ring_draw.inc" ring_draw)
  foreach(ring_function IN ITEMS animRingSubTask_DrawAlt animRingSubTask_Draw)
   set(ring_stub "static void ${ring_function}(sAnimRingSubTask* /*pThis*/)\n{\n    Unimplemented();\n}")
   string(FIND "${source_text}" "${ring_stub}" ring_stub_found)
   if(ring_stub_found LESS 0)
    message(FATAL_ERROR "Shared native ring draw boundary changed: ${ring_function}")
   endif()
   string(REPLACE "${ring_stub}" "" source_text "${source_text}")
  endforeach()
  string(REPLACE "// 0607fafc" "${ring_draw}\n// 0607fafc" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/native_formation_motion.h\"\n#include \"kernel/rayDisplay.h\"\n${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_skyEntity.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_monolith_settled.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_monolith_settled.inc" oasis_settled)
  set(oasis_sky_init "// 0605ABD4")
  set(oasis_sky_reload "        Unimplemented(); // FUN_FLD_A5__0605aef4 alternate setup + change update method")
  foreach(oasis_sky_boundary IN ITEMS "${oasis_sky_init}" "${oasis_sky_reload}" "    u8 m118_pad[4];")
   string(FIND "${source_text}" "${oasis_sky_boundary}" oasis_sky_found)
   if(oasis_sky_found LESS 0)
    message(FATAL_ERROR "Oasis monolith settled boundary changed: ${oasis_sky_boundary}")
   endif()
  endforeach()
  string(REPLACE "    u8 m118_pad[4];" "    p_workArea lagiDebris=nullptr;" source_text "${source_text}")
  foreach(oasis_part IN ITEMS effects activation)
   set(oasis_part_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_monolith_${oasis_part}.inc")
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${oasis_part_path}")
   file(READ "${oasis_part_path}" oasis_part_source)
   string(APPEND oasis_settled "\n${oasis_part_source}")
  endforeach()
  string(REPLACE "${oasis_sky_init}" "${oasis_settled}\n${oasis_sky_init}" source_text "${source_text}")
  string(REPLACE "initFieldModelRenderContext(&p->m8_modelCtx, p, nullptr," "initFieldModelRenderContext(&p->m8_modelCtx, p, reinterpret_cast<void*>(&lagiOasisMonolithActivate)," source_text "${source_text}")
  string(REPLACE "${oasis_sky_reload}" "        lagiOasisMonolithSetupDebris(p,true);\n        p->m_UpdateMethod=&lagiOasisMonolithSettledUpdate;" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"field/fieldDebrisScatter.h\"\n#include \"field/fieldAnimRingSubTask.h\"\n#include \"audio/systemSounds.h\"\n#include \"audio/soundDriver.h\"\n${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_sandfallEntity.cpp")
  # These MCB slots contain native per-polygon color records, not models.
  foreach(lod IN ITEMS 0 1)
   if(lod EQUAL 0)
    set(sandfall_model "a5Sandfall_secondaryModelOffsets[p->m54]")
   else()
    set(sandfall_model "0xA14")
   endif()
   set(sandfall_draw_old "drawCurrentObjectInstanced(
                    pBundle->get3DModel(${sandfall_model}),
                    pBundle->get3DModel(a5Sandfall_instanceOffsets_lod${lod}[p->m64]));")
   string(FIND "${source_text}" "${sandfall_draw_old}" sandfall_draw_found)
   if(sandfall_draw_found LESS 0)
    message(FATAL_ERROR "Green Oasis sandfall LOD ${lod} draw boundary changed")
   endif()
   string(REPLACE "${sandfall_draw_old}" "addObjectToDrawListWithColorAnimation(
                    pBundle->get3DModel(${sandfall_model}),
                    pBundle->getRawFileAtOffset(a5Sandfall_instanceOffsets_lod${lod}[p->m64]));"
    source_text "${source_text}")
  endforeach()
  # The cutscene retains its target pointer for the lifetime of the task.
  set(sandfall_camera_old "(sVec3_FP*)getSaturnPtr(gFLD_A5->getSaturnPtr(0x06099FD4))")
  string(FIND "${source_text}" "${sandfall_camera_old}" sandfall_camera_found)
  if(sandfall_camera_found LESS 0)
   message(FATAL_ERROR "Green Oasis sandfall camera target boundary changed")
  endif()
  string(REPLACE "    sVec3_FP m48_renderPosition;" "    sVec3_FP m48_renderPosition;
    sVec3_FP lagiDiscoveryCameraTarget;"
   source_text "${source_text}")
  string(REPLACE "    a5CutsceneCameraInit((p_workArea)pThis," "    pThis->lagiDiscoveryCameraTarget = readSaturnVec3(gFLD_A5->getSaturnPtr(0x06099FD4));
    a5CutsceneCameraInit((p_workArea)pThis,"
   source_text "${source_text}")
  string(REPLACE "${sandfall_camera_old}" "&pThis->lagiDiscoveryCameraTarget" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_discovery_camera.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_oasis_discovery_camera.inc" oasis_orbit_camera)
  string(REPLACE "    sVec3_FP lagiDiscoveryCameraTarget;" "    sVec3_FP lagiDiscoveryCameraTarget;\n    std::vector<s_scriptData2> lagiDiscoveryOrbitFrames;" source_text "${source_text}")
  set(oasis_orbit_anchor "// 0605A236 - sandfall discovery callback:")
  string(FIND "${source_text}" "${oasis_orbit_anchor}" oasis_orbit_found)
  if(oasis_orbit_found LESS 0)
   message(FATAL_ERROR "Oasis discovery orbit-camera boundary changed")
  endif()
  string(REPLACE "${oasis_orbit_anchor}" "${oasis_orbit_camera}\n${oasis_orbit_anchor}" source_text "${source_text}")
  string(REPLACE "a5CutsceneCameraInit((p_workArea)pThis," "lagiStartOasisDiscoveryOrbitCamera(pThis," source_text "${source_text}")
  string(REPLACE "#include \"field/fieldCutsceneTask2.h\"" "#include \"field/fieldCutsceneTask2.h\"\n#include \"field/fieldCutsceneTask3.h\"" source_text "${source_text}")

  set(source_text "#include \"lagi/lagi_render_bridge.h\"
${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_exitTriggerEntity.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_exit_trace.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_exit_trace.inc" garil_exit_trace)
  string(REPLACE "    // Saturn size 0x6C" "    int lagiTraceLastMode=-1, lagiTraceLastScript=-1;\n    unsigned lagiTraceTicks=0, lagiTraceReports=0;\n    // Saturn size 0x6C" source_text "${source_text}")
  string(REPLACE "// 0605661C - update" "${garil_exit_trace}\n// 0605661C - update" source_text "${source_text}")
  set(garil_exit_tick "    updateFieldModelRenderContext(&pThis->m34_modelCtx);")
  string(FIND "${source_text}" "${garil_exit_tick}" garil_exit_tick_found)
  if(garil_exit_tick_found LESS 0)
   message(FATAL_ERROR "Garil main exit observation boundary changed")
  endif()
  string(REPLACE "${garil_exit_tick}" "${garil_exit_tick}\n    lagiTraceGarilMainExit(pThis);" source_text "${source_text}")
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  # A5 06056714/0605672E write child+10 (stored intensity), NOT current
  # intensity at native+C. Saturn offsets cannot index a C++ work area.
  set(garil_vibration_old "*(s32*)((u8*)pThis->m2C_childTask + 0x10)")
  string(REGEX MATCHALL "\\*\\(s32\\*\\)\\(\\(u8\\*\\)pThis->m2C_childTask \\+ 0x10\\)" garil_vibration_matches "${source_text}")
  list(LENGTH garil_vibration_matches garil_vibration_count)
  if(NOT garil_vibration_count EQUAL 2)
   message(FATAL_ERROR "Expected both native Garil vibration writes")
  endif()
  string(REPLACE "${garil_vibration_old}"
   "static_cast<sA5ExitTriggerVibrationTask*>(pThis->m2C_childTask)->m14_storedIntensity"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a3/o_fld_a3_2.cpp")
  set(fish_motion_old [=[            // Compute values using sin/cos tables (results not stored to struct in mode 0,
            // only used for return value which the task scheduler ignores)
            u32 angle = ((u32)(s32)pThis->m20_rotAngle >> 16) & 0xFFF;
            fixedPoint sinResult = MTH_Mul(pThis->m28_amplitude, getSin(angle));

            // MTH_Mul_5_6: m28 * cos(angle) + m2C (result unused in mode 0)
            fixedPoint cosAngle = getCos(angle);
            MTH_Mul(pThis->m28_amplitude, cosAngle);

            u32 angle2 = ((u32)(s32)pThis->m30_param2 >> 16) & 0xFFF;
            MTH_Mul(sinResult, getCos(angle2));]=])
  string(FIND "${source_text}" "${fish_motion_old}" fish_motion_found)
  if(fish_motion_found LESS 0)
   message(FATAL_ERROR "Native A3 water wildlife motion boundary changed")
  endif()
  set(fish_motion_new [=[            // FLD_A3 06055BF0..06055C60: retain the native orbit results.
            const u32 angle = ((u32)(s32)pThis->m20_rotAngle >> 16) & 0xFFF;
            const fixedPoint a = MTH_Mul(pThis->m28_amplitude, getSin(angle));
            const fixedPoint b = MTH_Mul_5_6(pThis->m28_amplitude, getCos(angle), pThis->m2C_param);
            const u32 heading = ((u32)(s32)pThis->m30_param2 >> 16) & 0xFFF;
            pThis->m14_LCSPosition.m0_X = pThis->m8_position.m0_X + MTH_Mul(a, getCos(heading)) - MTH_Mul(b, getSin(heading));
            pThis->m14_LCSPosition.m8_Z = pThis->m8_position.m8_Z + MTH_Mul(a, getSin(heading)) + MTH_Mul(b, getCos(heading));
            pThis->m24_computedY = pThis->m20_rotAngle - pThis->m30_param2 + 0x4000000;
            updateLCSTarget(&pThis->m40_LCSTarget);]=])
  string(REPLACE "${fish_motion_old}" "${fish_motion_new}" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldEncounterTask.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # MAIN 0600C748..0600C75A: TST/MOVT/XOR produces 0 for a clear
  # story bit, 1 for a set bit, then multiplies by eight. Azel's getBit
  # returns true for set, so the reconstruction's extra XOR reverses it.
  set(encounter_selector_old "pRandomEncounterData + 4 + (mainGameState.getBit(bitIndex) ^ 1) * 8")
  string(FIND "${source_text}" "${encounter_selector_old}" encounter_selector_found)
  if(encounter_selector_found LESS 0)
   message(FATAL_ERROR "Native encounter story selector boundary changed")
  endif()
  string(REPLACE "${encounter_selector_old}"
   "pRandomEncounterData + 4 + (mainGameState.getBit(bitIndex) ? 8 : 0)"
   source_text "${source_text}")
  string(REPLACE "void encounterTaskInit(sEncouterTask* pThis, s_workArea* pArg)"
   "#include \"lagi_encounter_trace.inc\"\n\nvoid encounterTaskInit(sEncouterTask* pThis, s_workArea* pArg)"
   source_text "${source_text}")
  string(REPLACE "    if (!getEncounterArea(pThis))\n    {\n        noEncounterData();"
   "    if (!getEncounterArea(pThis))\n    {\n        lagiReportEncounterState(pThis,sSaturnPtr::getNull(),1);\n        noEncounterData();"
   source_text "${source_text}")
  string(REPLACE "    if (readSaturnS32(local_8 + 0xC) < 0)\n    {\n        noEncounterData();"
   "    if (readSaturnS32(local_8 + 0xC) < 0)\n    {\n        lagiReportEncounterState(pThis,sSaturnPtr::getNull(),2);\n        noEncounterData();"
   source_text "${source_text}")
  string(REPLACE "    // if moving and there is a valid entry"
   "    lagiReportEncounterState(pThis,local_8,3);\n\n    // if moving and there is a valid entry"
   source_text "${source_text}")
  string(REPLACE "        if (hasEncounterData == 0)\n        {"
   "        if (hasEncounterData == 0)\n        {\n            lagiReportEncounterState(pThis,sSaturnPtr::getNull(),0);"
   source_text "${source_text}")
  string(REPLACE "        pThis->mC = readSaturnS8(pRandomEncounterData + 1);"
   "        pThis->mC = readSaturnS8(pRandomEncounterData + 1);\n        PDS_Log(\"[NativeEncounterTable] field=%d storyBit=%u value=%d selector=%08X root=%08X overlay=%d\\n\", fieldTaskPtr->m2C_currentFieldIndex, bitIndex, mainGameState.getBit(bitIndex), pThis->m18.m_offset, readSaturnEA(pThis->m18).m_offset, pThis->mC);"
   source_text "${source_text}")
  string(REPLACE "                int randomValue = performModulo2(100, randomNumber());"
   "                int randomValue = performModulo2(100, randomNumber());\n                PDS_Log(\"[NativeEncounterRoll] row=%08X chance=%d roll=%d attempts=%d/%d\\n\", local_8.m_offset, cVar1, randomValue, pThis->mE, pThis->mF);"
   source_text "${source_text}")
  # PDS_Log is intentionally a no-op on Vita. Route only these diagnostic
  # lines through the platform sink; do not enable global per-task logging.
  string(REPLACE "PDS_Log(\"[NativeEncounter" "lagi::platform::logging::writef(\"[NativeEncounter" source_text "${source_text}")
  foreach(encounter_marker NativeEncounterTable NativeEncounterRoll)
   string(FIND "${source_text}" "lagi::platform::logging::writef(\"[${encounter_marker}]" encounter_log_found)
   if(encounter_log_found LESS 0)
    message(FATAL_ERROR "Native encounter logging boundary changed: ${encounter_marker}")
   endif()
  endforeach()
  # Native graphics return 06028668 is absent upstream. Keep native encounter
  # state decisions; replace only platform storage/copy/resource ownership.
  string(FIND "${source_text}" "// 0602849a\nstruct sGraphicsBackup" backup_begin)
  string(FIND "${source_text}" "void encounterTaskUpdate(sEncouterTask* pThis)" backup_end)
  if(backup_begin LESS 0 OR backup_end LESS backup_begin)
   message(FATAL_ERROR "Native battle graphics backup boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${backup_begin} backup_prefix)
  string(SUBSTRING "${source_text}" ${backup_end} -1 backup_suffix)
  set(source_text "${backup_prefix}#include \"lagi/battle_graphics.h\"\n\nvoid* backupGraphicsToEnterBattle(sEncouterTask*, s32 includeFade)\n{\n    return lagiCaptureBattleGraphics(includeFade != 0);\n}\n\n${backup_suffix}")
  set(restore_marker "// TODO: restore graphics from backup (FUN_06028668)")
  string(FIND "${source_text}" "${restore_marker}" restore_found)
  if(restore_found LESS 0)
   message(FATAL_ERROR "Native battle graphics restore sites changed")
  endif()
  string(REPLACE "${restore_marker}" "if (!lagiRestoreBattleGraphics(pThis->m20)) return;" source_text "${source_text}")
  # Stage/validate all reload bytes before sound cleanup, so an I/O retry
  # cannot pop the native sequence stack a second time.
  string(REPLACE "        s8 battleResult = gBattleManager->mE;" "        if (!lagiPrepareBattleGraphicsRestore(pThis->m20)) return;\n        s8 battleResult = gBattleManager->mE;" source_text "${source_text}")
  set(capture_marker "        pThis->m20 = backupGraphicsToEnterBattle(pThis, 0);")
  string(REPLACE "${capture_marker}" "${capture_marker}\n        if (!pThis->m20)\n        {\n            pThis->m4->getTask()->clearPaused();\n            graphicEngineStatus.m40AC.m1_isMenuAllowed = pThis->m1;\n            return; // do not enter battle without restorable graphics\n        }" source_text "${source_text}")
  string(REPLACE "void encounterTaskDelete(sEncouterTask* pThis)\n{\n    encounterTaskVar0 = 0;" "void encounterTaskDelete(sEncouterTask* pThis)\n{\n    lagiDiscardBattleGraphics(pThis->m20);\n    encounterTaskVar0 = 0;" source_text "${source_text}")
  set(return_fade_anchor "        encounterTaskVar0 = 2;\n        pThis->m0_status = 1; // reset to idle")
  string(FIND "${source_text}" "${return_fade_anchor}" return_fade_found)
  if(return_fade_found LESS 0)
   message(FATAL_ERROR "Native encounter return fade boundary changed")
  endif()
  # MAIN 0600C888..0600C8AE restores both saved field fade targets over 30
  # frames after audio readiness and field unpause. Zero is black, not clear.
  string(REPLACE "${return_fade_anchor}"
   "        fadePalette(&g_fadeControls.m0_fade0, convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color), g_fadeControls.m_48, 0x1E);\n        fadePalette(&g_fadeControls.m24_fade1, convertColorToU32ForFade(g_fadeControls.m24_fade1.m0_color), g_fadeControls.m_4A, 0x1E);\n${return_fade_anchor}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A3/BTL_A3_map6.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_grid_columns.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_grid_columns.inc" battle_columns)
  set(battle_columns_old "void battleGrid_cellFunc1(s32, sWorldGrid*)\n{\n    Unimplemented();\n}\n\nvoid battleGrid_cellFunc2(s32, sWorldGrid*)\n{\n    Unimplemented();\n}")
  string(FIND "${source_text}" "${battle_columns_old}" battle_columns_found)
  if(battle_columns_found LESS 0)
   message(FATAL_ERROR "Shared battle grid column boundaries changed")
  endif()
  string(REPLACE "${battle_columns_old}" "${battle_columns}" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleGrid.cpp")
  # Capture the native root immediately after camera generation, before
  # local model transforms. Field encounters keep module mode 3, so they
  # must replace that frame's view with the grid's view, not the paused field.
  set(battle_camera_anchor "    generateCameraMatrix(&cameraProperties2, transformedCameraPosition, transformedCameraTarget, transformedCameraUp);")
  string(FIND "${source_text}" "${battle_camera_anchor}" battle_camera_found)
  if(battle_camera_found LESS 0)
   message(FATAL_ERROR "Native battle camera publication anchor changed")
  endif()
  set(source_text "#include \"lagi/lagi_render_bridge.h\"\n${source_text}")
  string(REPLACE "${battle_camera_anchor}" "${battle_camera_anchor}\n    lagi::azel_bridge::capture_native_scene_view_matrix();" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A3_2/BTL_A3_2.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  string(REPLACE "#include \"BTL_A3_2_data.h\""
   "#include \"BTL_A3_2_data.h\"\n#include \"audio/soundDriver.h\"\n#include \"battle/battleManager.h\"\n#include \"battle/battleOverlay.h\"\n#include \"lagi_arachnoth_music.inc\"" source_text "${source_text}")
  string(REPLACE "&battle_A3_initMusic, battle_A3_2_func0" "&lagiArachnothInitMusic, battle_A3_2_func0" source_text "${source_text}")
 elseif(relative_path STREQUAL "dragonData.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_checked_dragon_factory.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_dragon_publication.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_canonical_dragon_publication.inc" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_canonical_dragon_loader.inc")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_dragon_publication.cmake")
  lagi_adapt_canonical_dragon_loader("${source_text}" source_text)
  string(APPEND source_text "\n#include \"lagi_checked_dragon_factory.inc\"\n#include \"lagi_canonical_dragon_loader.inc\"\n")
  set(vdp_free_start "void vdp1Free(u8* ptr)")
  string(FIND "${source_text}" "${vdp_free_start}" free_begin)
  string(FIND "${source_text}" "void loadDragon(s_workArea* pWorkArea)" free_end)
  if(free_begin LESS 0 OR free_end LESS free_begin)
   message(FATAL_ERROR "Native VDP1 free boundary changed")
  endif()
  math(EXPR free_length "${free_end}-${free_begin}")
  string(SUBSTRING "${source_text}" ${free_begin} ${free_length} free_body)
  set(free_original "${free_body}")
  string(REPLACE "    if (!pNode) return;" [=[    if (!pNode) return;
    // A delayed task can hold a node from a retired overlay allocator.
    // Establish ownership BEFORE dereferencing it or clearing shared VRAM.
    s_vdp1Allocator* lagiOwner = nullptr;
    const auto lagiAddress = reinterpret_cast<uintptr_t>(pNode);
    for (auto* allocator = vdp1AllocatorHead; allocator; allocator = allocator->m0_nextAllocator) {
        const auto first = reinterpret_cast<uintptr_t>(&allocator->m18_list[0]);
        const auto end = reinterpret_cast<uintptr_t>(&allocator->m18_list[0x40]);
        if (pNode == &allocator->m10_allocatedHead ||
            (lagiAddress >= first && lagiAddress < end &&
             (lagiAddress - first) % sizeof(s_vdp1AllocationNode) == 0)) {
            lagiOwner = allocator;
            break;
        }
    }
    if (!lagiOwner) return; // retired allocator: never touch the replacement scene
]=] free_body "${free_body}")
  string(REPLACE "vdp1AllocatorHead->" "lagiOwner->" free_body "${free_body}")
  string(REPLACE "${free_original}" "${free_body}" source_text "${source_text}")
 elseif(relative_path STREQUAL "kernel/graphicalObject.cpp")
  # Finished resource tasks can retire after the next overlay replaces this
  # table. Cleanup still frees their own payload; only detach a live entry
  # when its index exists AND that entry still belongs to this task.
  set(deleter_owner_guard "pThis->mC >= 0 && dramAllocatorEnd[pThis->mC].mC_fileBundle == pThis")
  string(FIND "${source_text}" "${deleter_owner_guard}" deleter_guard_found)
  if(deleter_guard_found LESS 0)
   message(FATAL_ERROR "Native resource deleter ownership boundary changed")
  endif()
  string(REPLACE "${deleter_owner_guard}"
   "pThis->mC >= 0 && static_cast<size_t>(pThis->mC) < dramAllocatorEnd.size() && dramAllocatorEnd[pThis->mC].mC_fileBundle == pThis" source_text "${source_text}")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_decoded_cache.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_decoded_cache.cmake")
   lagi_adapt_e021_npc_cache("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake")
   lagi_adapt_e021_npc_fault("${source_text}" source_text)
  endif()
 elseif(relative_path STREQUAL "town/e014/twn_e014.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(source_text "extern \"C\" void lagiSetE011FatalStage(const char*);\n${source_text}")
  foreach(e014_stage IN ITEMS "initDramAllocator(pThis, townBuffer, sizeof(townBuffer), listOfFilesToLoad);" "initVdp1Ram(pThis, 0x25C18800, 0x63800);" "registerNpcs(gTWN_E014->mTownSetups, gTWN_E014->getSaturnPtr(0x605414c), arg);" "startScriptTask(pThis);" "startE014BackgroundTask(pThis);" "startMainLogic(pThis);" "startCameraTask(pThis);")
   string(FIND "${source_text}" "    ${e014_stage}" e014_stage_found)
   if(e014_stage_found LESS 0)
    message(FATAL_ERROR "E014 startup stage boundary changed")
   endif()
   string(REPLACE "    ${e014_stage}" "    lagiSetE011FatalStage(\"E014: ${e014_stage}\");\n    ${e014_stage}" source_text "${source_text}")
  endforeach()
  string(REPLACE "#include \"twn_e014.h\"" "#include \"town/e014/twn_e014.h\"" source_text "${source_text}")
  set(source_text "int enableMainLogic();\nint townDeleteCutscene();\n${source_text}")
  string(REPLACE "    overlayScriptFunctions.m_zeroArg[0x6057724]"
   "    overlayScriptFunctions.m_zeroArg[0x60577BC] = {&townDeleteCutscene, \"E014 close cutscene\"};\n    overlayScriptFunctions.m_zeroArg[0x6056C72] = {&enableMainLogic, \"E014 restore main logic\"};\n    overlayScriptFunctions.m_zeroArg[0x6057724]" source_text "${source_text}")
 elseif(relative_path STREQUAL "town/e011/twn_e011.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  string(REPLACE "    u8 m80_debugEnabled;"
   "    u8 m80_debugEnabled;\n    alignas(u32) std::array<u8, 0xC00> lagiLineDma{}; // Stable Saturn-order DMA shadow."
   source_text "${source_text}")
  string(REPLACE "        drawCinematicBar(1);"
   "        lagi::serializeNativeLineTable(pThis->m40_heapPtr, pThis->lagiLineDma.data(), 224u*3u);\n        vdpVar1[1].m0_source[0] = reinterpret_cast<u32*>(pThis->lagiLineDma.data());\n        drawCinematicBar(1);"
   source_text "${source_text}")
  set(source_text "#include \"lagi/native_line_table.h\"\n${source_text}")
  set(source_text "extern \"C\" void lagiSetE011FatalStage(const char*);\n${source_text}")
  foreach(e011_stage_anchor IN ITEMS
    "    loadSoundBanks(-1, 0);"
    "    initDramAllocator(pThis, townBuffer, sizeof(townBuffer), listOfFilesToLoad);"
    "    initVdp1Ram(pThis, 0x25C18800, 0x63800);"
    "    registerNpcs(gTWN_E011->mTownSetups, gTWN_E011->getSaturnPtr(0x605414c), arg);"
    "    startScriptTask(pThis);"
    "    startE011BackgroundTask(pThis);"
    "    startMainLogic(pThis);"
    "    setupVdp1Proj(0x1c71c71);"
    "    startCameraTask(pThis);")
   string(FIND "${source_text}" "${e011_stage_anchor}" e011_stage_found)
   if(e011_stage_found LESS 0)
    message(FATAL_ERROR "Native E011 startup diagnostic anchor changed")
   endif()
   # Store static text only, with no per-frame logging or clock reads.
   string(REPLACE "${e011_stage_anchor}"
    "    lagiSetE011FatalStage(\"${e011_stage_anchor}\");\n${e011_stage_anchor}"
    source_text "${source_text}")
  endforeach()
  # Original E011 06054022 is MOV #0x43,R4 in the loadSoundBanks
  # delay slot (target literal 060540E4 = 0602B400), not bank 0x44.
  string(FIND "${source_text}" "    loadSoundBanks(68, 0);" e011_music_found)
  if(e011_music_found LESS 0)
   message(FATAL_ERROR "Native E011 music initialization boundary changed")
  endif()
  string(REPLACE "    loadSoundBanks(68, 0);"
   "    loadSoundBanks(67, 0); // Native E011 06054022: E443"
   source_text "${source_text}")
  set(e011_constructor "TWN_E011_data::TWN_E011_data() :")
  string(FIND "${source_text}" "${e011_constructor}" e011_constructor_found)
  if(e011_constructor_found LESS 0)
   message(FATAL_ERROR "Native E011 scheduled-effect compilation boundary changed")
  endif()
  string(REPLACE "${e011_constructor}"
   "#include \"kernel/vdp1AnimatedQuad.h\"\n#include \"menu_dragonMorph.h\"\n#include \"audio/systemSounds.h\"\n#include \"lagi_e011_scheduled_effects.inc\"\n#include \"lagi_e011_ribbon_scheduler.inc\"\n\n${e011_constructor}"
   source_text "${source_text}")
  string(REPLACE "    overlayScriptFunctions.m_twoArg[0x605cbd0]"
   "    overlayScriptFunctions.m_oneArg[0x605890C] = {&lagiE011StartSchedule, \"E011 native schedule\"};\n    overlayScriptFunctions.m_oneArg[0x605809E] = {&lagiE011StartPaletteSequence, \"E011 palette sequence\"};\n    overlayScriptFunctions.m_oneArg[0x60557E0] = {&lagiE011SetScreenWave, \"E011 screen wave\"};\n    overlayScriptFunctions.m_oneArg[0x6055872] = {&lagiE011SetScreenTracking, \"E011 screen tracking\"};\n    overlayScriptFunctions.m_twoArg[0x605cbd0]"
   source_text "${source_text}")
  set(source_text "static int lagiE011StartPaletteSequence(int);\nstatic int lagiE011SetScreenWave(int);\nstatic int lagiE011SetScreenTracking(int);\nstatic int lagiE011FadeColor(int,int,int);\nint enableMainLogic();\nint townDeleteCutscene();\n${source_text}\n#include \"lagi_e011_later_callbacks.inc\"\n")
  string(REPLACE "    overlayScriptFunctions.m_twoArg[0x605cbd0]"
   "    overlayScriptFunctions.m_zeroArg[0x60584E4] = {&townGetCutsceneHalfPosition, \"E011 remaining frames\"};\n    overlayScriptFunctions.m_zeroArg[0x605851C] = {&townDeleteCutscene, \"E011 close cutscene\"};\n    overlayScriptFunctions.m_zeroArg[0x60579D2] = {&enableMainLogic, \"E011 restore main logic\"};\n    overlayScriptFunctions.m_threeArg[0x605948C] = {&lagiE011FadeColor, \"E011 native color fade\"};\n    overlayScriptFunctions.m_twoArg[0x605cbd0]"
   source_text "${source_text}")
  set(e011_attached_draw "    static void Draw(sE011Task1* pThis)\n    {\n        pushCurrentMatrix();")
  string(FIND "${source_text}" "${e011_attached_draw}" e011_attached_found)
  if(e011_attached_found LESS 0)
   message(FATAL_ERROR "Native E011 attached actor draw boundary changed")
  endif()
  set(source_text "#include \"lagi/lagi_render_bridge.h\"\n${source_text}")
  string(REPLACE "${e011_attached_draw}"
   "    static void Draw(sE011Task1* pThis)\n    {\n        lagi::azel_bridge::begin_view_relative_submission_scope();\n        pushCurrentMatrix();" source_text "${source_text}")
  string(REPLACE "        pThis->mC_3dModel.m18_drawFunction(&pThis->mC_3dModel);\n        popMatrix();"
   "        pThis->mC_3dModel.m18_drawFunction(&pThis->mC_3dModel);\n        popMatrix();\n        lagi::azel_bridge::end_view_relative_submission_scope();" source_text "${source_text}")
  string(REPLACE "    sVec3_FP* m64_positionPtr;"
   "    sVec3_FP lagiTrackingPoint;\n    sVec3_FP* m64_positionPtr;" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A3/BTL_A3_data.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set(effect_anchor "    case 0x06054dce:\n        return urchinAttack_spawnProjectile(pParent);")
   string(FIND "${source_text}" "${effect_anchor}" effect_anchor_found)
   if(effect_anchor_found LESS 0)
    message(FATAL_ERROR "Native A3 effect dispatcher boundary changed")
   endif()
   string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
    "#include \"lagi/lagi_azel_upstream_prelude.h\"\np_workArea lagiCreateUrchinAmbientEffect(struct s_workAreaCopy*);\np_workArea lagiCreateUrchinProjectileEffect(struct s_workAreaCopy*,bool,bool);\np_workArea lagiCreateUrchinSingleProjectile(struct s_workAreaCopy*);"
    source_text "${source_text}")
   string(REPLACE "${effect_anchor}"
    "${effect_anchor}\n    case 0x06056AF2:\n        return lagiCreateUrchinAmbientEffect(pParent);"
    source_text "${source_text}")
   string(REPLACE "return urchinAttack_spawnProjectile(pParent);" "return lagiCreateUrchinSingleProjectile(pParent);" source_text "${source_text}")
   string(REPLACE "    case 0x0605699c:\n        return createPattergoMultiParticleEffect(pParent);"
    "    case 0x06056998:\n        return lagiCreateUrchinProjectileEffect(pParent,false,true);\n    case 0x0605699c:\n        return lagiCreateUrchinProjectileEffect(pParent,false,false);\n    case 0x060569A0:\n        return lagiCreateUrchinProjectileEffect(pParent,true,true);\n    case 0x060569A4:\n        return lagiCreateUrchinProjectileEffect(pParent,true,false);"
    source_text "${source_text}")
  endif()
  set(animation_reader_old "            for (int j=0; j<1; j++)\n            {\n                sGenericFormationPerTypeDataSub1C subData1C;")
  string(FIND "${source_text}" "${animation_reader_old}" animation_reader_found)
  if(animation_reader_found LESS 0)
   message(FATAL_ERROR "Native A3 animation reader boundary changed")
  endif()
  set(source_text "#include \"lagi/battle_animation_states.h\"\n${source_text}")
  set(animation_reader_new [=[            const sSaturnPtr animationTable = ptrTo1C;
            const int animationCount = lagi::battle_animation_state_count(
                animationTable, readSaturnEA(subEntry + 0x20), readSaturnEA(subEntry + 0x24),
                [](sSaturnPtr address) { return readSaturnS8(address); });
            for (int j=0; j<animationCount; j++)
            {
                ptrTo1C = animationTable + j * 0x24;
                sGenericFormationPerTypeDataSub1C subData1C;]=])
  string(REPLACE "${animation_reader_old}" "${animation_reader_new}" source_text "${source_text}")
  set(enemy_parse_anchor "            pSubEntry->m38 = readSaturnS8(subEntry + 0x38);")
  string(FIND "${source_text}" "${enemy_parse_anchor}" enemy_parse_found)
  if(enemy_parse_found LESS 0)
   message(FATAL_ERROR "Native A3 enemy parameter reader boundary changed")
  endif()
  string(REPLACE "${enemy_parse_anchor}"
   "            pSubEntry->m2C_deathMode = readSaturnU8(subEntry + 0x2C);\n            pSubEntry->m2D_hitSound = readSaturnU8(subEntry + 0x2D);\n            pSubEntry->m2E_deathSound = readSaturnU8(subEntry + 0x2E);\n            pSubEntry->m30_hitTranslation = readSaturnFP(subEntry + 0x30);\n            pSubEntry->m34_hitRotation = readSaturnFP(subEntry + 0x34);\n${enemy_parse_anchor}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldParticlePool.cpp")
  set(pool_quad_guard_old [=[s32 spawnParticleInPool(sParticlePoolManager* pManager, sParticleSpawnConfig* pDesc, s32 mode)
{]=])
  set(pool_quad_guard_new [=[s32 spawnParticleInPool(sParticlePoolManager* pManager, sParticleSpawnConfig* pDesc, s32 mode)
{
    // A rejected data record must not publish a perpetual empty slot.
    if (!pManager || !pDesc || !pDesc->m8_pQuadData || pDesc->m8_pQuadData->empty())
        return 0;]=])
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCallbackBoundary.cmake")
  lagi_field_callback_replace_exact("${source_text}" "${pool_quad_guard_old}"
    "${pool_quad_guard_new}" "${relative_path}/immutable-quad-input" source_text)
  set(pool_follow_anchor "#include \"fieldParticlePool.h\"")
  string(FIND "${source_text}" "${pool_follow_anchor}" pool_follow_found)
  if(pool_follow_found LESS 0)
   message(FATAL_ERROR "Native field particle declarations boundary changed")
  endif()
  string(REPLACE "${pool_follow_anchor}" "${pool_follow_anchor}\n#include \"lagi/field_particle_follow.h\"\n#include <new>\n#include \"lagi_field_particle_follow.inc\"" source_text "${source_text}")
  set(pool_delete_anchor "        pTask->m_UpdateMethod = &particlePoolUpdate;")
  string(FIND "${source_text}" "${pool_delete_anchor}" pool_delete_found)
  if(pool_delete_found LESS 0)
   message(FATAL_ERROR "Native field particle task lifecycle boundary changed")
  endif()
  string(REPLACE "${pool_delete_anchor}" "${pool_delete_anchor}\n        pTask->m_DeleteMethod = &lagiDeleteFieldParticlePayloads;" source_text "${source_text}")
  # Original A5 0608045E..6A frees each completed particle's task-owned
  # payload. Dropping only the pointer leaks until field teardown and makes
  # allocateHeapForTask traverse an ever-growing owner list.
  set(pool_payload_old [=[                    pEntry->m20_heapData = nullptr;]=])
  set(pool_payload_new [=[                    lagiReleaseFieldParticlePayload(pEntry);
                    freeHeapForTask(pThis, pEntry->m20_heapData);
                    pEntry->m20_heapData = nullptr;]=])
  string(FIND "${source_text}" "${pool_payload_old}" pool_payload_found)
  if(pool_payload_found LESS 0)
   message(FATAL_ERROR "Native field particle payload retirement boundary changed")
  endif()
  string(REPLACE "${pool_payload_old}" "${pool_payload_new}" source_text "${source_text}")
  set(pool_billboard_old [=[static void particleDrawBillboard(sParticleSlot* pEntry)
{
    drawProjectedParticle(&pEntry->m2C_animQuad, &pEntry->m0_position);
}]=])
  set(pool_billboard_new [=[int lagiDrawPoolParticle(sAnimatedQuad*, sVec3_FP*, fixedPoint, fixedPoint);
static void particleDrawBillboard(sParticleSlot* pEntry)
{
    lagiDrawPoolParticle(&pEntry->m2C_animQuad, &pEntry->m0_position,
        pEntry->m18_velocityScaleX, pEntry->m1C_velocityScaleY);
}]=])
  string(FIND "${source_text}" "${pool_billboard_old}" pool_billboard_found)
  if(pool_billboard_found LESS 0)
   message(FATAL_ERROR "Native field pool billboard draw boundary changed")
  endif()
  string(REPLACE "${pool_billboard_old}" "${pool_billboard_new}" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a3/a3_dynamic_mine_cart.cpp")
  # Restore the complete shot-cart state machine, not a crash guard or
  # a switch to the unrelated looping-cart waypoint update.
  string(FIND "${source_text}" "    static void Update2(s_A3_0_Obj3* pThis)" cart_update_begin)
  string(FIND "${source_text}" "    s_memoryAreaOutput m0;" cart_update_end)
  if(cart_update_begin LESS 0 OR cart_update_end LESS cart_update_begin)
   message(FATAL_ERROR "Native shootable cart update boundary changed")
  endif()
  math(EXPR cart_update_length "${cart_update_end}-${cart_update_begin}")
  string(SUBSTRING "${source_text}" ${cart_update_begin} ${cart_update_length} cart_update_stub)
  string(REPLACE "${cart_update_stub}" "#include \"lagi_a3_shootable_cart_update.inc\"\n\n" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a3/a3_waterfall.cpp")
  # Native task offsets are not C++ work-area offsets. Infer each concrete
  # waterfall type at its call site, retaining the original emission logic.
  foreach(helper waterfallSpawnRisingMist waterfallSpawnSplashMist waterfallSpawnRisingMistVariant waterfallSpawnDroplet waterfallLargeSpawnFalling waterfallLargeSpawnSplash)
   set(helper_anchor "static void ${helper}(s_workArea* pThis")
   string(FIND "${source_text}" "${helper_anchor}" helper_found)
   if(helper_found LESS 0)
    message(FATAL_ERROR "Native waterfall helper boundary changed: ${helper}")
   endif()
   string(REPLACE "${helper_anchor}" "template<class T>\nstatic void ${helper}(T* pThis" source_text "${source_text}")
  endforeach()
  string(REPLACE "*(s_DataTable2Sub0**)((u8*)pThis + 8)" "pThis->m8" source_text "${source_text}")
  string(REPLACE "*((u8*)pThis + 0xC)" "pThis->mC_frameCounter" source_text "${source_text}")
  set(small_emit_old "        waterfallSpawnRisingMistVariant(pThis);\n        waterfallSpawnDroplet(pThis);")
  set(large_emit_old [=[        if ((pThis->m10_frameCounter & 7) == 0)
        {
            waterfallLargeSpawnFalling(pThis);
        }

        u32 rnd = randomNumber();
        if ((rnd & 3) == 0)
        {
            waterfallLargeSpawnSplash(pThis, 0x40000);
        }]=])
  foreach(emission_anchor small_emit_old large_emit_old)
   string(FIND "${source_text}" "${${emission_anchor}}" emission_found)
   if(emission_found LESS 0)
    message(FATAL_ERROR "Native waterfall emission boundary changed: ${emission_anchor}")
   endif()
  endforeach()
  string(REPLACE "${small_emit_old}" "        lagiWaterfallSmallVariantEmit(pThis);" source_text "${source_text}")
  string(REPLACE "${large_emit_old}" "        lagiWaterfallLargeEmit(pThis, alternate);" source_text "${source_text}")
  string(REPLACE "static const s16 waterfallModelOffsets0[]" "#include \"lagi_waterfall_emission.inc\"\nstatic const s16 waterfallModelOffsets0[]" source_text "${source_text}")
  set(large_update_old "    static void Update(s_A3_WaterfallLarge* pThis)\n    {")
  string(FIND "${source_text}" "${large_update_old}" large_update_found)
  if(large_update_found LESS 0)
   message(FATAL_ERROR "Native large waterfall update boundary changed")
  endif()
  string(REPLACE "${large_update_old}"
   "    static void Update(s_A3_WaterfallLarge* pThis) { UpdateNative(pThis, false); }\n    static void UpdateType2(s_A3_WaterfallLarge* pThis) { UpdateNative(pThis, true); }\n    static void UpdateNative(s_A3_WaterfallLarge* pThis, bool alternate)\n    {"
   source_text "${source_text}")
  string(REPLACE "        pTask->mC_modelOffsets = waterfallModelOffsets2;"
   "        pTask->mC_modelOffsets = waterfallModelOffsets2;\n        pTask->m_UpdateMethod = &s_A3_WaterfallLarge::UpdateType2;"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A3/BTL_A3_urchinEffects.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set(position_old "(sVec3_FP*)((u8*)pParent + 8)")
   string(FIND "${source_text}" "${position_old}" position_found)
   if(position_found LESS 0)
    message(FATAL_ERROR "A3 effect parent position boundary changed")
   endif()
   string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
    "#include \"lagi/lagi_azel_upstream_prelude.h\"\nsVec3_FP* lagiUrchinEffectPosition(struct s_workAreaCopy*);"
    source_text "${source_text}")
   string(REPLACE "${position_old}" "lagiUrchinEffectPosition(pParent)" source_text "${source_text}")
  endif()
 elseif(relative_path STREQUAL "battle/BTL_A3/urchin.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   # Native 060773F6..060774CC uses two authored fixed-point strengths.
   # The randomized impulse is angular velocity (+50), not position (+14).
   foreach(axis RANGE 0 2)
    set(recoil_old "pThis->m2C_positionDelta[${axis}] += MTH_Mul(fixedPoint(pThis->mCC->m18_knockbackStrength * 0x10000), (*knockbackDir)[${axis}]);")
    string(FIND "${source_text}" "${recoil_old}" recoil_found)
    if(recoil_found LESS 0)
     message(FATAL_ERROR "A3 translation recoil boundary changed")
    endif()
    string(REPLACE "${recoil_old}" "pThis->m2C_positionDelta[${axis}] += MTH_Mul(pThis->mCC->m30_hitTranslation, (*knockbackDir)[${axis}]);" source_text "${source_text}")
    set(recoil_old "pThis->m14_positionCurrent[${axis}] += MTH_Mul(fixedPoint(pThis->mCC->m18_knockbackStrength * 0x10000 + 0x10000), fixedPoint(randomNumber() & 0xFFFF));")
    string(FIND "${source_text}" "${recoil_old}" recoil_found)
    if(recoil_found LESS 0)
     message(FATAL_ERROR "A3 rotation recoil boundary changed")
    endif()
    string(REPLACE "${recoil_old}" "pThis->m50_rotationDelta[${axis}] += MTH_Mul(pThis->mCC->m34_hitRotation, fixedPoint(randomNumber() & 0xFFFF));" source_text "${source_text}")
   endforeach()
   string(APPEND source_text "\n#include \"battle/particleEffect.h\"\n#include \"battle/battleGenericData.h\"\n#include \"lagi_battle_urchin_ambient.inc\"\n#include \"lagi_battle_projectile_descriptor.inc\"\n#include \"lagi_battle_urchin_projectiles.inc\"\n")
  endif()
  foreach(enemy_anchor "pThis->mCC->m28[4] == 4" "s8 deathMode = pThis->mCC->m28[0];" "pThis->mCC->m28[1] != -1" "pThis->mCC->m28[2] != -1")
   string(FIND "${source_text}" "${enemy_anchor}" enemy_anchor_found)
   if(enemy_anchor_found LESS 0)
    message(FATAL_ERROR "Native A3 enemy parameter consumer changed: ${enemy_anchor}")
   endif()
  endforeach()
  string(REPLACE "pThis->mCC->m28[4] == 4" "pThis->mCC->m2C_deathMode == 4" source_text "${source_text}")
  string(REPLACE "s8 deathMode = pThis->mCC->m28[0];" "u8 deathMode = pThis->mCC->m2C_deathMode;" source_text "${source_text}")
  string(REPLACE "pThis->mCC->m28[1] != -1" "pThis->mCC->m2D_hitSound != 0xFF" source_text "${source_text}")
  string(REPLACE "playSystemSoundEffect(pThis->mCC->m28[1]);" "playSystemSoundEffect(pThis->mCC->m2D_hitSound);" source_text "${source_text}")
  string(REPLACE "pThis->mCC->m28[2] != -1" "pThis->mCC->m2E_deathSound != 0xFF" source_text "${source_text}")
  string(REPLACE "playSystemSoundEffect(pThis->mCC->m28[2]);" "playSystemSoundEffect(pThis->mCC->m2E_deathSound);" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldBeamSpark.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_beam_spark_draw.inc")
  set(spark_alt_draw_anchor "// 0606a400 (A7) / 0606be34 (A3) - alternate update installed when mC == 0 && m10 == 0\n// Not a real function - Ghidra misidentifies boundaries here (dead code / inline fragment)\nvoid beamSpark_UpdateAlt(sBeamSpark* pThis)\n{\n}")
  set(spark_draw_anchor "// 06069f58 (A7) / 0606b98c (A3) - draw\nvoid beamSpark_Draw(sBeamSpark* pThis)\n{\n    Unimplemented();\n}")
  foreach(spark_boundary IN ITEMS spark_alt_draw_anchor spark_draw_anchor)
   string(FIND "${source_text}" "${${spark_boundary}}" spark_draw_found)
   if(spark_draw_found LESS 0)
    message(FATAL_ERROR "Native spark draw boundary changed: ${spark_boundary}")
   endif()
  endforeach()
  string(REPLACE "${spark_alt_draw_anchor}" "#include \"lagi_field_beam_spark_draw.inc\"" source_text "${source_text}")
  string(REPLACE "${spark_draw_anchor}" "" source_text "${source_text}")
  set(spark_callback_anchor "pThis->m_UpdateMethod = &beamSpark_UpdateAlt;")
  string(FIND "${source_text}" "${spark_callback_anchor}" spark_callback_found)
  if(spark_callback_found LESS 0)
   message(FATAL_ERROR "Native beam spark callback boundary changed")
  endif()
  # Original A7 06069F0C..10 replaces task+0C (draw), not task+08
  # (update). The alternate name is upstream's historical misidentification.
  string(REPLACE "${spark_callback_anchor}"
   "pThis->m_DrawMethod = &beamSpark_UpdateAlt; // Native unrotated DRAW callback; update/lifetime remains active."
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldSpline.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_spline_coefficients.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_field_spline_coefficients.inc" spline_coefficients)
  string(FIND "${source_text}" "static void fieldSpline_precompute(" spline_start)
  string(FIND "${source_text}" "// 060772a8" spline_end)
  if(spline_start LESS 0 OR spline_end LESS spline_start)
   message(FATAL_ERROR "Native field spline coefficient boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${spline_start} spline_prefix)
  string(SUBSTRING "${source_text}" ${spline_end} -1 spline_suffix)
  set(source_text "${spline_prefix}${spline_coefficients}\n${spline_suffix}")
 elseif(relative_path STREQUAL "battle/battleOverlay_C.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  if(LAGI_NATIVE_QUADRANT_TRACE)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_battle_quadrant_audit.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_battle_quadrant_audit.cmake")
  endif()
  # Native 0605C8AE..0605C8DC: screen bounds are left/top/right/bottom,
  # so projected Y is <= top and >= bottom, not the reverse interval.
  set(target_viewport_anchor "(screenResolution[1] <= projY) &&\n                    (projY <= screenResolution[3])")
  string(FIND "${source_text}" "${target_viewport_anchor}" target_viewport_found)
  if(target_viewport_found LESS 0)
   message(FATAL_ERROR "Native gun-target debug viewport boundary changed")
  endif()
  string(REPLACE "${target_viewport_anchor}"
   "(projY <= screenResolution[1]) &&\n                    (screenResolution[3] <= projY)"
   source_text "${source_text}")
  string(REPLACE "s16 screenResolution[4];  // [left, bottom, right, top]"
   "s16 screenResolution[4];  // Native [left, top, right, bottom]"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleTargetable.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(indicator_bucket_anchor "m20_pCurrentVdp1Packet->m4_bucketTypes = 0;")
  string(REGEX MATCHALL "m20_pCurrentVdp1Packet->m4_bucketTypes = 0" indicator_bucket_sites "${source_text}")
  list(LENGTH indicator_bucket_sites indicator_bucket_count)
  if(NOT indicator_bucket_count EQUAL 9)
   message(FATAL_ERROR "Native target indicator packet boundaries changed")
  endif()
  string(PREPEND source_text "#include \"lagi/native_indicator_sort_key.h\"\n")
  string(REPLACE "${indicator_bucket_anchor}"
   "m20_pCurrentVdp1Packet->m4_bucketTypes = lagi::nativeIndicatorSortKey(static_cast<u32>(graphicEngineStatus.m405C.m38_oneOverFarClip.asS32()));"
   source_text "${source_text}")
  # Marker display must obey both selected-target ownership and the
  # authored quadrant eligibility (native high-nibble mask and m5A index).
  # Never change target registration, damage, or gun/laser eligibility here.
  set(source_text "#include \"lagi/native_weak_marker_visibility.h\"\n${source_text}")
# Restore the original ordinary WEAK marker gate (BTL_A3 06068D3C).
set(weak_update_start "void sBaldorSubTask0_update(sBaldorSubTask* pThis)\n{")
set(weak_update_end "void sBaldorSubTask1_draw(sBaldorSubTask* pThis)\n{")
string(FIND "${source_text}" "${weak_update_start}" weak_update_begin)
string(FIND "${source_text}" "${weak_update_end}" weak_update_finish)
if(weak_update_begin LESS 0 OR weak_update_finish LESS_EQUAL weak_update_begin)
 message(FATAL_ERROR "Native WEAK update boundaries changed")
endif()
string(SUBSTRING "${source_text}" 0 ${weak_update_begin} weak_prefix)
string(SUBSTRING "${source_text}" ${weak_update_finish} -1 weak_suffix)
set(weak_update_body [=[void sBaldorSubTask0_update(sBaldorSubTask* pThis)
{
    auto* target = pThis->m84_pTargetable;
    if (!target) {
        pThis->m_DrawMethod = nullptr;
        pThis->getTask()->markFinished();
        return;
    }
    if (target->m50_flags & 0x40000u) {
        target->m50_flags &= ~(0x20000u | 0x10000u);
        pThis->getTask()->markFinished();
        return;
    }
    if (target->m5A > 0 && !(target->m50_flags & 0x100000u)) {
        if (target->m50_flags & 0x20000u) {
            playSystemSoundEffect(10);
            pThis->mAF = 0;
            pThis->mA4 = 0x10;
            pThis->m_UpdateMethod = sBaldorSubTask0_update1;
            pThis->m_DrawMethod = sBaldorSubTask0_draw1;
            return;
        }
        auto* engine = gBattleManager->m10_battleOverlay->m4_battleEngine;
        if ((battleEngine_isInputAllowed() || engine->m38C_battleMode == m0_shootEnemyWithGun ||
             engine->m38C_battleMode == m6_dragonMoving || engine->m38C_battleMode == mB_enemyMovingDragon ||
             engine->m38C_battleMode == mC_commandMenuOpen) && engine->m188_flags.m8000 &&
            engine->m3A4_prelockMode[0] != 0 && static_cast<u8>(target->m60) > 10) {
            pThis->m_DrawMethod = sBaldorSubTask0_draw;
            if (++pThis->mA4 >= 9) pThis->mA4 = 0;
            return;
        }
    }
    pThis->m_DrawMethod = nullptr;
}

]=])
set(source_text "${weak_prefix}${weak_update_body}${weak_suffix}")
# Draw can occur after the target's damage weight changes. Keep the
# selected normal reticule distinct from ordinary WEAK packets.
set(weak_weight_anchor "void sBaldorSubTask0_draw(sBaldorSubTask* pThis)\n{")
string(FIND "${source_text}" "${weak_weight_anchor}" weak_weight_pos)
if(weak_weight_pos LESS 0)
 message(FATAL_ERROR "Native WEAK damage-weight draw boundary changed")
endif()
string(REPLACE "${weak_weight_anchor}"
 "${weak_weight_anchor}\n    if (!pThis->m84_pTargetable) return;\n    if (!(pThis->m84_pTargetable->m50_flags & 0x20000u)) {\n        auto* engine = gBattleManager->m10_battleOverlay->m4_battleEngine;\n        if (!engine->m188_flags.m8000 || engine->m3A4_prelockMode[0] == 0 || static_cast<u8>(pThis->m84_pTargetable->m60) <= 10) return;\n    }"
 source_text "${source_text}")
  set(weak_draw "void sBaldorSubTask1_draw(sBaldorSubTask* pThis)\n{")
  string(FIND "${source_text}" "${weak_draw}" weak_pos)
  if(weak_pos LESS 0)
   message(FATAL_ERROR "Selected target marker draw boundary changed")
  endif()
  string(REPLACE "${weak_draw}"
   "${weak_draw}\n    if (!pThis->m84_pTargetable || !lagi::nativeWeakMarkerVisible(pThis->m84_pTargetable->m50_flags, pThis->m84_pTargetable->m5A, static_cast<unsigned>(gBattleManager->m10_battleOverlay->m4_battleEngine->m22C_dragonCurrentQuadrant))) { pThis->m_DrawMethod = nullptr; return; }"
   source_text "${source_text}")
  # Ordinary WEAK sprites are emitted by subtask0, while selected
  # target markers are subtask1. Guard both draw paths on the native
  # current-quadrant eligible index, even if update/draw order changes.
  foreach(weak_cursor IN ITEMS sBaldorSubTask0_draw sBaldorSubTask0_draw1)
   set(weak_cursor_anchor "void ${weak_cursor}(sBaldorSubTask* pThis)\n{")
   string(FIND "${source_text}" "${weak_cursor_anchor}" weak_cursor_found)
   if(weak_cursor_found LESS 0)
    message(FATAL_ERROR "Native WEAK sprite draw boundary changed: ${weak_cursor}")
   endif()
   string(REPLACE "${weak_cursor_anchor}"
    "${weak_cursor_anchor}\n    if (!pThis->m84_pTargetable || !lagi::nativeTargetQuadrantEligible(pThis->m84_pTargetable->m50_flags, pThis->m84_pTargetable->m5A, static_cast<unsigned>(gBattleManager->m10_battleOverlay->m4_battleEngine->m22C_dragonCurrentQuadrant))) { pThis->m_DrawMethod = nullptr; return; }"
    source_text "${source_text}")
  endforeach()
  # Draw may still run after Update marks a task finished, or while updates
  # are paused. Honor the native target retirement bit at packet emission too.
  foreach(cursor_draw IN ITEMS sBaldorSubTask0_draw sBaldorSubTask0_draw1 sBaldorSubTask1_draw)
   set(cursor_anchor "void ${cursor_draw}(sBaldorSubTask* pThis)\n{")
   string(FIND "${source_text}" "${cursor_anchor}" cursor_found)
   if(cursor_found LESS 0)
    message(FATAL_ERROR "Native target cursor draw boundary changed: ${cursor_draw}")
   endif()
   string(REPLACE "${cursor_anchor}"
    "${cursor_anchor}\n    if (!pThis->m84_pTargetable || (pThis->m84_pTargetable->m50_flags & 0x40000u)) return; // LAGI_RETIRED_TARGET_DRAW"
    source_text "${source_text}")
  endforeach()
 elseif(relative_path STREQUAL "battle/BTL_A3_2/Arachnoth.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(death_cursor_anchor "void arachnoth_enterDeathState(sArachnothFormation* pThis)\n{")
  string(FIND "${source_text}" "${death_cursor_anchor}" death_cursor_found)
  if(death_cursor_found LESS 0)
   message(FATAL_ERROR "Native boss death-state boundary changed")
  endif()
  string(REPLACE "${death_cursor_anchor}"
   "static void arachnoth_disableAllTargetables(sArachnothFormation*);\n${death_cursor_anchor}\n    arachnoth_disableAllTargetables(pThis); // Retire all form cursors when death starts, not after speech."
   source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_subtitle.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_subtitle.inc" battle_subtitle_service)
  set(subtitle_anchor "static void arachnoth_updateState9(sArachnothFormation* pThis)\n{")
  set(subtitle_call "        arachnoth_showBattleText(textIndex, (s16)duration);")
  foreach(anchor IN ITEMS "${subtitle_anchor}" "${subtitle_call}")
   string(FIND "${source_text}" "${anchor}" subtitle_found)
   if(subtitle_found LESS 0)
    message(FATAL_ERROR "Native post-boss subtitle boundary changed")
   endif()
  endforeach()
  string(REPLACE "${subtitle_anchor}" "${battle_subtitle_service}\n${subtitle_anchor}" source_text "${source_text}")
  string(REPLACE "${subtitle_call}" "        lagiCreateBattleSubtitle(pThis,textIndex,static_cast<s16>(duration));" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_death_bile.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_death_bile.inc" death_bile_service)
  set(death_bile_anchor "// 0605a418\nvoid createArachnothDigestiveEffect")
  string(FIND "${source_text}" "${death_bile_anchor}" death_bile_found)
  if(death_bile_found LESS 0)
   message(FATAL_ERROR "Native bile factory boundary changed")
  endif()
  string(REPLACE "${death_bile_anchor}" "${death_bile_service}\n${death_bile_anchor}" source_text "${source_text}")
  set(death_bile_old "Unimplemented(); // FUN_0605a4ec - death bile projectile")
  string(FIND "${source_text}" "${death_bile_old}" death_bile_found)
  if(death_bile_found LESS 0)
   message(FATAL_ERROR "Native death bile caller changed")
  endif()
  string(REPLACE "${death_bile_old}" "lagiCreateArachnothBile(pThis, &pThis->m2E4, 0x1000, 1);" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_impact.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_impact.inc" impact_service)
  set(impact_begin "    // Create impact model at position with animation")
  set(impact_end "void arachnoth_createSmokeParticle(")
  string(FIND "${source_text}" "${impact_begin}" impact_start)
  string(FIND "${source_text}" "${impact_end}" impact_stop)
  if(impact_start LESS 0 OR impact_stop LESS impact_start)
   message(FATAL_ERROR "Native Arachnoth impact model boundary changed")
  endif()
  math(EXPR impact_length "${impact_stop}-${impact_start}")
  string(SUBSTRING "${source_text}" ${impact_start} ${impact_length} impact_old)
  string(REPLACE "${impact_old}"
   "    lagiCreateBattleImpactModel(dramAllocatorEnd[8].mC_fileBundle, 0x18, 0x1CC, 0x210, position, rotation);\n}\n\n"
   source_text "${source_text}")
  string(REPLACE "// 0605a1d0\nvoid arachnoth_createChargeImpact" "${impact_service}\n// 0605a1d0\nvoid arachnoth_createChargeImpact" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_particle_frames.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_particle_frames.inc" particle_frames_service)
  set(particle_frames_old "    static std::vector<sVdp1Quad> cachedQuads;\n    cachedQuads = initVdp1Quad(spriteDataEA);")
  string(FIND "${source_text}" "${particle_frames_old}" particle_frames_found)
  if(particle_frames_found LESS 0)
   message(FATAL_ERROR "Native charge particle animation boundary changed")
  endif()
  string(REPLACE "${particle_frames_old}" "    const auto& cachedQuads = lagiBattleParticleFrames(spriteDataEA);" source_text "${source_text}")
  string(REPLACE "void arachnoth_createSmokeParticle(npcFileDeleter*" "${particle_frames_service}\nvoid arachnoth_createSmokeParticle(npcFileDeleter*" source_text "${source_text}")
  # The reconstruction lost the sign of both arena anchors. Keep pointer
  # lifetime stable, but decode coordinates from the original overlay data.
  foreach(charge_anchor IN ITEMS "0x1D2000|0x060A909C" "0x230000|0x060A9090")
   string(REPLACE "|" ";" charge_parts "${charge_anchor}")
   list(GET charge_parts 0 charge_z)
   list(GET charge_parts 1 charge_ea)
   set(charge_old "static sVec3_FP tempVec(0x201000, 0x13000, ${charge_z});")
   string(FIND "${source_text}" "${charge_old}" charge_found)
   if(charge_found LESS 0)
    message(FATAL_ERROR "Native Charge arena-anchor boundary changed: ${charge_z}")
   endif()
   string(REPLACE "${charge_old}"
    "static sVec3_FP tempVec;\n                tempVec = readSaturnVec3(g_BTL_A3_2->getSaturnPtr(${charge_ea})); // LAGI_CHARGE_NATIVE_ANCHOR"
    source_text "${source_text}")
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_devour.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_devour.inc" devour_service)
  # Native 06057E48..74 branches to the epilogue, not the common timer
  # increment. A break cancels the countdown and permanently stalls Devour.
  set(devour_wait_old [=[        // Wait for delay, then switch to eat-dragon model
        if (--pThis->m2C4_currentAttackDelay < 1)
        {
            arachnoth_setEatDragonAnim(pThis, -1);
            playSystemSoundEffect(0x6F);
            pThis->m2C4_currentAttackDelay = 0;
            pThis->m2C0_currentAttackState++;
        }
        break;]=])
  string(REPLACE "        break;" "        return; // Native countdown skips the common increment." devour_wait_new "${devour_wait_old}")
  set(devour_approach_old [=[        MTH_Mul(gBattleManager->m10_battleOverlay->m18_dragon->m8_position[0] - pThis->m308_eatDragonPosition[0], 0x28F);
        return; // early return - skip m2C4 increment]=])
  set(devour_closeup_old [=[            pThis->m2CC = gBattleManager->m10_battleOverlay->m18_dragon->m8_position;
            pThis->m2CC[1] += 0xA000;
            pThis->m2CC[0] += MTH_Mul(0x4000, getSin((pThis->m278_targetedQuadrant << 0x1A) >> 16));
            return;]=])
  set(devour_definition "static void arachnoth_eatDragonAttack_update(sArachnothFormation* pThis)\n{")
  foreach(devour_anchor devour_wait_old devour_approach_old devour_closeup_old devour_definition)
   string(FIND "${source_text}" "${${devour_anchor}}" devour_found)
   if(devour_found LESS 0)
    message(FATAL_ERROR "Native Devour boundary changed: ${devour_anchor}")
   endif()
  endforeach()
  string(REPLACE "${devour_definition}" "${devour_service}\n${devour_definition}" source_text "${source_text}")
  string(REPLACE "${devour_wait_old}" "${devour_wait_new}" source_text "${source_text}")
  string(REPLACE "${devour_approach_old}" "        lagiArachnothDevourApproach(pThis);\n        break;" source_text "${source_text}")
  string(REPLACE "${devour_closeup_old}" "            lagiArachnothDevourCloseup(pThis);" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_drool.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_arachnoth_drool.inc" drool_draw_service)
  set(drool_draw_old [=[static void smokePuff_draw(sSmokePuffTask* pThis)
{
    pushCurrentMatrix();
    translateCurrentMatrix(pThis->m28_position);
    rotateCurrentMatrixYXZ(*pThis->mC_rotationPtr);
    // Draw using the model's draw function - but we don't have a model
    // The smoke puff is a visual-only effect; skip for now
    popMatrix();
}]=])
  string(FIND "${source_text}" "${drool_draw_old}" drool_draw_found)
  if(drool_draw_found LESS 0)
   message(FATAL_ERROR "Native Arachnoth strand draw boundary changed")
  endif()
  string(REPLACE "${drool_draw_old}" "${drool_draw_service}" source_text "${source_text}")
  set(drool_offset_old [=[            sVec3_FP temp;
            temp[0] = MTH_Mul(fixedPoint(randomNumber()).toInteger(), 0x6000) - 0x3000;
            temp[1] = MTH_Mul(fixedPoint(randomNumber()).toInteger(), 0x2000) - 0x1000;
            temp[2] = MTH_Mul(fixedPoint(randomNumber()).toInteger(), 0x3000) + 0x2000;]=])
  string(FIND "${source_text}" "${drool_offset_old}" drool_offset_found)
  if(drool_offset_found LESS 0)
   message(FATAL_ERROR "Native idle drool offset boundary changed")
  endif()
  string(REPLACE "${drool_offset_old}" "            sVec3_FP temp = lagiArachnothDroolOffset();" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_two_pose_morph.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_two_pose_morph.inc" arachnoth_morph_service)
  string(REPLACE "void arachnothFormation_update(sArachnothFormation* pThis)"
   "${arachnoth_morph_service}\nvoid arachnothFormation_update(sArachnothFormation* pThis)" source_text "${source_text}")
  set(arachnoth_morph_old "    // TODO: arachnothFormation_updateSub8 - applies m288[2] jaw rotation to sub-model bones")
  string(FIND "${source_text}" "${arachnoth_morph_old}" arachnoth_morph_found)
  if(arachnoth_morph_found LESS 0)
   message(FATAL_ERROR "Native Arachnoth two-pose morph boundary changed")
  endif()
  string(REPLACE "${arachnoth_morph_old}"
   "    lagiNativeTwoPoseMorph(pThis->m98_poisonDart.m0, &pThis->m98_poisonDart.m8_model, g_BTL_A3_2->getSaturnPtr(0x060A9538), g_BTL_A3_2->getSaturnPtr(0x060A9540), pThis->m288[2]);"
   source_text "${source_text}")
  set(drool_owner_anchor "    pTask->m8_positionPtr = position;")
  string(FIND "${source_text}" "${drool_owner_anchor}" drool_owner_found)
  if(drool_owner_found LESS 0)
   message(FATAL_ERROR "Native Arachnoth strand allocation boundary changed")
  endif()
  string(REPLACE "${drool_owner_anchor}"
   "    lagiInitArachnothStrandAllocation(pTask); // 0605A774..780\n${drool_owner_anchor}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleTrail.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_trail_draw.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_trail_draw.inc" trail_draw_service)
  string(FIND "${source_text}" "// 060a0eaa" trail_draw_start)
  if(trail_draw_start LESS 0)
   message(FATAL_ERROR "Native battle trail draw boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${trail_draw_start} source_text)
  string(APPEND source_text "${trail_draw_service}\n")
 elseif(relative_path STREQUAL "battle/battleResultScreen.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"items.h\"" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_rewards.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_rewards.inc" reward_service)
  set(reward_stub "void battleResultScreen_printItemReceived(eBattleRating)\n{\n    Unimplemented();\n}")
  string(FIND "${source_text}" "${reward_stub}" reward_found)
  if(reward_found LESS 0)
   message(FATAL_ERROR "Native battle item reward boundary changed")
  endif()
  string(REPLACE "${reward_stub}" "${reward_service}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_rating.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_records.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_rating.inc" rating_service)
  set(rating_stub "eBattleRating battleResultScreen_computeBattleRating(sBattleResultScreen* pThis)\n{\n    Unimplemented();\n    return eBattleRating::m4_excellent;\n}")
  string(FIND "${source_text}" "${rating_stub}" rating_stub_found)
  if(rating_stub_found LESS 0)
   message(FATAL_ERROR "Native battle rating stub changed")
  endif()
  string(REPLACE "${rating_stub}" "${rating_service}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_growth.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_growth.inc" growth_service)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_result_clear.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_result_clear.inc" result_clear_service)
  string(APPEND growth_service "\n${result_clear_service}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_berserk_rewards.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_berserk_rewards.inc" berserk_reward_service)
  string(APPEND growth_service "\n${berserk_reward_service}")
  string(REPLACE "    s16 m4;\n    s8 m72;" "    s16 m4;\n    std::array<u16,6> m6_gains;\n    u8 m73_oldLevel;\n    std::array<u8,5> m75_oldGrowthLevels;\n    std::array<std::array<s16,8>,6> m12_learnedBerserks;\n    std::array<u8,6> m7A_learnedCounts;\n    s8 m72;" source_text "${source_text}")
  foreach(growth_stub IN ITEMS "void battleResultScreen_updateSub5(int XPReceived)\n{\n    Unimplemented();\n}" "void battleResultScreen_checkLevelUp(sBattleResultScreen* pThis)\n{\n    Unimplemented();\n}")
   string(FIND "${source_text}" "${growth_stub}" growth_stub_found)
   if(growth_stub_found LESS 0)
    message(FATAL_ERROR "Native battle growth stub changed")
   endif()
   string(REPLACE "${growth_stub}" "" source_text "${source_text}")
  endforeach()
  string(REPLACE "void battleResultScreen_printItemReceived" "#include \"commonOverlay.h\"\n${growth_service}\nvoid battleResultScreen_printItemReceived" source_text "${source_text}")
  string(REPLACE "                Unimplemented(); // level-up display: applies HP/BP stat increases, shows level-up text"
   "                lagiApplyBattleGrowth(pThis);\n                lagiUnlockBattleBerserks(pThis);\n                pThis->m72 = 3;\n                pThis->m4 = 0x5A;" source_text "${source_text}")
  set(growth_states [=[    case 3:
        if ((graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown & 6) || --pThis->m4 < 0) {
            lagiBattleResultBeginLevelPage();
            pThis->m72=4; pThis->m4=9;
        }
        break;
    case 4:
        if (--pThis->m4 < 0) {
            playSystemSoundEffect(0x1B);
            for (unsigned i=0;i<5;++i)
                battleResultScreenProgressiveText_printString(g_BTL_GenericData->getSaturnPtr(0x060ABA20+i*16));
            const s32 values[5]={mainGameState.gameStats.m0_level+1,pThis->m6_gains[0],pThis->m6_gains[1],
                pThis->m6_gains[2]+pThis->m6_gains[4],pThis->m6_gains[3]+pThis->m6_gains[5]};
            for (unsigned i=0;i<5;++i) {
                const auto config=g_BTL_GenericData->getSaturnPtr(0x060ABBC0+i*16);
                std::array<s32,4> data;
                for(unsigned j=0;j<4;++j)data[j]=readSaturnS32(config+j*4);
                battleResultScreenProgressiveText_printNumber(data,values[i]);
            }
            lagiPrintLearnedBattleBerserks(pThis);
            pThis->m72=5;pThis->m4=15;
        }
        break;
    case 5:
        if (--pThis->m4 < 0) {pThis->m72=6;pThis->m4=0x5A;}
        break;
]=])
  string(REPLACE "    case 6:" "${growth_states}    case 6:" source_text "${source_text}")
  # Requested result presentation: retain normal lighting until the result
  # is dismissed. BattleEnd already owns the actual exit fade to black.
  set(result_dim_begin "        fadePalette(&g_fadeControls.m0_fade0, 0xC210, 0xa94a, 0x1E);")
  set(result_dim_end "        pThis->m80_battleRating = battleResultScreen_computeBattleRating(pThis);")
  string(FIND "${source_text}" "${result_dim_begin}" result_dim_start)
  string(FIND "${source_text}" "${result_dim_end}" result_dim_stop)
  if(result_dim_start LESS 0 OR result_dim_stop LESS result_dim_start)
   message(FATAL_ERROR "Battle result dimming boundary changed")
  endif()
  math(EXPR result_dim_length "${result_dim_stop}-${result_dim_start}")
  string(SUBSTRING "${source_text}" ${result_dim_start} ${result_dim_length} result_dim_old)
  string(REPLACE "${result_dim_old}"
   "        // LAGI_RESULT_HOLD_LIGHTING: exit fading belongs to BattleEnd.\n\n"
   source_text "${source_text}")
  # Input and timeout can coincide: never create two exit tasks or skip
  # phase 7. Both paths intentionally converge on the existing exit owner.
  set(result_exit_old [=[        if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown & 6)
        {
            battleResultScreen_updateSub17(pThis);
            pThis->m72++;
        }
        if (--pThis->m4 < 0)]=])
  set(result_exit_new [=[        const bool dismiss = (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown & 6) != 0;
        if (dismiss || --pThis->m4 < 0)]=])
  string(FIND "${source_text}" "${result_exit_old}" result_exit_found)
  if(result_exit_found LESS 0)
   message(FATAL_ERROR "Battle result dismissal boundary changed")
  endif()
  string(REPLACE "${result_exit_old}" "${result_exit_new}" source_text "${source_text}")
  # Keep declarations scoped to phase 6 rather than crossing case labels.
  string(REPLACE "    case 6:\n        const bool dismiss" "    case 6: {\n        const bool dismiss" source_text "${source_text}")
  string(REPLACE "        break;\n    case 7:" "        break;\n    }\n    case 7:" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_boss_result_dispatch.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_boss_result_dispatch.cmake")
  lagi_adapt_boss_result_dispatch("${source_text}" source_text)
 elseif(relative_path STREQUAL "battle/battleHud.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # BTL_A3 060726B6..CA / 0607271E..26: native position is
  # -(-163 - 16 - part1Y + 112), hence 67 + part1Y, not 67 - part1Y.
  set(status_y_old "vdp1WriteEA.mE_CMDYA = -((s16)pThis->m18_part1Y - 0x43);")
  string(FIND "${source_text}" "${status_y_old}" status_y_found)
  if(status_y_found LESS 0)
   message(FATAL_ERROR "Native battle status text position boundary changed")
  endif()
  string(REPLACE "${status_y_old}"
   "vdp1WriteEA.mE_CMDYA = static_cast<s16>(pThis->m18_part1Y + 0x43); // Native HUD slide direction"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleResultScreenProgressiveText.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # BTL_A3 0606E858: MOV.L @(8,R13),R0, then AND #15.
  # The descriptor stores a big-endian long, not its most significant byte.
  set(result_palette_old "((readSaturnS8(config + 8)) & 0xF)")
  string(FIND "${source_text}" "${result_palette_old}" result_palette_found)
  if(result_palette_found LESS 0)
   message(FATAL_ERROR "Native result text palette boundary changed")
  endif()
  string(REPLACE "${result_palette_old}" "((readSaturnS32(config + 8)) & 0xF)" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/berserk_laser.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # 0609DA3E..56: both SRCA and COLR are relative to the owner's VRAM
  # allocation. Leaving COLR unrelocated samples an unrelated LUT.
  set(laser_palette_old "u16 charColor = readSaturnU16(config + 0x08);")
  string(FIND "${source_text}" "${laser_palette_old}" laser_palette_found)
  if(laser_palette_found LESS 0)
   message(FATAL_ERROR "Native Chain/Prism trail palette boundary changed")
  endif()
  string(REPLACE "${laser_palette_old}"
   "u16 charColor = pTrail->m14_vdp1Param + readSaturnU16(config + 0x08);"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_env.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # P1.3C.3B.3C.1: mark actual direct palette write, not palette reads.
  set(a5_dirty_palette_old [=[        u8* cram = getVdp2Cram(0xC00);
        for (int i = 0; i < 48; i++)
            WRITE_BE_U16(cram + i * 2, pThis->m0_palette[i]);]=])
  set(a5_dirty_palette_new [=[        u8* cram = getVdp2Cram(0xC00);
        for (int i = 0; i < 48; i++)
            WRITE_BE_U16(cram + i * 2, pThis->m0_palette[i]);
        lagi::vdp2_dirty::markDestination(cram, 48 * 2);]=])
  string(FIND "${source_text}" "${a5_dirty_palette_old}" a5_dirty_palette_position)
  if(a5_dirty_palette_position LESS 0)
   message(FATAL_ERROR "Garil battle direct palette writer changed")
  endif()
  string(REPLACE "${a5_dirty_palette_old}" "${a5_dirty_palette_new}" source_text "${source_text}")
  string(PREPEND source_text "#include \"lagi/vdp2_dirty_audit.h\"\n")
  set(a5_environment_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_battle_environment.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${a5_environment_path}")
  file(READ "${a5_environment_path}" a5_environment_source)
  string(APPEND source_text "
${a5_environment_source}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_data.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(a5_pludger_factory [=[    case 0x060585e8:
        Unimplemented(); // BTL_A5_createFormation_multi - 0x50 task with dual NPC allocations
        break;]=])
  string(FIND "${source_text}" "${a5_pludger_factory}" a5_pludger_factory_found)
  if(a5_pludger_factory_found LESS 0)
   message(FATAL_ERROR "Garil multi-Pludger factory dispatch boundary changed")
  endif()
  string(REPLACE "${a5_pludger_factory}" [=[    case 0x060585e8:
        if (!lagiCreateGarilMultiFormation(pParent, static_cast<s32>(arg0)))
            PDS_Log("[GarilMulti] formation initialization failed argument=%u\n", unsigned(arg0));
        break;]=] source_text "${source_text}")
  set(source_text "#include \"lagi/garil_multi_runtime.h\"\n${source_text}")
  # Original 06058DF8 dispatches only argument 0F. Leave all other
  # formation and environment entry points untouched.
  set(a5_pgoraias_factory [=[    case 0x06058df8:
        // 06058df8 - conditional: only fires when arg == 0xF (Pgoraias boss)
        if (arg0 == 0xF)
        {
            Unimplemented(); // BTL_A5_createPgoraias - 0x4C boss task with createSubTaskWithArg
        }
        break;]=])
  string(FIND "${source_text}" "${a5_pgoraias_factory}" a5_pgoraias_found)
  if(a5_pgoraias_found LESS 0)
   message(FATAL_ERROR "Garil Pgoraias factory dispatch boundary changed")
  endif()
  string(REPLACE "${a5_pgoraias_factory}" [=[    case 0x06058df8:
        if (arg0 == 0xF)
        {
            if (!lagiCreatePgoraiasFormation(pParent, static_cast<s32>(arg0)))
                PDS_Log("[GarilPgoraias] formation allocation failed argument=%u\n", unsigned(arg0));
        }
        break;]=] source_text "${source_text}")
  set(source_text "#include \"lagi/garil_pgoraias_actor.h\"\n${source_text}")
  set(a5_environment_dispatch [=[    case 0x0605a71a:
        Create_BTL_A5_env_grid(pParent);
        break;]=])
  string(FIND "${source_text}" "${a5_environment_dispatch}" a5_environment_found)
  if(a5_environment_found LESS 0)
   message(FATAL_ERROR "Garil battle environment dispatch boundary changed")
  endif()
  string(REPLACE "${a5_environment_dispatch}" [=[    case 0x0605a71a:
        Create_BTL_A5_env_grid(pParent);
        break;
    case 0x0605a724:
    case 0x0605a72e:
    case 0x0605a742:
    case 0x0605a74c:
    case 0x0605a756:
    case 0x0605a760:
        lagiCreateGarilBattleEnvironment(pParent, Func.m_offset);
        break;]=] source_text "${source_text}")
  set(source_text "struct s_workArea;
void lagiCreateGarilBattleEnvironment(s_workArea*, unsigned);
${source_text}")
 elseif(relative_path STREQUAL "battle/battleEnemyModels.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # Saturn work-area offsets do not describe Vita C++ tasks. The owner
  # initializes its named fields before registering its model hotpoints.
  string(REPLACE "    initBattleEnemyTargetableData((u8*)pEnemy);
" ""
    source_text "${source_text}")
  set(a5_target_metadata [=[pModel->m44_hotpointData[i][j][3],
                    pModel->m44_hotpointData[i][j][0]]=])
  string(FIND "${source_text}" "${a5_target_metadata}" a5_target_metadata_found)
  if(a5_target_metadata_found LESS 0)
   message(FATAL_ERROR "Battle target hotpoint metadata boundary changed")
  endif()
  string(REPLACE "${a5_target_metadata}" [=[(*pModel->m40)[i].m0[j].m10,
                    (*pModel->m40)[i].m0[j].m0]=] source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_enemy.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(nanyd_model_create "createBattleEnemyModels(pEntity, pEntity->m0_fileBundle, pEntity->m29_modelCount, pEntity->m2C_models,")
  string(FIND "${source_text}" "${nanyd_model_create}" nanyd_model_found)
  if(nanyd_model_found LESS 0)
   message(FATAL_ERROR "Nanyd shared model creation boundary changed")
  endif()
  string(REPLACE "${nanyd_model_create}" "lagiCreateBattleEnemyModels(pEntity, pEntity->m0_fileBundle, pEntity->m29_modelCount, pEntity->m2C_models," source_text "${source_text}")
  set(nanyd_model_failure "    if (result == 0)\n        return nullptr;")
  string(FIND "${source_text}" "${nanyd_model_failure}" nanyd_model_failure_found)
  if(nanyd_model_failure_found LESS 0)
   message(FATAL_ERROR "Nanyd failed-model meter retirement boundary changed")
  endif()
  string(REPLACE "${nanyd_model_failure}" "    if (result == 0) {\n        lagiRetireBattleEnemyMeter(pEntity->mAC_lifeMeter);\n        return nullptr;\n    }" source_text "${source_text}")
  set(nanyd_targets_old "    initBattleEnemyTargetables(pEntity, pEntity->m29_modelCount, pEntity->m2C_models);")
  string(FIND "${source_text}" "${nanyd_targets_old}" nanyd_targets_found)
  if(nanyd_targets_found LESS 0)
   message(FATAL_ERROR "Nanyd stable indexed target initialization boundary changed")
  endif()
  string(REPLACE "${nanyd_targets_old}" [=[    LagiBattleModelTargetState nativeTargets;
    if(!lagiInitBattleEnemyModelTargets(pEntity,pEntity->m1C_entityIndex,pEntity->m2C_models,
        nativeTargets,{0x060A3A4C,0x060A3A50,0x060A3A74,0x060A3A98})) {
        lagiRetireBattleEnemyMeter(pEntity->mAC_lifeMeter);
        return nullptr;
    }
    // The damage adapter reads these named actor fields every update.
    pEntity->mB4 = nativeTargets.healthFloor;
    pEntity->mB8_damageCallback0 = nativeTargets.damageCallbackEA[0];
    pEntity->mBC_damageCallback1 = nativeTargets.damageCallbackEA[1];
    pEntity->mC0_damageCallback2 = nativeTargets.damageCallbackEA[2];
    pEntity->mC4_damageCallback3 = nativeTargets.damageCallbackEA[3];
    pEntity->m144_hitbox0 = nativeTargets.hitboxValues[0];
    pEntity->m146_hitbox1 = nativeTargets.hitboxValues[1];
    pEntity->m148_hitbox2 = nativeTargets.hitboxValues[2];
    pEntity->m14A_hitbox3 = nativeTargets.hitboxValues[3];]=] source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_damage.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_damage.inc" nanyd_damage)
  string(FIND "${source_text}" "static bool BTL_A5_enemy_checkDamage(" nanyd_damage_begin)
  string(FIND "${source_text}" "// 0605e54a" nanyd_damage_end)
  if(nanyd_damage_begin LESS 0 OR nanyd_damage_end LESS nanyd_damage_begin)
   message(FATAL_ERROR "Nanyd shared damage boundaries changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${nanyd_damage_begin} nanyd_damage_prefix)
  string(SUBSTRING "${source_text}" ${nanyd_damage_end} -1 nanyd_damage_suffix)
  set(source_text "#include \"lagi/native_battle_models.h\"\n${nanyd_damage_prefix}${nanyd_damage}\n${nanyd_damage_suffix}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_motion.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_motion.inc" nanyd_motion)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_attacks.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_attacks.inc" nanyd_attacks)
  set(nanyd_motion "${nanyd_motion}\n${nanyd_attacks}")

  string(REPLACE "// 060a3bc0" "${nanyd_motion}\n// 060a3bc0" source_text "${source_text}")
  string(REPLACE "    // size 0x1A8" [=[    sVec3_FP m_lagiPositionVelocity{};
    sVec3_FP m_lagiPositionAcceleration{};
    sVec3_FP m_lagiAngularVelocity{};
    sVec3_FP m_lagiAngularAcceleration{};
    sVec2_FP m_lagiRushHeading{};
    sBattleTargetable* m_lagiRushTarget=nullptr;
    bool m_lagiCoordinatedHit=false;
    // size 0x1A8]=] source_text "${source_text}")
  set(source_text "#include \"lagi/native_formation_motion.h\"\n${source_text}")
  set(source_text "#include \"lagi/native_battle_projectiles.h\"\n${source_text}")
  string(REPLACE "#include \"battle/battleEngine.h\"" "#include \"battle/battleEngine.h\"\n#include \"battle/battleDragon.h\"" source_text "${source_text}")


  # Original A5 0605EFEC seeds entity+0x170/0x174/0x178 escape direction;
  # 0605EAA4 adds it to the position/orbit target each movement frame.
  set(escape_offset_struct "    u8 m170_pad4[0x17C - 0x170];")
  string(FIND "${source_text}" "${escape_offset_struct}" escape_offset_found)
  if(escape_offset_found LESS 0)
   message(FATAL_ERROR "A5 escape offset work-area boundary changed")
  endif()
  string(REPLACE "${escape_offset_struct}" "    sVec3_FP m170_scatterOffset;" source_text "${source_text}")
  set(escape_interp_anchor "    // simple position interpolation toward target (move 1/4 of the way each frame)")
  string(FIND "${source_text}" "${escape_interp_anchor}" escape_interp_found)
  if(escape_interp_found LESS 0)
   message(FATAL_ERROR "A5 native escape interpolation boundary changed")
  endif()
  string(REPLACE "${escape_interp_anchor}" [=[
    // Native 0605EAA4: displacement at +0x170 is added to the current
    // formation/orbit target before the shared position interpolation.
    if (pThis->m28_state == 6)
        pThis->m60_targetPosition += pThis->m170_scatterOffset;
    // simple position interpolation toward target (move 1/4 of the way each frame)]=] source_text "${source_text}")
  set(a5_scatter_actor_path "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_a5_scatter_actor.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${a5_scatter_actor_path}")
  file(READ "${a5_scatter_actor_path}" a5_scatter_actor)
  set(a5_actor_anchor "// 060a3bc0")
  string(FIND "${source_text}" "${a5_actor_anchor}" a5_actor_found)
  if(a5_actor_found LESS 0)
   message(FATAL_ERROR "A5 typed Scatter actor boundary changed")
  endif()
  string(REPLACE "${a5_actor_anchor}" "${a5_scatter_actor}\n${a5_actor_anchor}" source_text "${source_text}")
  # Native A5 0605E844..E85E consumes work-area flag 8; 0605E936
  # retires escape-state actors without awarding death rewards.
  set(a5_scatter_state_anchor "    // check for damage (only in alive state)")
  string(FIND "${source_text}" "${a5_scatter_state_anchor}" a5_scatter_state_found)
  if(a5_scatter_state_found LESS 0)
   message(FATAL_ERROR "A5 native Scatter update boundary changed")
  endif()
  string(REPLACE "${a5_scatter_state_anchor}" [=[
    if (pThis->m28_state == 0 && (pThis->m14_flags & 8))
    {
        BTL_A5_enemy_cleanup(pThis, nullptr);
        // Survivors flee without a kill reward. Their life meters are
        // separate dragon-owned tasks that still point at this actor's
        // position/health; retire them before destroying the actor.
        lagiRetireBattleEnemyMeter(pThis->mAC_lifeMeter);
        lagiA5BeginScatterFlight(pThis, pEngine);
        pThis->m24_counter = 0;
        pThis->m28_state = 6;
    }
    if (lagiA5ScatterRetireIfComplete(pThis))
        return;

    // check for damage (only in alive state)]=] source_text "${source_text}")
  set(a5_target_draw [=[        pModel->m18_drawFunction(pModel);
        popMatrix();]=])
  string(REPLACE "${a5_target_draw}" [=[        pModel->m18_drawFunction(pModel);
        // The model draw computes the animated hotpoints in battle view space.
        if (pModel->m58_targetablePositions)
        {
            int target = 0;
            for (const auto& bone : pModel->m44_hotpointData)
                for (const auto& position : bone)
                    pModel->m58_targetablePositions[target++] = position;
        }
        popMatrix();]=] source_text "${source_text}")
  # Restore the native death tail (0605E706..E778). Rewards remain owned by
  # battleEnemyLifeMeter, exactly as in Valley combat.
  set(a5_death_old [=[            playSystemSoundEffect(0x65);
            pThis->m28_state = 7;]=])
  string(FIND "${source_text}" "${a5_death_old}" a5_death_found)
  if(a5_death_found LESS 0)
   message(FATAL_ERROR "A5 enemy death boundary changed")
  endif()
  string(REPLACE "${a5_death_old}" [=[            playSystemSoundEffect(0x65);
            BTL_A5_enemy_cleanup(pThis, nullptr);
            increaseStatsCount(8);
            lagiBattleEnemyDefeated(pThis->mAC_lifeMeter);
            pThis->m58_gravityY = -0x160;
            pThis->m6C_deathRotX = ((randomNumber() & 3) + 1) * 0x2D82D8;
            pThis->m70_deathRotY = ((randomNumber() & 3) + 1) * 0x5B05B0;
            pThis->m28_state = 7;]=] source_text "${source_text}")
  set(source_text "#include \"lagi/native_scatter_flight.h\"\n${source_text}")
  set(source_text "#include \"lagi_a5_scatter_lifecycle.h\"\n${source_text}")
  set(source_text "#include \"lagi_battle_enemy_lifecycle.h\"\n${source_text}")
  string(REPLACE "void setupConditionalLightColor(int param_1);"
   "void increaseStatsCount(int statIndex);\nvoid setupConditionalLightColor(int param_1);"
   source_text "${source_text}")
  string(REPLACE
   "readSaturnS16(pParent->mE0_entityGroup.m8_dataTable + 0xC) + iVar6"
   "lagiBattleEnemyType(pParent->mE0_entityGroup, iVar6)"
   source_text "${source_text}")
  set(nanyd_position_begin "    // position = initial formation position + orbit velocity + battle center")
  string(FIND "${source_text}" "${nanyd_position_begin}" nanyd_position_start)
  string(FIND "${source_text}" "// 0605e220" nanyd_position_end)
  if(nanyd_position_start LESS 0 OR nanyd_position_end LESS nanyd_position_start)
   message(FATAL_ERROR "Nanyd native movement replacement boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${nanyd_position_start} nanyd_position_prefix)
  string(SUBSTRING "${source_text}" ${nanyd_position_end} -1 nanyd_position_suffix)
  set(source_text "${nanyd_position_prefix}    lagiUpdateNanydPosition(pThis);\n    lagiNanydEnterPendingAttack(pThis);\n}\n\n${nanyd_position_suffix}")
  set(nanyd_step [=[    stepAnimation(&pThis->m2C_models[0]);

    pThis->m84_displayRotation.m0_X = 0;]=])
  string(FIND "${source_text}" "${nanyd_step}" nanyd_step_found)
  if(nanyd_step_found LESS 0)
   message(FATAL_ERROR "Nanyd attack dispatch boundary changed")
  endif()
  string(REPLACE "${nanyd_step}" [=[    if(lagiUpdateNanydAttackState(pThis))return;
    stepAnimation(&pThis->m2C_models[0]);

    pThis->m84_displayRotation.m0_X = 0;]=] source_text "${source_text}")
  string(REPLACE "if (pThis->m28_state == 0)\n    {\n        bool wasDamaged" "if (pThis->m28_state < 7)\n    {\n        bool wasDamaged" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_single.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # Generate a typed single-formation extension from the upstream definition.
  # Other A5 formations keep their own upstream type and state unchanged.
  set(single_header "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A5/BTL_A5_formation.h")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${single_header}"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_control.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_attack_phases.inc")
  file(READ "${single_header}" single_type)
  string(REPLACE "#pragma once" "" single_type "${single_type}")
  string(REPLACE "sBTL_A5_FormationTask" "sLagiGarilSingleFormation" single_type "${single_type}")
  string(FIND "${single_type}" "    // size 0x1D8" single_fields_found)
  if(single_fields_found LESS 0)
   message(FATAL_ERROR "A5 single formation type extension boundary changed")
  endif()
  string(REPLACE "    // size 0x1D8" [=[    std::array<std::array<sVec3_FP,6>,3> m_lagiLayouts{};
    unsigned m_lagiLayout=0;
    u8 m_lagiMoveCounter=0;
    bool m_lagiAttackLead=false;
    // size 0x1D8]=] single_type "${single_type}")
  string(REPLACE "sBTL_A5_FormationTask" "sLagiGarilSingleFormation" source_text "${source_text}")
  string(REPLACE "struct sBTL_A5_SingleEnemy" "${single_type}\nstruct sBTL_A5_SingleEnemy" source_text "${source_text}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_control.inc" single_control)
  string(REPLACE "// 0605ae48" "${single_control}\n// 0605ae48" source_text "${source_text}")
  set(source_text "#include \"lagi_formation_actor_signal.h\"\n${source_text}")
  string(REPLACE "#include \"battle/battleEngine.h\"" "#include \"battle/battleEngine.h\"\n#include \"battle/battleDragon.h\"" source_text "${source_text}")

  set(a5_single_type "readSaturnS16(pParent->mE0_entityGroup.m8_dataTable + 0xC) + isLead")
  string(FIND "${source_text}" "${a5_single_type}" a5_single_type_found)
  if(a5_single_type_found LESS 0)
   message(FATAL_ERROR "A5 single enemy record boundary changed")
  endif()
  string(REPLACE "${a5_single_type}"
   "lagiBattleEnemyType(pParent->mE0_entityGroup, isLead)" source_text "${source_text}")
  string(REPLACE "    // size 0x1C0" "    LagiBattleModelTargetState m_lagiTargets;\n    s16 m_lagiPendingDamage;\n    // size 0x1C0" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_init.inc")
  set(single_model_begin "    // create model")
  set(single_model_end "    // rotation + position")
  string(FIND "${source_text}" "${single_model_begin}" single_model_start)
  string(FIND "${source_text}" "${single_model_end}" single_model_stop)
  if(single_model_start LESS 0 OR single_model_stop LESS single_model_start)
   message(FATAL_ERROR "A5 single model construction boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${single_model_start} single_model_prefix)
  string(SUBSTRING "${source_text}" ${single_model_stop} -1 single_model_suffix)
  set(source_text "${single_model_prefix}    if (!lagiInitGarilSingleModels(pEntity,pBundle,isLead)) return nullptr;\n\n${single_model_suffix}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_init.inc" single_model_init)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_attack.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_attack.inc" single_attack_impl)
  set(single_model_init "${single_model_init}\n${single_attack_impl}")
  set(single_charge_stub [=[            // 0605c51c: create attack particle based on lead status
            Unimplemented();]=])
  set(single_shot_stub [=[            // 06054080: create attack effect based on lead status
            Unimplemented();]=])
  foreach(single_attack_stub IN ITEMS single_charge_stub single_shot_stub)
   string(FIND "${source_text}" "${${single_attack_stub}}" single_attack_found)
   if(single_attack_found LESS 0)
    message(FATAL_ERROR "A5 single charge/shot boundary changed: ${single_attack_stub}")
   endif()
  endforeach()
  string(REPLACE "${single_charge_stub}" "            lagiGarilSingleBeginCharge(pThis);" source_text "${source_text}")
  string(REPLACE "${single_shot_stub}" "            lagiGarilSingleFire(pThis);" source_text "${source_text}")
  set(source_text "#include \"lagi/native_battle_projectiles.h\"\n${source_text}")
  string(REPLACE "// 060a3bc0 - shared main model draw" "${single_model_init}\n// 060a3bc0 - shared main model draw" source_text "${source_text}")
  string(FIND "${source_text}" "// 0605c2bc" single_update_begin)
  string(FIND "${source_text}" "// 0605c34c" single_update_end)
  if(single_update_begin LESS 0 OR single_update_end LESS single_update_begin)
   message(FATAL_ERROR "A5 single position update boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${single_update_begin} single_update_prefix)
  string(SUBSTRING "${source_text}" ${single_update_end} -1 single_update_suffix)
  set(source_text "${single_update_prefix}static void BTL_A5_singleEnemy_updatePositionFromFormation(sBTL_A5_SingleEnemy* pThis)\n{\n    lagiUpdateGarilSinglePosition(pThis);\n    BTL_A5_singleEnemy_updateShadow(pThis);\n}\n\n${single_update_suffix}")
  set(single_switch [=[    switch (pThis->m28_state)
    {
    case 0:
        if (battleEngine_isBattleIntroFinished())]=])
  string(FIND "${source_text}" "${single_switch}" single_switch_found)
  if(single_switch_found LESS 0)
   message(FATAL_ERROR "A5 single formation update boundary changed")
  endif()
  string(REPLACE "${single_switch}" "    lagiUpdateGarilSingleSpacing(pThis);\n    formationUpdatePosition(&pThis->m2C_posBlock,&pEngine->mC_battleCenter);\n${single_switch}" source_text "${source_text}")
  set(single_selector [=[    case 3:
        if (battleEngine_isPlayerTurnActive()) return;
        break;]=])
  string(FIND "${source_text}" "${single_selector}" single_selector_found)
  if(single_selector_found LESS 0)
   message(FATAL_ERROR "A5 single attack selection boundary changed")
  endif()
  string(REPLACE "${single_selector}" [=[    case 3:
        if (battleEngine_isPlayerTurnActive()) return;
        if(pEngine->m3CC->m8==1 && !pThis->mF1_pad5[2])lagiSelectGarilSingleAttack(pThis);
        break;]=] source_text "${source_text}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_attack_phases.inc" single_attack_phases)
  string(FIND "${source_text}" "    case 0xB:" single_cleanup_state_found)
  if(single_cleanup_state_found LESS 0)
   message(FATAL_ERROR "A5 single cleanup state boundary changed")
  endif()
  string(REPLACE "    case 0xB:" "${single_attack_phases}    case 0xB:" source_text "${source_text}")
  string(REPLACE "        pModel->m18_drawFunction(pModel);" [=[        pModel->m18_drawFunction(pModel);
        if (pModel->m58_targetablePositions) {
            int target=0;
            for (const auto& bone:pModel->m44_hotpointData)
                for (const auto& position:bone)
                    pModel->m58_targetablePositions[target++]=position;
        }]=] source_text "${source_text}")
  set(single_damage_stub "static s32 BTL_A5_enemy_damageCheck(sBTL_A5_SingleEnemy* pThis)\n{\n    Unimplemented();\n    return 0;\n}")
  string(FIND "${source_text}" "${single_damage_stub}" single_damage_found)
  if(single_damage_found LESS 0)
   message(FATAL_ERROR "A5 single damage boundary changed")
  endif()
  string(REPLACE "${single_damage_stub}" "static s32 BTL_A5_enemy_damageCheck(sBTL_A5_SingleEnemy* pThis)\n{\n    return lagiUpdateGarilSingleDamage(pThis);\n}" source_text "${source_text}")
  string(FIND "${source_text}" "// 060a3750" single_cleanup_begin)
  string(FIND "${source_text}" "// 0605be3c" single_cleanup_end)
  if(single_cleanup_begin LESS 0 OR single_cleanup_end LESS single_cleanup_begin)
   message(FATAL_ERROR "A5 single cleanup boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${single_cleanup_begin} single_cleanup_prefix)
  string(SUBSTRING "${source_text}" ${single_cleanup_end} -1 single_cleanup_suffix)
  set(source_text "${single_cleanup_prefix}static void BTL_A5_enemy_cleanup(sBTL_A5_SingleEnemy* pThis, void (*callback)(sBTL_A5_SingleEnemy*))\n{\n    pThis->m14_flags |= 0x80000000u;\n    pThis->m14_flags &= ~0x40000000u;\n    if (callback) callback(pThis);\n    lagiRetireBattleEnemyModelTargets(pThis,pThis->m14_flags,pThis->m2C_models,nullptr);\n}\nstatic void BTL_A5_singleEnemy_Delete(sBTL_A5_SingleEnemy* pThis)\n{\n    BTL_A5_enemy_cleanup(pThis,nullptr);\n}\n\n${single_cleanup_suffix}")
  string(REPLACE "        &BTL_A5_singleEnemy_Draw,\n        nullptr," "        &BTL_A5_singleEnemy_Draw,\n        &BTL_A5_singleEnemy_Delete," source_text "${source_text}")
  string(REPLACE "((u8*)pThis->m158_formation)[0xF0]" "pThis->m158_formation->mF0_flag" source_text "${source_text}")
  string(REPLACE "((u8*)pThis->m158_formation)[0xF]" "pThis->m158_formation->mE0_entityGroup.mF_deadCount" source_text "${source_text}")
  string(REPLACE "char* formationByte = (char*)((u8*)pThis->m158_formation + 0x12);" "u8* formationByte = &pThis->m158_formation->mF1_pad5[1];" source_text "${source_text}")
  string(REPLACE "*(s32*)((u8*)pThis->m158_formation + pThis->m1C_entityIndex * 4 + 0x14) = 1;" "const s32 dead = 1;\n        std::memcpy(pThis->m158_formation->mF4_entityPositions + pThis->m1C_entityIndex*sizeof(dead), &dead, sizeof(dead));" source_text "${source_text}")
  string(REPLACE "s32* formationCenter = *(s32**)(((u8*)pThis->m158_formation) + 4);" "const sVec3_FP& formationCenter = pThis->m158_formation->mE0_entityGroup.m4_positionBlock->m0_position;" source_text "${source_text}")
  set(source_text "#include \"lagi/native_battle_speech.h\"\n${source_text}")
  set(single_intro_mode "            battleEngine_SetBattleMode(eBattleModes::m7);")
  string(FIND "${source_text}" "${single_intro_mode}" single_intro_mode_found)
  if(single_intro_mode_found LESS 0)
   message(FATAL_ERROR "Garil single intro camera boundary changed")
  endif()
  string(REPLACE "${single_intro_mode}" "${single_intro_mode}\n            battleEngine_setupAttackCamera(&pThis->m2C_posBlock.m0_position,0x50000,0,0);" source_text "${source_text}")
  set(single_dialogue_gate [=[        if (pEngine->m188_flags.m2000)
            pThis->m28_state = 2;]=])
  string(FIND "${source_text}" "${single_dialogue_gate}" single_dialogue_found)
  if(single_dialogue_found LESS 0)
   message(FATAL_ERROR "A5 horn-warning dialogue gate changed")
  endif()
  string(REPLACE "${single_dialogue_gate}" [=[        if (pEngine->m188_flags.m2000)
        {
            lagiCreateNativeBattleSpeech(pThis,9,15,g_BTL_A5->getSaturnPtr(0x060AF9F4));
            battleEngine_restoreCameraAfterEnemyAttack();
            pThis->m28_state = 2;
        }]=] source_text "${source_text}")
  string(REPLACE "if (c > 0x54)" "if (c > 0x4B)" source_text "${source_text}")
  set(single_position_old "sSaturnPtr posTable = readSaturnEA(pParent->mE0_entityGroup.m8_dataTable + 8);")
  string(FIND "${source_text}" "${single_position_old}" single_position_found)
  if(single_position_found LESS 0)
   message(FATAL_ERROR "A5 single position table boundary changed")
  endif()
  string(REPLACE "${single_position_old}" "sSaturnPtr posTable = pParent->mE0_entityGroup.m8_dataTable;" source_text "${source_text}")
  string(FIND "${source_text}" "pEntity->m90_initialPosition = readSaturnVec3(posTable + entityIndex * 0xC);" single_spawn_position_found)
  if(single_spawn_position_found LESS 0)
   message(FATAL_ERROR "A5 single mutable spawn position boundary changed")
  endif()
  string(REPLACE "pEntity->m90_initialPosition = readSaturnVec3(posTable + entityIndex * 0xC);"
   "pEntity->m90_initialPosition = pParent->m_lagiLayouts[pParent->m_lagiLayout][entityIndex];" source_text "${source_text}")
  set(single_formation_anchor "    pThis->mE0_entityGroup.mE_numEntities = 6;")
  string(FIND "${source_text}" "${single_formation_anchor}" single_formation_found)
  if(single_formation_found LESS 0)
   message(FATAL_ERROR "A5 single formation initializer boundary changed")
  endif()
  string(REPLACE "${single_formation_anchor}" [=[    lagiInitGarilSingleLayouts(pThis);
    pThis->mE0_entityGroup.m4_positionBlock = &pThis->m2C_posBlock;
    pThis->mE0_entityGroup.mE_numEntities = 6;]=] source_text "${source_text}")
  # Bind actors to a named native group, independent of the parent task type.
  string(REPLACE "    LagiBattleModelTargetState m_lagiTargets;" "    LagiGarilSingleGroupBinding m_lagiGroup;\n    LagiBattleModelTargetState m_lagiTargets;" source_text "${source_text}")
  set(single_group_bind [=[    pEntity->m_lagiGroup={&pParent->mE0_entityGroup,
        &pParent->mF0_flag,&pParent->mF1_pad5[1],pParent->mF4_entityPositions,pParent,
        [](void* context,int index)->sVec3_FP {
            auto* formation=static_cast<sLagiGarilSingleFormation*>(context);
            return formation->m_lagiLayouts[formation->m_lagiLayout][index];
        }};]=])
  string(FIND "${source_text}" "    pEntity->m158_formation = pParent;" single_group_bind_found)
  if(single_group_bind_found LESS 0)
   message(FATAL_ERROR "Garil single actor group binding boundary changed")
  endif()
  string(REPLACE "    pEntity->m158_formation = pParent;" "    pEntity->m158_formation = pParent;\n${single_group_bind}" source_text "${source_text}")
  string(REPLACE "pThis->m158_formation->mE0_entityGroup" "(*pThis->m_lagiGroup.group)" source_text "${source_text}")
  string(REPLACE "pThis->m158_formation->mF0_flag" "(*pThis->m_lagiGroup.activeMask)" source_text "${source_text}")
  string(REPLACE "&pThis->m158_formation->mF1_pad5[1]" "pThis->m_lagiGroup.reactionMask" source_text "${source_text}")
  string(REPLACE "pThis->m158_formation->mF4_entityPositions" "pThis->m_lagiGroup.deadWords" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_factory_wrapper.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_single_factory_wrapper.inc" single_factory_wrapper)
  set(single_factory_signature "static p_workArea BTL_A5_createEnemySingle(sLagiGarilSingleFormation* pParent, s32 entityIndex, s32 isLead)")
  string(FIND "${source_text}" "${single_factory_signature}" single_factory_begin)
  string(FIND "${source_text}" "void battleEngine_PlayAttackCamera(int);" single_factory_end)
  if(single_factory_begin LESS 0 OR single_factory_end LESS single_factory_begin)
   message(FATAL_ERROR "Garil single shared factory boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${single_factory_begin} single_factory_prefix)
  math(EXPR single_factory_length "${single_factory_end}-${single_factory_begin}")
  string(SUBSTRING "${source_text}" ${single_factory_begin} ${single_factory_length} single_factory_body)
  string(SUBSTRING "${source_text}" ${single_factory_end} -1 single_factory_suffix)
  string(REPLACE "${single_factory_signature}" "p_workArea lagiCreateGarilSingleActor(s_workAreaCopy* pParent,const LagiGarilSingleGroupBinding& binding,s32 entityIndex,s32 isLead)" single_factory_body "${single_factory_body}")
  string(REPLACE "    pEntity->m158_formation = pParent;\n${single_group_bind}" "    pEntity->m_lagiGroup=binding;" single_factory_body "${single_factory_body}")
  string(REPLACE "pParent->mE0_entityGroup" "(*binding.group)" single_factory_body "${single_factory_body}")
  string(REPLACE "pParent->m_lagiLayouts[pParent->m_lagiLayout][entityIndex]" "binding.targetPosition(binding.positionContext,entityIndex)" single_factory_body "${single_factory_body}")
  set(source_text "${single_factory_prefix}${single_factory_body}${single_factory_wrapper}\n${single_factory_suffix}")
  set(source_text "#include \"lagi/garil_actor_group.h\"\n${source_text}")
  set(source_text "#include \"lagi_battle_enemy_lifecycle.h\"\n#include \"lagi/native_battle_models.h\"\n#include \"lagi/garil_single_formation.h\"\n#include \"lagi/native_formation_motion.h\"\n${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_dual.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_groups.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_groups.inc" dual_groups)
  string(REPLACE "    // size 0x28C" "    sFormationPositionBlock m_lagiSecondaryBlock;\n    u8 m_lagiMoveCounter;\n    std::array<sVec3_FP,3> m_lagiSinglePositions;\n    // size 0x28C" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_completion.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_completion.inc" dual_completion)
  string(FIND "${source_text}" "    for (int i = 0; i < pThis->mE0_entityGroup.mE_numEntities; i++)" dual_cleanup_begin)
  string(FIND "${source_text}" "    // auto-scroll positions" dual_cleanup_end)
  if(dual_cleanup_begin LESS 0 OR dual_cleanup_end LESS dual_cleanup_begin)
   message(FATAL_ERROR "Garil dual native completion boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${dual_cleanup_begin} dual_cleanup_prefix)
  string(SUBSTRING "${source_text}" ${dual_cleanup_end} -1 dual_cleanup_suffix)
  set(source_text "${dual_cleanup_prefix}    lagiUpdateGarilDualCompletion(pThis);\n\n${dual_cleanup_suffix}")
  set(dual_old_create "BTL_A5_createEnemy(pThis, 0x060b13b4, i, 1)")
  foreach(dual_boundary IN ITEMS "// 0605f3a4" "    allocateNPC(pThis, 0xC);" "    BTL_A5_dualFormation_Init(pTask);" "${dual_old_create}")
   string(FIND "${source_text}" "${dual_boundary}" dual_found)
   if(dual_found LESS 0)
    message(FATAL_ERROR "Garil dual group boundary changed: ${dual_boundary}")
   endif()
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_trail.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_trail.inc" dual_trail)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_control.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_swarm_phases.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_control.inc" dual_control)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_swarm_phases.inc" dual_swarm_phases)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_camera.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_camera.inc" dual_camera)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_spacing.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_spacing.inc" dual_spacing)
  string(REPLACE "// 0605f3a4" "${dual_groups}\n${dual_completion}\n${dual_trail}\n${dual_control}\n${dual_camera}\n${dual_spacing}\n// 0605f3a4" source_text "${source_text}")
  set(dual_single_layout_old "    pThis->m1D0_entityGroup2.m8_dataTable = g_BTL_A5->getSaturnPtr(0x060b13b4 + (variant ? 0x24 : 0));")
  string(FIND "${source_text}" "${dual_single_layout_old}" dual_single_layout_found)
  if(dual_single_layout_found LESS 0)
   message(FATAL_ERROR "Dual secondary writable layout boundary changed")
  endif()
  string(REPLACE "${dual_single_layout_old}" "${dual_single_layout_old}\n    lagiInitGarilDualSingleLayout(pThis);" source_text "${source_text}")
  set(dual_scroll_old [=[    // auto-scroll positions
    pThis->mA8_position.m0_X = pThis->mA8_position.m0_X + pEngine->m1A0_battleAutoScrollDelta.m0_X;
    pThis->mA8_position.m4_Y = pThis->mA8_position.m4_Y + pEngine->m1A0_battleAutoScrollDelta.m4_Y;
    pThis->mA8_position.m8_Z = pThis->mA8_position.m8_Z + pEngine->m1A0_battleAutoScrollDelta.m8_Z;]=])
  string(FIND "${source_text}" "${dual_scroll_old}" dual_scroll_found)
  if(dual_scroll_found LESS 0)
   message(FATAL_ERROR "Garil dual per-frame camera boundary changed")
  endif()
  string(REPLACE "${dual_scroll_old}" "" source_text "${source_text}")
  string(FIND "${source_text}" "    case 10:" dual_death_found)
  if(dual_death_found LESS 0)
   message(FATAL_ERROR "Garil dual swarm phase boundary changed")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_single_phases.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_dual_single_phases.inc" dual_single_phases)
  set(dual_selector_old [=[    case 0:
        if (battleEngine_isPlayerTurnActive())
            return;
        break;]=])
  string(FIND "${source_text}" "${dual_selector_old}" dual_selector_found)
  if(dual_selector_found LESS 0)
   message(FATAL_ERROR "Garil dual selector gate boundary changed")
  endif()
  string(REPLACE "${dual_selector_old}" [=[    case 0:
        if(battleEngine_isPlayerTurnActive())return;
        if(pEngine->m3CC->m8==1 && !pThis->m1E3_flag2)lagiSelectGarilDualTurn(pThis);
        break;]=] source_text "${source_text}")
  string(REPLACE "    case 10:" "${dual_swarm_phases}${dual_single_phases}    case 10:" source_text "${source_text}")
  set(dual_layout_old "    pThis->mE0_entityGroup.m8_dataTable = g_BTL_A5->getSaturnPtr(0x060b11c8);")
  string(FIND "${source_text}" "${dual_layout_old}" dual_layout_found)
  if(dual_layout_found LESS 0)
   message(FATAL_ERROR "Garil dual swarm layout boundary changed")
  endif()
  string(REPLACE "${dual_layout_old}" "    lagiInitGarilDualSwarmLayout(pThis);" source_text "${source_text}")
  string(REPLACE "    allocateNPC(pThis, 0xC);" "    allocateNPC(pThis, 0xC);\n    lagiInitGarilDualGroups(pThis);" source_text "${source_text}")
  string(REPLACE "${dual_old_create}" "lagiCreateGarilDualSingle(pThis,i)" source_text "${source_text}")
  string(REPLACE "    BTL_A5_dualFormation_Init(pTask);" "    BTL_A5_dualFormation_Init(pTask);\n    lagiFinishGarilDualMotion(pTask);" source_text "${source_text}")
  string(REPLACE "    switch (pThis->m28_state)" "    lagiUpdateGarilDualSpacing(pThis);\n    formationUpdatePosition(&pThis->m2C_posBlock,&pEngine->mC_battleCenter);\n    formationUpdatePosition(&pThis->m_lagiSecondaryBlock,&pEngine->mC_battleCenter);\n    lagiUpdateGarilDualTrail(pThis);\n    lagiUpdateGarilDualCamera(pThis,pEngine);\n    switch (pThis->m28_state)" source_text "${source_text}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi_formation_actor_signal.h\"\n#include \"lagi/garil_actor_group.h\"\n#include \"battle/battleDragon.h\"\n#include \"battle/battleIntro.h\"\n#include \"lagi/native_formation_motion.h\"\n${source_text}")
 elseif(relative_path STREQUAL "battle/battleDebris.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # Native pose records are host vectors, never Saturn byte-stride storage.
  set(debris_pose_old [=[        u32 boneOffset = idx * 0xB4;
        u8* boneData = (u8*)model->m2C_poseData.data();
        if (boneData)
        {
            translateCurrentMatrix(*(sVec3_FP*)(boneData + boneOffset));
            rotateCurrentMatrixYXZ(*(sVec3_FP*)(boneData + boneOffset + 0xC));
        }]=])
  set(debris_pose_new [=[        assert(idx < model->m2C_poseData.size());
        const auto& pose = model->m2C_poseData[idx];
        translateCurrentMatrix(pose.m0_translation);
        rotateCurrentMatrixYXZ(pose.mC_rotation);]=])
  string(REGEX MATCHALL "u32 boneOffset = idx [*] 0xB4" debris_pose_matches "${source_text}")
  list(LENGTH debris_pose_matches debris_pose_count)
  if(NOT debris_pose_count EQUAL 2)
   message(FATAL_ERROR "Native debris pose boundaries changed")
  endif()
  string(REPLACE "${debris_pose_old}" "${debris_pose_new}" source_text "${source_text}")
  set(debris_heap_old "    pThis->mC_bones = new sDebrisBone[pThis->m8_numBones]; // TODO: allocateHeapForTask")
  string(FIND "${source_text}" "${debris_heap_old}" debris_heap_found)
  if(debris_heap_found LESS 0)
   message(FATAL_ERROR "Native debris bone heap boundary changed")
  endif()
  string(REPLACE "${debris_heap_old}"
   "    pThis->mC_bones = static_cast<sDebrisBone*>(allocateHeapForTask(pThis, pThis->m8_numBones * sizeof(sDebrisBone)));"
   source_text "${source_text}")
  # Original A5 06062F14 stores the impact descriptor; 060632CE..060632E8
  # spawns its animation through the particle resource owner on contact.
  # Resolve the authored descriptor while the active overlay is available.
  # The content-keyed cache keeps quads alive after the enemy/debris retires.
  set(debris_quad_field_old "    sSaturnPtr m30_particleSpriteData;")
  set(debris_quad_field_new [=[    sSaturnPtr m30_particleSpriteData;
    const std::vector<sVdp1Quad>* m_lagiImpactQuad = nullptr;]=])
  set(debris_quad_init_old [=[    pThis->m30_particleSpriteData.m_offset = particleData;
    pThis->m30_particleSpriteData.m_file = nullptr;]=])
  set(debris_quad_init_new [=[    pThis->m30_particleSpriteData = sSaturnPtr();
    if (particleData && gCurrentBattleOverlay)
        pThis->m_lagiImpactQuad = lagiNativeBattleParticleQuad(gCurrentBattleOverlay->getSaturnPtr(particleData));]=])
  set(debris_quad_update_old [=[            if (pThis->m30_particleSpriteData.m_offset != 0)
            {
                createParticleEffect(pThis->m2C_fileBundle, nullptr, &bone->m4_position, nullptr, nullptr, 0x10000, nullptr, 0);
            }]=])
  set(debris_quad_update_new [=[            if (pThis->m_lagiImpactQuad && pThis->m2C_fileBundle)
            {
                createParticleEffect(pThis->m2C_fileBundle, pThis->m_lagiImpactQuad, &bone->m4_position, nullptr, nullptr, 0x10000, nullptr, 0);
            }]=])
  foreach(debris_quad_boundary IN ITEMS field init update)
   string(FIND "${source_text}" "${debris_quad_${debris_quad_boundary}_old}" debris_quad_found)
   if(debris_quad_found LESS 0)
    message(FATAL_ERROR "Death impact quad ${debris_quad_boundary} boundary changed")
   endif()
   string(REPLACE "${debris_quad_${debris_quad_boundary}_old}" "${debris_quad_${debris_quad_boundary}_new}" source_text "${source_text}")
  endforeach()
  set(source_text "#include \"lagi/native_battle_projectiles.h\"\n${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_variant.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # Native 060553C2: 16-frame impact descriptor, particle NPC slot 6.
  set(hopper_quad_old "-44, dramAllocatorEnd[6].mC_fileBundle, 0, 0x1FFFFF, 0, 0x10000, 0);")
  set(hopper_quad_new "-44, dramAllocatorEnd[6].mC_fileBundle, 0x060B056C, 0x1FFFFF, 0, 0x10000, 0);")
  string(FIND "${source_text}" "${hopper_quad_old}" hopper_quad_found)
  if(hopper_quad_found LESS 0)
   message(FATAL_ERROR "Garil Hopper death impact descriptor boundary changed")
  endif()
  string(REPLACE "${hopper_quad_old}" "${hopper_quad_new}" source_text "${source_text}")
  # Hopper death 060553B8..060553F2 calls 06062F14 with NPC slot E
  # in R5. The debris factory passes that resource owner to its task
  # allocator (06062F30), not the actor in R4, which finishes at 06055434.
  # Keep the debris alive under the authored owner after the actor retires.
  set(hopper_death_owner_old [=[        createBoneDebrisExplosion(pThis, &pThis->m2C_models[0],]=])
  set(hopper_death_owner_new [=[        createBoneDebrisExplosion(dramAllocatorEnd[0xE].mC_fileBundle, &pThis->m2C_models[0],]=])
  string(FIND "${source_text}" "${hopper_death_owner_old}" hopper_death_owner_found)
  if(hopper_death_owner_found LESS 0)
   message(FATAL_ERROR "Garil Hopper death resource owner boundary changed")
  endif()
  string(REPLACE "${hopper_death_owner_old}" "${hopper_death_owner_new}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_init.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_init.inc" variant_init)
  string(FIND "${source_text}" "// 06055488" variant_draw_found)
  string(FIND "${source_text}" "    // create 3D model" variant_model_start)
  string(FIND "${source_text}" "    // rotation from direction table" variant_model_end)
  if(variant_draw_found LESS 0 OR variant_model_start LESS 0 OR variant_model_end LESS variant_model_start)
   message(FATAL_ERROR "A5 variant model initialization boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${variant_model_start} variant_init_prefix)
  string(SUBSTRING "${source_text}" ${variant_model_end} -1 variant_init_suffix)
  set(source_text "${variant_init_prefix}    if(!lagiInitGarilVariantModels(pEntity,pBundle))return nullptr;\n\n${variant_init_suffix}")
  string(REPLACE "// 06055488" "${variant_init}\n// 06055488" source_text "${source_text}")
  foreach(variant_animation_pair IN ITEMS "4;0x4C" "8;0x50")
   list(GET variant_animation_pair 0 variant_animation_offset)
   list(GET variant_animation_pair 1 variant_animation_slot)
   string(REPLACE "readSaturnU16(g_BTL_A5->getSaturnPtr(0x060ad5c0) + ${variant_animation_offset})" "${variant_animation_slot}" source_text "${source_text}")
  endforeach()
  string(REPLACE "readSaturnU16(g_BTL_A5->getSaturnPtr(0x060ad5c0))" "0x48" source_text "${source_text}")
  string(REPLACE "readSaturnS16(pParent->mE0_entityGroup.m8_dataTable + 0xC)" "pParent->mE0_entityGroup.mC_formationNameIndex" source_text "${source_text}")
  string(REPLACE "pThis->mC0_targetables" "std::span<sBattleTargetable>(pThis->m2C_models[0].m54_targetables,pThis->m2C_models[0].m52_targetableCount)" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_burst.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_burst.inc" variant_burst)
  string(FIND "${source_text}" "// 06055086" variant_update_found)
  if(variant_update_found LESS 0)
   message(FATAL_ERROR "A5 variant burst insertion boundary changed")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_membership.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_membership.inc" variant_membership)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_motion.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_motion.inc" variant_motion)
  string(REPLACE "    // size 0x1E4" "    LagiBattleModelTargetState m_lagiTargets;\n    s16 m_lagiPendingDamage;\n    fixedPoint m_lagiAltitude;\n    sVec3_FP m_lagiAngularVelocity;\n    // size 0x1E4" source_text "${source_text}")
  string(REPLACE "// 06055086" "${variant_burst}\n${variant_motion}\n${variant_membership}\n// 06055086" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_damage.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_damage.inc" variant_damage)
  string(REPLACE "// 06055086" "${variant_damage}\n// 06055086" source_text "${source_text}")
  string(FIND "${source_text}" "        bool damaged = false;" variant_damage_begin)
  string(FIND "${source_text}" "        if (damaged)" variant_damage_end)
  if(variant_damage_begin LESS 0 OR variant_damage_end LESS variant_damage_begin)
   message(FATAL_ERROR "A5 variant shared damage boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${variant_damage_begin} variant_damage_prefix)
  string(SUBSTRING "${source_text}" ${variant_damage_end} -1 variant_damage_suffix)
  set(source_text "${variant_damage_prefix}        const bool damaged=lagiUpdateGarilVariantDamage(pThis);\n${variant_damage_suffix}")
  set(variant_member_old "    // damage check\n    if (!(pThis->m14_flags & 0x10000000))")
  string(FIND "${source_text}" "${variant_member_old}" variant_member_found)
  if(variant_member_found LESS 0)
   message(FATAL_ERROR "A5 variant membership update boundary changed")
  endif()
  string(REPLACE "${variant_member_old}" "    lagiUpdateGarilVariantPosition(pThis);\n    lagiUpdateGarilVariantRotation(pThis);\n    lagiUpdateGarilVariantMembership(pThis);\n    lagiUpdateGarilVariantDamageValues(pThis);\n${variant_member_old}" source_text "${source_text}")
  # Saturn 0605474C..06054774 selects a packed inline vector table and
  # writes the corresponding direction row to formation task byte F1.
  # 06054FA2..06054FE8 reads X/Y/Z directly from table + entityIndex*12.
  set(variant_direction_old "    u8 dirBase = readSaturnU8(formationEA + 0x11);")
  set(variant_position_old "    sSaturnPtr posTable = readSaturnEA(formationEA + 8);")
  set(variant_table0_old "        pThis->mE0_entityGroup.m8_dataTable = g_BTL_A5->getSaturnPtr(0x060ad13c);")
  set(variant_table1_old "        pThis->mE0_entityGroup.m8_dataTable = g_BTL_A5->getSaturnPtr(0x060ad160);")
  foreach(variant_formation_anchor IN ITEMS variant_direction_old variant_position_old variant_table0_old variant_table1_old)
   string(FIND "${source_text}" "${${variant_formation_anchor}}" variant_formation_found)
   if(variant_formation_found LESS 0)
    message(FATAL_ERROR "A5 inline variant formation boundary changed: ${variant_formation_anchor}")
   endif()
  endforeach()
  string(REPLACE "${variant_direction_old}" "    const u8 dirBase = pParent->mF1_pad5[0];" source_text "${source_text}")
  string(REPLACE "${variant_position_old}" "    const sSaturnPtr posTable = formationEA;" source_text "${source_text}")
  string(REPLACE "${variant_table0_old}" "${variant_table0_old}\n        pThis->mF1_pad5[0] = 0;" source_text "${source_text}")
  string(REPLACE "${variant_table1_old}" "${variant_table1_old}\n        pThis->mF1_pad5[0] = 1;" source_text "${source_text}")
  set(variant_slot_old "    u8 dir = readSaturnU8(dirTable + entityIndex + dirBase * 3);")
  string(FIND "${source_text}" "${variant_slot_old}" variant_slot_found)
  if(variant_slot_found LESS 0)
   message(FATAL_ERROR "A5 variant initial quadrant boundary changed")
  endif()
  string(REPLACE "${variant_slot_old}" "${variant_slot_old}\n    pParent->mF4_entityPositions[entityIndex]=dir;" source_text "${source_text}")
  foreach(variant_reaction_boundary IN ITEMS
   "    // state machine"
   "                    pThis->m14_flags |= 4;"
   "            pThis->m14_flags &= ~4;"
   "        pThis->m158_formation->mF4_entityPositions[pThis->m1C_entityIndex] = 4;")
   string(FIND "${source_text}" "${variant_reaction_boundary}" variant_reaction_found)
   if(variant_reaction_found LESS 0)
    message(FATAL_ERROR "A5 variant reaction boundary changed: ${variant_reaction_boundary}")
   endif()
  endforeach()
  string(REPLACE "    // state machine" "    lagiConsumeGarilVariantDamage(pThis);\n    // state machine" source_text "${source_text}")
  string(REPLACE "                    pThis->m14_flags |= 4;" "                    lagiSetGarilVariantReaction(pThis,true);\n                    pThis->m14_flags |= 4;" source_text "${source_text}")
  string(REPLACE "            pThis->m14_flags &= ~4;" "            lagiSetGarilVariantReaction(pThis,false);\n            pThis->m14_flags &= ~4;" source_text "${source_text}")
  string(REPLACE "        pThis->m158_formation->mF4_entityPositions[pThis->m1C_entityIndex] = 4;" "        lagiSetGarilVariantReaction(pThis,false);\n        pThis->m158_formation->mF4_entityPositions[pThis->m1C_entityIndex] = 4;" source_text "${source_text}")
  set(variant_scroll_old [=[    // auto-scroll position
    pThis->m30_position.m0_X = pThis->m30_position.m0_X + pEngine->m1A0_battleAutoScrollDelta.m0_X;
    pThis->m30_position.m4_Y = pThis->m30_position.m4_Y + pEngine->m1A0_battleAutoScrollDelta.m4_Y;
    pThis->m30_position.m8_Z = pThis->m30_position.m8_Z + pEngine->m1A0_battleAutoScrollDelta.m8_Z;]=])
  string(FIND "${source_text}" "${variant_scroll_old}" variant_scroll_found)
  if(variant_scroll_found LESS 0)
   message(FATAL_ERROR "A5 variant obsolete auto-scroll boundary changed")
  endif()
  string(REPLACE "${variant_scroll_old}" "" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_cleanup.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_cleanup.inc" variant_cleanup)
  string(REPLACE "// 06054df8" "${variant_cleanup}\n// 06054df8" source_text "${source_text}")
  set(variant_delete_old "        nullptr, // shared delete handled by cleanup in update state 10")
  set(variant_create_old "    if (!pEntity)\n        return nullptr;\n")
  set(variant_meter_old [=[                if (pThis->mAC_lifeMeter)
                {
                    static_cast<sEnemyLifeMeterTask*>(pThis->mAC_lifeMeter)->m31 |= 1;
                    static_cast<sEnemyLifeMeterTask*>(pThis->mAC_lifeMeter)->m31 |= 8;
                }]=])
  foreach(variant_cleanup_boundary IN ITEMS variant_delete_old variant_create_old variant_meter_old)
   string(FIND "${source_text}" "${${variant_cleanup_boundary}}" variant_cleanup_found)
   if(variant_cleanup_found LESS 0)
    message(FATAL_ERROR "A5 variant cleanup boundary changed: ${variant_cleanup_boundary}")
   endif()
  endforeach()
  string(REPLACE "${variant_delete_old}" "        &lagiDeleteGarilVariantActor," source_text "${source_text}")
  string(REPLACE "${variant_create_old}" "${variant_create_old}    lagi::tasks::register_work_area_disposer(pEntity,[](void* area){delete static_cast<sBTL_A5_VariantEnemy*>(area);});\n" source_text "${source_text}")
  string(REPLACE "${variant_meter_old}" "                lagiBattleEnemyDefeated(pThis->mAC_lifeMeter);" source_text "${source_text}")
  set(variant_fire_old [=[        if (frame == 0x2E)
        {
            playSystemSoundEffect(0x6D);]=])
  string(FIND "${source_text}" "${variant_fire_old}" variant_fire_found)
  if(variant_fire_found LESS 0)
   message(FATAL_ERROR "A5 variant burst launch boundary changed")
  endif()
  string(REPLACE "${variant_fire_old}" [=[        if (frame == 0x2E)
        {
            lagiFireGarilVariantBurst(pThis);
            playSystemSoundEffect(0x6D);]=] source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_control.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_phases.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_control.inc" variant_control)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_phases.inc" variant_phases)
  string(FIND "${source_text}" "// 0605493c" variant_controller_found)
  if(variant_controller_found LESS 0)
   message(FATAL_ERROR "A5 variant controller insertion boundary changed")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_quadrants.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_quadrants.inc" variant_quadrants)
  string(REPLACE "// 0605493c" "${variant_control}\n${variant_quadrants}\n// 0605493c" source_text "${source_text}")
  set(variant_state_anchor "    switch (pThis->m28_state)\n    {\n    case 0:\n        if (battleEngine_isBattleIntroFinished())")
  string(FIND "${source_text}" "${variant_state_anchor}" variant_state_found)
  if(variant_state_found LESS 0)
   message(FATAL_ERROR "A5 variant quadrant update boundary changed")
  endif()
  string(REPLACE "${variant_state_anchor}" "    lagiUpdateGarilVariantQuadrants(pThis);\n    formationUpdatePosition(&pThis->m2C_posBlock,&pEngine->mC_battleCenter);\n\n${variant_state_anchor}" source_text "${source_text}")
  string(FIND "${source_text}" "static void BTL_A5_formationVariant_Update" variant_update_start)
  string(SUBSTRING "${source_text}" 0 ${variant_update_start} variant_prefix)
  string(SUBSTRING "${source_text}" ${variant_update_start} -1 variant_update)
  string(FIND "${variant_update}" "    case 3:" variant_phase_start)
  string(FIND "${variant_update}" "\n    }\n}\n\n// 060547da" variant_phase_end)
  if(variant_phase_start LESS 0 OR variant_phase_end LESS variant_phase_start)
   message(FATAL_ERROR "A5 variant formation phase boundary changed")
  endif()
  string(SUBSTRING "${variant_update}" 0 ${variant_phase_start} variant_before_phases)
  string(SUBSTRING "${variant_update}" ${variant_phase_end} -1 variant_after_phases)
  string(REPLACE "pThis->m28_state = 0xB;" "pThis->m28_state = 8;" variant_before_phases "${variant_before_phases}")
  string(REPLACE "pThis->m28_state = 4;" "pThis->m28_state = 5;" variant_before_phases "${variant_before_phases}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_intro.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_garil_variant_intro.inc" variant_intro)
  string(FIND "${variant_before_phases}" "    case 0:" variant_intro_begin)
  if(variant_intro_begin LESS 0)
   message(FATAL_ERROR "A5 variant intro phase boundary changed")
  endif()
  string(SUBSTRING "${variant_before_phases}" 0 ${variant_intro_begin} variant_before_intro)
  set(source_text "${variant_prefix}${variant_before_intro}${variant_intro}${variant_phases}${variant_after_phases}")
  set(source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/native_task_disposal.h\"\n#include \"lagi_battle_enemy_lifecycle.h\"\n#include \"lagi/native_battle_speech.h\"\n#include <span>\n#include \"lagi/native_battle_models.h\"\n#include \"kernel/vdp1Allocator.h\"\n #include \"lagi_formation_actor_signal.h\"\n#include \"lagi/native_battle_projectiles.h\"\n#include \"lagi/native_formation_motion.h\"\n#include \"battle/battleDragon.h\"\n${source_text}")
 elseif(relative_path STREQUAL "battle/BTL_A5/BTL_A5_formation.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  string(REPLACE "#include \"battle/battleEngine.h\"" "#include \"battle/battleEngine.h\"\n#include \"audio/systemSounds.h\"" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_formation_trail.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_formation_trail.inc" nanyd_trail)
  string(REPLACE "// 0605cd10" "${nanyd_trail}\n// 0605cd10" source_text "${source_text}")
  set(source_text "#include \"lagi/native_formation_motion.h\"\n${source_text}")

  set(source_text "#include \"lagi/native_battle_speech.h\"\n${source_text}")
  set(nanyd_anchor "static void BTL_A5_formationTask_Update")
  string(FIND "${source_text}" "${nanyd_anchor}" nanyd_found)
  if(nanyd_found LESS 0)
   message(FATAL_ERROR "Nanyd formation update boundary changed")
  endif()
  set(nanyd_intro_mode "            battleEngine_SetBattleMode(eBattleModes::m7);")
  string(FIND "${source_text}" "${nanyd_intro_mode}" nanyd_intro_mode_found)
  if(nanyd_intro_mode_found LESS 0)
   message(FATAL_ERROR "Nanyd authored intro camera boundary changed")
  endif()
  string(REPLACE "${nanyd_intro_mode}" "${nanyd_intro_mode}\n            battleEngine_setupAttackCamera(&pThis->m2C_posBlock.m0_position,0x50000,0,0);" source_text "${source_text}")
  # Restore native A5 queen-loss: special branch 0605CDF4..CE4E and
  # state 9 0605D0A0..D124. Shared battle engine remains the owner.
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_a5_scatter_formation.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_formation_actor_signal.h")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_a5_scatter_formation.inc" a5_scatter_formation)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_control.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_attack_phases.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_control.inc" nanyd_control)
  set(a5_scatter_formation "${a5_scatter_formation}\n${nanyd_control}")
  set(nanyd_selector [=[    case 3:
        if (battleEngine_isPlayerTurnActive())
            return;
        break;]=])
  string(FIND "${source_text}" "${nanyd_selector}" nanyd_selector_found)
  if(nanyd_selector_found LESS 0)
   message(FATAL_ERROR "Nanyd native selector boundary changed")
  endif()
  string(REPLACE "${nanyd_selector}" [=[    case 3:
        if (battleEngine_isPlayerTurnActive())return;
        if(pEngine->m3CC->m8==1)lagiSelectNanydAttack(pThis,pEngine);
        break;]=] source_text "${source_text}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_nanyd_attack_phases.inc" nanyd_phases)
  string(FIND "${source_text}" "    case 0xB:" nanyd_cleanup_state_found)
  if(nanyd_cleanup_state_found LESS 0)
   message(FATAL_ERROR "Nanyd attack phase insertion boundary changed")
  endif()
  string(REPLACE "    case 0xB:" "${nanyd_phases}    case 0xB:" source_text "${source_text}")

  string(REPLACE "${nanyd_anchor}" "${a5_scatter_formation}\n${nanyd_anchor}" source_text "${source_text}")
  set(a5_scatter_pre_switch "    // state machine\n    switch (pThis->m28_state)")
  string(FIND "${source_text}" "${a5_scatter_pre_switch}" a5_scatter_switch_found)
  if(a5_scatter_switch_found LESS 0)
   message(FATAL_ERROR "A5 queen-loss state machine boundary changed")
  endif()
  string(REPLACE "${a5_scatter_pre_switch}" [=[
    lagiUpdateNanydFormationTrail(pThis,pEngine);
    lagiA5BeginQueenScatter(pThis, pEngine);
    // state machine
    switch (pThis->m28_state)]=] source_text "${source_text}")
  set(a5_scatter_case_anchor "    case 0xB:\n    {")
  string(FIND "${source_text}" "${a5_scatter_case_anchor}" a5_scatter_case_found)
  if(a5_scatter_case_found LESS 0)
   message(FATAL_ERROR "A5 queen-loss state 9 boundary changed")
  endif()
  string(REPLACE "${a5_scatter_case_anchor}" [=[
    case 9:
        lagiA5UpdateQueenScatter(pThis, pEngine);
        break;
    case 0xB:
    {]=] source_text "${source_text}")
  set(nanyd_start [=[        if (pEngine->m188_flags.m2000)
        {
            pThis->m28_state = 2;]=])
  string(FIND "${source_text}" "${nanyd_start}" nanyd_start_found)
  if(nanyd_start_found LESS 0)
   message(FATAL_ERROR "Nanyd intro dialogue boundary changed")
  endif()
  string(REPLACE "${nanyd_start}" [=[        if (pEngine->m188_flags.m2000)
        {
            lagiCreateNativeBattleSpeech(pThis,4,15,g_BTL_A5->getSaturnPtr(0x060B1018));
            battleEngine_restoreCameraAfterEnemyAttack();
            pThis->m28_state = 2;]=] source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleIntro.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # Bounded A5 intro lifecycle diagnostics; preserve every upstream decision.
  # The generated Azel source has already rewritten PDS.h to the Vita
  # prelude, so the original include is no longer a reliable anchor.
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  set(a5_intro_create "p_workArea createBattleIntroTask(p_workArea parent)\n{")
  string(FIND "${source_text}" "${a5_intro_create}" a5_intro_create_found)
  if(a5_intro_create_found LESS 0)
   message(FATAL_ERROR "A5 intro creation trace anchor changed")
  endif()
  string(REPLACE "${a5_intro_create}"
   "${a5_intro_create}\n    lagi::platform::logging::writef(\"[GarilBattleIntro] create overlay=%d sub=%d\\n\", int(gBattleManager->m2_currentBattleOverlayId), int(gBattleManager->m6_subBattleId));"
   source_text "${source_text}")
  set(a5_intro_end "    if (pThis->m0_frameIndex > 0x95)\n    {")
  string(FIND "${source_text}" "${a5_intro_end}" a5_intro_end_found)
  if(a5_intro_end_found LESS 0)
   message(FATAL_ERROR "A5 intro completion trace anchor changed")
  endif()
  string(REPLACE "${a5_intro_end}"
   "${a5_intro_end}\n        lagi::platform::logging::writef(\"[GarilBattleIntro] finish frame=%d\\n\",int(pThis->m0_frameIndex));"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleMainTask.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  foreach(entry_call IN ITEMS "reset3dEngine();" "resetCameraProperties2(&cameraProperties2);" "initTownGrid();" "pThis->mC(pThis->m4_parent);")
   string(FIND "${source_text}" "${entry_call}" entry_call_found)
   if(entry_call_found LESS 0)
    message(FATAL_ERROR "Shared battle entry checkpoint changed: ${entry_call}")
   endif()
   string(REPLACE "${entry_call}"
    "lagi::platform::logging::writef(\"[BattleEntryPhase] begin ${entry_call}\\n\");\n        ${entry_call}\n        lagi::platform::logging::writef(\"[BattleEntryPhase] end ${entry_call}\\n\");"
    source_text "${source_text}")
  endforeach()
 elseif(relative_path STREQUAL "battle/battleEngine.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  if(LAGI_NATIVE_QUADRANT_TRACE)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_battle_quadrant_audit.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_battle_quadrant_audit.cmake")
  endif()
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gun_target_snapshot.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_gun_target_snapshot.cmake")
  endif()
  # Report transition edges only, not each battle frame.
  # The generated Azel source has already rewritten PDS.h to the Vita
  # prelude, so the original include is no longer a reliable anchor.
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  foreach(entry_call IN ITEMS "battleEngine_InitSub2(pThis);" "battleEngine_InitSub3(pThis);" "battleEngine_createDragonTask(pThis);" "battleEngine_InitSub5(pThis);" "executeFuncPtr(readSaturnEA(overlayBattleData + pThis->m3B0_subBattleId * 0x20 + 8), pThis);")
   string(FIND "${source_text}" "${entry_call}" entry_call_found)
   if(entry_call_found LESS 0)
    message(FATAL_ERROR "Shared battle engine checkpoint changed: ${entry_call}")
   endif()
   string(REPLACE "${entry_call}"
    "lagi::platform::logging::writef(\"[BattleEntryPhase] begin ${entry_call} sub=%d\\n\", int(pThis->m3B0_subBattleId));\n    ${entry_call}\n    lagi::platform::logging::writef(\"[BattleEntryPhase] end ${entry_call} sub=%d\\n\", int(pThis->m3B0_subBattleId));"
    source_text "${source_text}")
  endforeach()
  set(a5_mode_anchor "void updateBattleIntro(s_battleEngine* pThis)\n{")
  string(FIND "${source_text}" "${a5_mode_anchor}" a5_mode_found)
  if(a5_mode_found LESS 0)
   message(FATAL_ERROR "A5 battle mode trace anchor changed")
  endif()
  string(REPLACE "${a5_mode_anchor}"
   "${a5_mode_anchor}\n    static int lagiLastBattleMode=-1, lagiLastBattleSubmode=-1;\n    static unsigned lagiModeTraceBudget=48;\n    const int lagiCurrentMode=int(pThis->m38C_battleMode);\n    const int lagiCurrentSubmode=int(pThis->m38D_battleSubMode);\n    if(lagiModeTraceBudget && (lagiCurrentMode!=lagiLastBattleMode || lagiCurrentSubmode!=lagiLastBattleSubmode)) {\n        --lagiModeTraceBudget;\n        lagi::platform::logging::writef(\"[GarilBattleMode] mode=%d submode=%d\\n\", lagiCurrentMode,lagiCurrentSubmode);\n    }\n    lagiLastBattleMode=lagiCurrentMode;\n    lagiLastBattleSubmode=lagiCurrentSubmode;"
   source_text "${source_text}")

  set(stat_count_anchor "void increaseStatsCount(int statIndex)\n{")
  string(FIND "${source_text}" "${stat_count_anchor}" stat_count_begin)
  string(FIND "${source_text}" "void battleEngine_updateBattleMode_0_shootEnemyWithGun(" stat_count_end)
  if(stat_count_begin LESS 0 OR stat_count_end LESS stat_count_begin)
   message(FATAL_ERROR "Native statistic dispatcher boundary changed")
  endif()
  math(EXPR stat_count_length "${stat_count_end}-${stat_count_begin}")
  string(SUBSTRING "${source_text}" ${stat_count_begin} ${stat_count_length} stat_count_old)
  string(REPLACE "${stat_count_old}" "#include \"lagi_battle_stat_count.inc\"\n\n" source_text "${source_text}")
  string(FIND "${source_text}" "struct sHealVisualEffectTask :" heal_begin)
  string(FIND "${source_text}" "struct sStatusCureEffectTask :" heal_end)
  if(heal_begin LESS 0 OR heal_end LESS heal_begin)
   message(FATAL_ERROR "Native heal particle task boundary changed")
  endif()
  math(EXPR heal_length "${heal_end}-${heal_begin}")
  string(SUBSTRING "${source_text}" ${heal_begin} ${heal_length} heal_stub)
  string(REPLACE "${heal_stub}" "#include \"lagi_battle_heal_effect.inc\"\n#include \"lagi_battle_status_sparkles.inc\"\n\n" source_text "${source_text}")
  string(REPLACE "        // TODO: FUN_06099aa0 — creates secondary sparkle particle effect task" "        // The independent native sparkle task is created below." source_text "${source_text}")
  set(sparkle_anchor "    refreshBattleGaugeAfterHeal();\n}\n\n// BTL_A3::0607f7e4")
  string(FIND "${source_text}" "${sparkle_anchor}" sparkle_found)
  if(sparkle_found LESS 0)
   message(FATAL_ERROR "Native status sparkle creation boundary changed")
  endif()
  string(REPLACE "${sparkle_anchor}"
   "    lagiCreateStatusSparkles(pEngine, &gBattleManager->m10_battleOverlay->m18_dragon->m8_position, readSaturnEA(g_BTL_GenericData->getSaturnPtr(0x060ABEF4 + effectId * 4)), 2);\n${sparkle_anchor}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleDragon.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  # BTL_A3 0609FE2E..0609FE54 indexes an array of 32-bit pointers:
  # offsets 0x24 and 0x14 are slots 9 and 5, not vector-sized slots 3/1.
  foreach(weapon_slot_pair "3;9" "1;5")
   list(GET weapon_slot_pair 0 old_slot)
   list(GET weapon_slot_pair 1 native_slot)
   set(weapon_slot_old "pRider1State->m18_3dModel.m44_hotpointData[${old_slot}]")
   string(FIND "${source_text}" "${weapon_slot_old}" weapon_slot_found)
   if(weapon_slot_found LESS 0)
    message(FATAL_ERROR "Native rider weapon attachment boundary changed")
   endif()
   string(REPLACE "${weapon_slot_old}"
    "pRider1State->m18_3dModel.m44_hotpointData[${native_slot}]"
    source_text "${source_text}")
  endforeach()
  set(status_light_old [=[    if (local_24)
    {
        Unimplemented();
    }]=])
  set(status_light_new [=[    if (local_24)
    {
        // BTL_A3 0609F0D8..0609F21C: native status/damage color envelope.
        s_battleGrid* grid = gBattleManager->m10_battleOverlay->m8_gridTask;
        const auto table = g_BTL_GenericData->getSaturnPtr(0x060AE38C + currentIndex * 12);
        sVec3_FP effectColor;
        for (int channel = 0; channel < 3; ++channel)
            effectColor[channel] = fixedPoint::fromInteger(static_cast<s8>(readSaturnS32(table + channel * 4)));
        const sVec3_FP start = pThis->m20C ? effectColor : grid->m1F0;
        const sVec3_FP finish = pThis->m20C ? grid->m1F0 : effectColor;
        const s32 elapsed = pThis->m208.asS32() - (static_cast<s32>(pThis->m210) * 0x10000);
        sVec3_FP color;
        for (int channel = 0; channel < 3; ++channel)
        {
            // MAIN 06035686 divides the full signed 64-bit product, without
            // the intermediate 16-bit truncation of MTH_Mul followed by FP_Div.
            const s64 product = static_cast<s64>(static_cast<s32>(finish[channel] - start[channel])) * elapsed;
            color[channel] = start[channel] + fixedPoint::fromS32(product / pThis->m208.asS32());
        }
        setupLightColor(s_RGB8::fromVector(color).toU32());
    }]=])
  string(FIND "${source_text}" "${status_light_old}" status_light_anchor)
  if(status_light_anchor LESS 0)
   message(FATAL_ERROR "Native battle status-light boundary changed")
  endif()
  string(REPLACE "${status_light_old}" "${status_light_new}" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_boss_growth_pulse.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_boss_growth_pulse.cmake")
  if(LAGI_BATTLE_MATRIX_TRACE)
   string(PREPEND source_text "#include \"lagi/lagi_render_bridge.h\"\n")
   set(battle_matrix_draw_anchor [=[static void s_battleDragon_Draw(s_battleDragon* pThis)
{]=])
   string(FIND "${source_text}" "${battle_matrix_draw_anchor}" battle_matrix_draw_found)
   if(battle_matrix_draw_found LESS 0)
    message(FATAL_ERROR "Native dragon draw matrix trace boundary changed")
   endif()
   string(REPLACE "${battle_matrix_draw_anchor}" "${battle_matrix_draw_anchor}\n    lagi::azel_bridge::BattleDragonMatrixTraceScope lagiMatrixTraceScope;" source_text "${source_text}")
  endif()
 elseif(relative_path STREQUAL "battle/battlePowerGauge.cpp")
  string(FIND "${source_text}" "static void sGaugeIncreaseEffect_Draw(" charge_begin)
  string(FIND "${source_text}" "static const sGaugeIncreaseEffect::TypedTaskDefinition" charge_end)
  if(charge_begin LESS 0 OR charge_end LESS charge_begin)
   message(FATAL_ERROR "Native charge-effect draw boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${charge_begin} charge_prefix)
  string(SUBSTRING "${source_text}" ${charge_end} -1 charge_suffix)
  set(charge_draw [=[static void sGaugeIncreaseEffect_Draw(sGaugeIncreaseEffect* pThis)
{
    const fixedPoint size = MTH_Mul(fixedPoint(pThis->m10_decayRate), fixedPoint(pThis->m60_alpha));
    std::array<sVec3_FP, 2> endpoints;
    endpoints[0] = *pThis->m50_pPosition;
    pushCurrentMatrix();
    translateCurrentMatrix(pThis->m50_pPosition);
    rotateCurrentMatrixShiftedY(fixedPoint(pThis->m5C_rotationY));
    rotateCurrentMatrixShiftedX(fixedPoint(pThis->m58_rotationX));
    sVec3_FP offset;
    transformAndAddVecByCurrentMatrix(&pThis->m64_offset, &offset);
    transformAndAddVec(offset, endpoints[1], cameraProperties2.m28[0]);
    popMatrix();
    std::array<fixedPoint, 2> widths = {0, size};
    quadColor colors;
    const auto table = g_BTL_GenericData->getSaturnPtr(0x060ACE54 + pThis->m4C_colorSetIndex * 8);
    for (unsigned i = 0; i < 4; ++i) colors[i] = readSaturnU16(table + i * 2);
    const u16 base = dramAllocatorEnd[0].mC_fileBundle->m4_vd1Allocation->m4_vdp1Memory;
    displayRaySegment_2Width(endpoints, widths, base + 0xCF8, 0x320, base + 0x2EF0, &colors, 8);
}

]=])
  set(source_text "${charge_prefix}${charge_draw}${charge_suffix}")
  string(REPLACE "#include \"kernel/vdp1AnimatedQuad.h\"" "#include \"kernel/vdp1AnimatedQuad.h\"\n#include \"kernel/rayDisplay.h\"\n#include \"battle/battleGenericData.h\"" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/battleFormationIntroEffect.cpp")
  set(single_speech_old "void sFormationIntroEffectTask::Update(sFormationIntroEffectTask* pThis)\n{\n    formationIntroEffect_HandleSkipKey(pThis);")
  string(FIND "${source_text}" "${single_speech_old}" single_speech_found)
  if(single_speech_found LESS 0)
   message(FATAL_ERROR "Native shared speech update boundary changed")
  endif()
  string(REPLACE "${single_speech_old}" "static void lagiFormationIntroEffectUpdateBody(sFormationIntroEffectTask* pThis)\n{" source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_single_speech.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_battle_single_speech.inc" single_speech)
  set(source_text "#include \"lagi/native_battle_speech.h\"\n${source_text}\n${single_speech}")
 elseif(relative_path STREQUAL "battle/battleEnemyLifeMeter.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiGarilMeterTrace.cmake")
  lagi_adapt_garil_meter_trace("${source_text}" source_text)
 elseif(relative_path STREQUAL "battle/battleDamageDisplay.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiBattleDamageProjection.cmake")
  lagi_adapt_battle_damage_projection("${source_text}" source_text)
  # Original A3 0605BB18/1A and A5_3 0605A660/62 set color 3,
  # not damage 3. Preserve zero for the shared digit formatter.
  set(hit_zero_old "        pThis->m42_colorType = 3;\n        pThis->m22_damageValue = 3;")
  string(FIND "${source_text}" "${hit_zero_old}" hit_zero_found)
  if(hit_zero_found LESS 0)
   message(FATAL_ERROR "Native shared zero-damage display boundary changed")
  endif()
  string(REPLACE "${hit_zero_old}" "        pThis->m42_colorType = 3;" source_text "${source_text}")
  set(damage_draw_old [=[static void damageDisplay_draw(sDamageDisplayTask* pThis)
{
    // Renders digits using font tables at 060b1f7c (mode 0) / 060b1f04 (mode 1)
    // and color table at 060b1ff4 via graphicEngineStatus.vdp1Context_Master
    Unimplemented();
}]=])
  string(FIND "${source_text}" "${damage_draw_old}" damage_draw_found)
  if(damage_draw_found LESS 0)
   message(FATAL_ERROR "Native battle damage-display draw boundary changed")
  endif()
  set(damage_draw_new [=[static void damageDisplay_draw(sDamageDisplayTask* pThis)
{
    const auto* bundle = dramAllocatorEnd[0].mC_fileBundle;
    lagiDrawBattleDamageDigits(pThis->m24_digits, pThis->m2E_screenX, pThis->m30_screenY,
        pThis->m32_currentWidth, pThis->m34_currentHeight,
        bundle->m4_vd1Allocation->m4_vdp1Memory, pThis->m42_colorType, pThis->m44_animMode);
}]=])
  string(REPLACE "${damage_draw_old}" "${damage_draw_new}" source_text "${source_text}")
  string(REPLACE "#include \"battleTargetable.h\"" "#include \"battleTargetable.h\"\n#include \"kernel/graphicalObject.h\"\n#include \"kernel/vdp1Allocator.h\"" source_text "${source_text}")
  set(source_text "#include \"lagi/battle_damage_digits.h\"\n${source_text}")
 elseif(relative_path STREQUAL "battle/battleGenericData.cpp")
  # A failed synchronous read must not feed uninitialized storage into the
  # native table readers. The execution preflight reports/retries this case.
  set(generic_guard "BTL_GenericData::BTL_GenericData() : sSaturnMemoryFile(\"BTL_A3.PRG\")\n{")
  string(FIND "${source_text}" "${generic_guard}" generic_guard_found)
  if(generic_guard_found LESS 0)
   message(FATAL_ERROR "Native battle generic-data constructor boundary changed")
  endif()
  set(source_text "#include \"lagi/battle_startup.h\"\n${source_text}")
  string(REPLACE "${generic_guard}" "${generic_guard}\n    if (!m_data || m_dataSize < lagi::battle_generic_minimum_bytes) return;" source_text "${source_text}")
  # Animated-quad parsing already belongs to the shared native Vita service.
  # Reuse that identical reader rather than link a second global definition.
  string(FIND "${source_text}" "std::vector<sVdp1Quad> initVdp1Quad(sSaturnPtr ptr) {" quad_begin)
  string(FIND "${source_text}" "// Parse a sLaserData from Saturn overlay address" quad_end)
  if(quad_begin LESS 0 OR quad_end LESS quad_begin)
   message(FATAL_ERROR "Native battle animated-quad reader boundary changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${quad_begin} quad_prefix)
  string(SUBSTRING "${source_text}" ${quad_end} -1 quad_suffix)
  set(source_text "${quad_prefix}std::vector<sVdp1Quad> initVdp1Quad(sSaturnPtr ptr); // shared native service\n\n${quad_suffix}")
 elseif(relative_path STREQUAL "battle/battleOverlay.cpp")
  if(LAGI_BATTLE_EXECUTE_A3)
   set(source_text "#include \"lagi/battle_startup.h\"\n#include \"lagi/battle_loading_cover.h\"\n${source_text}")
   set(cover_anchor "    gBattleManager->m10_battleOverlay = pThis;")
   string(FIND "${source_text}" "${cover_anchor}" cover_found)
   if(cover_found LESS 0)
    message(FATAL_ERROR "Native battle overlay cover boundary changed")
   endif()
   string(REPLACE "${cover_anchor}" "${cover_anchor}\n    lagi::battleLoadingCover.begin();" source_text "${source_text}")
   set(cover_delete "static void battleOverlayTask_Delete(sBattleOverlayTask* pThis)\n{")
   string(FIND "${source_text}" "${cover_delete}" cover_delete_found)
   if(cover_delete_found LESS 0)
    message(FATAL_ERROR "Native battle overlay cover teardown boundary changed")
   endif()
   string(REPLACE "${cover_delete}" "${cover_delete}\n    lagiRetireNativeVdp1Overlay(pThis);\n    lagi::battleLoadingCover = {};" source_text "${source_text}")
   # Preflight before font stack mutation. Keep all native state decisions
   # and the authentic A3 entry; do not redirect unsupported overlays to A3.
   set(startup_anchor "        sBattleOverlayName = gCommonFile->battleOverlaySetup[gBattleManager->m2_currentBattleOverlayId].m4_prg;")
   string(FIND "${source_text}" "${startup_anchor}" startup_found)
   if(startup_found LESS 0)
    message(FATAL_ERROR "Native battle overlay startup boundary changed")
   endif()
   string(REPLACE "${startup_anchor}" "        if (!lagiPrepareNativeA3Battle()) return;\n${startup_anchor}" source_text "${source_text}")
   # The checked service already selects the factory by COMMON name.
   # A second per-overlay list let A7 advance to running without a task.
   string(FIND "${source_text}" [=[            if (sBattleOverlayName == std::string("BTL_A3.PRG"))]=] dispatch_begin)
   string(FIND "${source_text}" [=[            pThis->m0++;
        }
    case 2: // running]=] dispatch_end)
   if(dispatch_begin LESS 0 OR dispatch_end LESS_EQUAL dispatch_begin)
    message(FATAL_ERROR "Native battle overlay dispatch boundary changed")
   endif()
   string(SUBSTRING "${source_text}" 0 ${dispatch_begin} dispatch_prefix)
   string(SUBSTRING "${source_text}" ${dispatch_end} -1 dispatch_suffix)
   set(source_text "${dispatch_prefix}            if (!lagiEnterNativeA3Battle(pThis)) return;\n${dispatch_suffix}")
   # A retry after main-task allocation failure must not push fonts twice.
   set(battle_fonts_old [=[        loadFnt("ITEM.FNT");
        pThis->m2_numLoadedFnt++;
        {
            std::string customFontName = gCommonFile->battleOverlaySetup[gBattleManager->m2_currentBattleOverlayId].m8_fnt;
            loadFnt(customFontName.c_str());
            pThis->m2_numLoadedFnt++;]=])
   set(battle_fonts_new [=[        if (pThis->m2_numLoadedFnt == 0)
        {
            loadFnt("ITEM.FNT");
            pThis->m2_numLoadedFnt++;
            std::string customFontName = gCommonFile->battleOverlaySetup[gBattleManager->m2_currentBattleOverlayId].m8_fnt;
            loadFnt(customFontName.c_str());
            pThis->m2_numLoadedFnt++;
        }
        {]=])
   string(FIND "${source_text}" "${battle_fonts_old}" battle_fonts_found)
   if(battle_fonts_found LESS 0)
    message(FATAL_ERROR "Native battle font ownership boundary changed")
   endif()
   string(REPLACE "${battle_fonts_old}" "${battle_fonts_new}" source_text "${source_text}")
  endif()
  # Keep direct factory calls disconnected in non-execution builds.
  string(REPLACE
   "        BattleEnd_deleteSub0();"
   "        /* Lagi 0.040: battle teardown deferred until battle milestone */"
   source_text "${source_text}")
  string(REGEX REPLACE
   "                overlayStart_BTL_[A-Za-z0-9_]+\\(pThis\\);"
   "                /* Lagi 0.040: battle overlay dispatch deferred */"
   source_text "${source_text}")

 elseif(relative_path STREQUAL "town/ruin/twn_ruin_lock.cpp")
  # Task-owned Ruins lock/switch objects are drawn through Azel's normal
  # addObjectToDrawList() boundary, but pCurrentMatrix already contains the
  # town camera. Preserve their explicit world transform so Neptune applies
  # the camera only once. This patches only the generated build copy.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")
  string(REPLACE
   "void sLockTask::Draw(sLockTask* pThis)\n{\n    pushCurrentMatrix();\n    translateCurrentMatrix(pThis->m74_translation);\n    rotateCurrentMatrixZYX(pThis->m80_rotation);\n    addObjectToDrawList(pThis->m0_fileBundle->get3DModel(readSaturnU16(pThis->mC + 0x20)));\n    popMatrix();\n}"
   "void sLockTask::Draw(sLockTask* pThis)\n{\n    pushCurrentMatrix();\n    translateCurrentMatrix(pThis->m74_translation);\n    rotateCurrentMatrixZYX(pThis->m80_rotation);\n\n    sMatrix4x3 lagiWorldMatrix;\n    initMatrixToIdentity(&lagiWorldMatrix);\n    translateMatrix(pThis->m74_translation, &lagiWorldMatrix);\n    rotateMatrixZYX(&pThis->m80_rotation, &lagiWorldMatrix);\n\n    lagi::azel_bridge::SubmissionState lagiState{};\n    for (unsigned int lagiRow = 0; lagiRow < 3; ++lagiRow)\n    {\n        for (unsigned int lagiCol = 0; lagiCol < 4; ++lagiCol)\n        {\n            lagiState.modelMatrix[lagiRow * 4u + lagiCol] =\n                lagiWorldMatrix.m[lagiRow][lagiCol].asS32();\n        }\n    }\n    lagiState.hasModelMatrix = true;\n    lagiState.dynamic = true;\n    lagi::azel_bridge::capture_current_light(lagiState);\n\n    const u16 lagiModelOffset = readSaturnU16(pThis->mC + 0x20);\n    lagi::azel_bridge::set_town_submission_context(\n        -1,\n        static_cast<std::uint32_t>(pThis->mC.m_offset),\n        static_cast<std::uint32_t>(readSaturnU16(pThis->mC + 0x28)),\n        static_cast<std::uint32_t>(lagiModelOffset),\n        lagiState);\n\n    addObjectToDrawList(pThis->m0_fileBundle->get3DModel(lagiModelOffset));\n    popMatrix();\n}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/townEdge.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_patrol.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_town_npc_patrol.inc")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_patrol.cmake")
  lagi_adapt_native_town_patrol("${source_text}" source_text)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_native_town_npc_body.inc")
  string(APPEND source_text "\n#include \"lagi_native_town_npc_body.inc\"\n")
  # Camp return hardware regression: stale flags can turn a completed
  # rotation into unintended walking. Initialize before authored mode bits.
  set(edge_init_state_old [=[    pThis->mC = 0;
    pThis->m10_InitPtr = arg;]=])
  set(edge_init_state_new [=[    pThis->mC = 0;
    pThis->mE_controlState = 0;
    pThis->mF = 0;
    pThis->m10_InitPtr = arg;]=])
  string(FIND "${source_text}" "${edge_init_state_old}" edge_init_state_found)
  if(edge_init_state_found LESS 0)
    message(FATAL_ERROR "Edge NPC state initialization anchor changed")
  endif()
  string(REPLACE "${edge_init_state_old}" "${edge_init_state_new}" source_text "${source_text}")
  # Edge's native hierarchy draw path submits through addObjectToDrawList()
  # with pCurrentMatrix already containing the town camera. Mark the scope so
  # Lagi's render bridge strips only that view transform and publishes each
  # animated hierarchy node in world space. The upstream source is unchanged.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")
  string(REPLACE
   "void sEdgeTask::Draw(sEdgeTask* pThis)\n{\n    pushCurrentMatrix();"
   "void sEdgeTask::Draw(sEdgeTask* pThis)\n{\n    lagi::azel_bridge::begin_view_relative_submission_scope();\n    pushCurrentMatrix();"
   source_text "${source_text}")
  string(REPLACE
   "    popMatrix();\n}\n\nvoid sEdgeTask::Delete"
   "    popMatrix();\n    lagi::azel_bridge::end_view_relative_submission_scope();\n}\n\nvoid sEdgeTask::Delete"
   source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_draw.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_town_npc_draw.inc")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_draw.cmake")
  lagi_adapt_town_npc_draw("${relative_path}" "${source_text}" source_text)
 elseif(relative_path STREQUAL "kernel/fade.cpp")
  # Restore MAIN's signed-nine-bit scale, source packing and step direction.
  string(REPLACE "r4 *= 9;" "r4 *= 17;" source_text "${source_text}")
  string(REPLACE "r4 *= 8;" "r4 *= 16;" source_text "${source_text}")
  foreach(channel RANGE 0 2)
   string(REPLACE "pFadeChannel->m0_color[${channel}] - pFadeChannel->m18_targetColor[${channel}].toFP32()"
    "pFadeChannel->m18_targetColor[${channel}].toFP32() - pFadeChannel->m0_color[${channel}]"
    source_text "${source_text}")
  endforeach()
  string(REPLACE
   [=[    u32 color = ((inColor[0].toInteger() >> 4) + 0x10) << 10;
    color |= ((inColor[1].toInteger() >> 4) + 0x10) << 5;
    color |= ((inColor[2].toInteger() >> 4) + 0x10);
    color |= 0x8000;
    return color;]=]
   [=[    // LAGI_FADE_PACK_INVERSE
    return lagi::native_fade_pack(inColor[0].toInteger(),
        inColor[1].toInteger(), inColor[2].toInteger());]=]
   source_text "${source_text}")
  string(REPLACE
   "#include \"fade.h\""
   "#include \"fade.h\"\n#include \"lagi/native_fade_color.h\""
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_FADE_PACK_INVERSE")
   message(FATAL_ERROR "Native fade source-color correction did not apply")
  endif()
 elseif(relative_path STREQUAL "kernel/fileBundle.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_canonical_dragon_cache.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_canonical_dragon_cache.cmake")
  lagi_adapt_canonical_dragon_cache("${source_text}" source_text)
  # Relocate addresses, never immediate colors. The reconstructed helper adds
  # the allocation base to CMDCOLR even for untextured RGB555 polygons.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   [=[#include "lagi/lagi_azel_upstream_prelude.h"
#include "processModel.h"
static void lagiPatchModelAddresses(sProcessed3dModel* model, u32 offset)
{
    for (auto& quad : model->mC_Quads) {
        const unsigned type = quad.mA_CMDCTRL & 15u;
        if (type <= 2u) {
            quad.m10_CMDSRCA += offset;
            if (((quad.mC_CMDPMOD >> 3) & 7u) == 1u)
                quad.mE_CMDCOLR += offset;
        }
    }
}
]=]
   source_text "${source_text}")
  string(REPLACE "pCachedData->patchFilePointers(mVdp1Offset);"
   "lagiPatchModelAddresses(pCachedData, mVdp1Offset);"
   source_text "${source_text}")
  string(REPLACE "pNewNode->m0_3dModel->patchFilePointers(mVdp1Offset);"
   "lagiPatchModelAddresses(pNewNode->m0_3dModel, mVdp1Offset);"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldCutsceneTask.cpp")
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  set(cinematic_start_trace "    r14->m1EE = r14->m1EC;")
  string(FIND "${source_text}" "${cinematic_start_trace}" cinematic_start_found)
  if(cinematic_start_found LESS 0)
   message(FATAL_ERROR "Field cinematic timeline start boundary changed")
  endif()
  string(REPLACE "${cinematic_start_trace}"
   "${cinematic_start_trace}\n    static unsigned timelineBudget=16;\n    if(timelineBudget){--timelineBudget;lagi::platform::logging::writef(\"[FieldExitTimeline] event=cameraStart duration=%d flags=%u field=%d sub=%d\\n\",int(r14->m1EC),unsigned(pCutsceneData->m8),int(getFieldTaskPtr()->m2C_currentFieldIndex),int(getFieldTaskPtr()->m2E_currentSubFieldIndex));}"
   source_text "${source_text}")
  set(field_cinematic_tick "    if (r13->m1E4_cutsceneKeyFrame == NULL)")
  string(FIND "${source_text}" "${field_cinematic_tick}" field_cinematic_tick_found)
  if(field_cinematic_tick_found LESS 0)
   message(FATAL_ERROR "Field cinematic keep-awake boundary changed")
  endif()
  set(source_text "#include \"lagi/azel_movie_runtime_hooks.h\"\n${source_text}")
  string(REPLACE "${field_cinematic_tick}" "    lagiAzelCinematicKeepAwake();\n${field_cinematic_tick}" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_wormPassageEntrance.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(a5_passage_fields_old [=[    // Saturn size 0xAC]=])
  set(a5_passage_fields_new [=[    sVec3_FP lagiPosition,lagiRotation; // decoded, stable host storage
    // Saturn size 0xAC]=])
  set(a5_passage_decode_old [=[    pThis->m8_dataPtr = arg;]=])
  set(a5_passage_decode_new [=[    pThis->m8_dataPtr = arg;
    pThis->lagiPosition=readSaturnVec3(arg);
    pThis->lagiRotation=readSaturnVec3(arg+0xC);]=])
  set(a5_passage_callback_old [=[static void a5WormPassageEntrance_Init(sA5WormPassageEntrance* pThis, sSaturnPtr arg)]=])
  set(a5_passage_callback_new [=[#include "lagi_a5_worm_passage_selected.inc"

static void a5WormPassageEntrance_Init(sA5WormPassageEntrance* pThis, sSaturnPtr arg)]=])
  set(a5_passage_target_old [=[initFieldModelRenderContext(&pThis->mC_modelCtx, pThis, nullptr,
            (sVec3_FP*)getSaturnPtr(arg),]=])
  set(a5_passage_target_new [=[initFieldModelRenderContext(&pThis->mC_modelCtx, pThis, (void*)&lagiA5WormPassageSelected,
            &pThis->lagiPosition,]=])
  set(a5_passage_normal_old [=[transformVec(*(sVec3_FP*)getSaturnPtr(gFLD_A5->getSaturnPtr(0x06098AE4)), pThis->m90_normal, rotMatrix);]=])
  set(a5_passage_normal_new [=[transformVec(readSaturnVec3(gFLD_A5->getSaturnPtr(0x06098AE4)), pThis->m90_normal, rotMatrix);]=])
  set(a5_passage_debris_old [=[    // Position from Saturn data at +0xC (the entity's world position)
    sVec3_FP pos = readSaturnVec3(data + 0xC);
    params.m10_pPosition = &pos;
    params.m14_pRotation = nullptr;]=])
  set(a5_passage_debris_new [=[    // Native 06056A5C..64: position at data+0, rotation at data+0xC.
    params.m10_pPosition = &pThis->lagiPosition;
    params.m14_pRotation = &pThis->lagiRotation;]=])
  set(a5_passage_draw_bit_old [=[        u32 bitIdx = (u32)readSaturnS16(data + 0x5E);
        u32 adjIdx = bitIdx;
        if ((s32)bitIdx > 999)
        {
            adjIdx = bitIdx - 0x236;
            bitIdx = bitIdx - 0x236;
        }
        if ((mainGameState.bitField[adjIdx >> 3] & bitMasks[bitIdx & 7]) != 0)]=])
  set(a5_passage_draw_bit_new [=[        const u32 bitIdx = (u32)readSaturnS16(data + 0x5E);
        if (mainGameState.getBit566(bitIdx))]=])
  set(a5_passage_init_bit_old [=[        u32 bitIdx = (u32)readSaturnS16(arg + 0x5E);
        u32 adjIdx = (bitIdx < 1000) ? bitIdx : (bitIdx - 0x236);
        if ((mainGameState.bitField[adjIdx >> 3] & bitMasks[bitIdx & 7]) == 0)]=])
  set(a5_passage_init_bit_new [=[        const u32 bitIdx = (u32)readSaturnS16(arg + 0x5E);
        if (!mainGameState.getBit566(bitIdx))]=])
  set(a5_passage_gate1_old [=[                u32 adj1 = (bit1 < 1000) ? (u32)bit1 : (u32)(bit1 - 0x236);
                if ((mainGameState.bitField[adj1 >> 3] & bitMasks[bit1 & 7]) == 0)]=])
  set(a5_passage_gate1_new [=[                if (!mainGameState.getBit566(bit1))]=])
  set(a5_passage_gate2_old [=[                    u32 adj2 = (bit2 < 1000) ? (u32)bit2 : (u32)(bit2 - 0x236);
                    if ((mainGameState.bitField[adj2 >> 3] & bitMasks[bit2 & 7]) == 0)]=])
  set(a5_passage_gate2_new [=[                    if (!mainGameState.getBit566(bit2))]=])
  foreach(a5_passage_boundary IN ITEMS a5_passage_fields a5_passage_decode a5_passage_callback a5_passage_target a5_passage_normal a5_passage_debris a5_passage_draw_bit a5_passage_init_bit a5_passage_gate1 a5_passage_gate2)
   string(FIND "${source_text}" "${${a5_passage_boundary}_old}" a5_passage_found)
   if(a5_passage_found LESS 0)
    message(FATAL_ERROR "Native A5 passage boundary changed: ${a5_passage_boundary}")
   endif()
   string(REPLACE "${${a5_passage_boundary}_old}" "${${a5_passage_boundary}_new}" source_text "${source_text}")
  endforeach()
 elseif(relative_path STREQUAL "field/field_a5/a5_exitEntity.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(a5_wind_table_old [=[static const u32 s_windQuadListAddrs[] = { 0x06099804, 0x06099820, 0x0609983C, 0x06099858 };]=])
  set(a5_wind_table_new [=[#include "lagi_a5_wind_quad_table.inc"]=])
  set(a5_wind_mode0_old [=[a5GetOrParseQuadList(gFLD_A5->getSaturnPtr(s_windQuadListAddrs[rng & 3]))]=])
  set(a5_wind_mode0_new [=[lagiA5WindQuadList(0x06099804,rng & 3)]=])
  set(a5_wind_mode1_table_old [=[    static const u32 s_mode1SecondaryQuadAddrs[] = { 0x06099554, 0x06099634 };]=])
  set(a5_wind_mode1_table_new "")
  set(a5_wind_mode1_old [=[a5GetOrParseQuadList(gFLD_A5->getSaturnPtr(s_mode1SecondaryQuadAddrs[rng & 1]))]=])
  set(a5_wind_mode1_new [=[lagiA5WindQuadList(0x06099814,rng & 1)]=])
  set(a5_wind_mode3_table_old [=[        static const u32 s_mode3QuadAddrs[] = { 0x060992B4, 0x06099394, 0x06099394, 0x06099474 };]=])
  set(a5_wind_mode3_table_new "")
  set(a5_wind_mode3_old [=[a5GetOrParseQuadList(gFLD_A5->getSaturnPtr(s_mode3QuadAddrs[rng & 3]))]=])
  set(a5_wind_mode3_new [=[lagiA5WindQuadList(0x06099804,rng & 3)]=])
  # Native emitters replace only the quad-list pointer (06058C76/06058D1A/
  # 06058DF6): preserve the pool-initialized VRAM base and animation phase.
  set(a5_wind_rebind_old [=[    particleInitSub(&pParticle->m0_quad, 0, pQuadList);]=])
  set(a5_wind_rebind_new [=[    pParticle->m0_quad.m0_quad = pQuadList;]=])
  # Original 06058D06..0C writes 0x51 to gravity +0x24, not lifetime +0x40.
  set(a5_wind_gravity_old [=[    pParticle->m40_lifetime = 0x51;]=])
  set(a5_wind_gravity_new [=[    pParticle->m24_gravityY = 0x51;]=])
  foreach(a5_wind_boundary IN ITEMS a5_wind_table a5_wind_mode0 a5_wind_mode1_table a5_wind_mode1 a5_wind_mode3_table a5_wind_mode3 a5_wind_rebind a5_wind_gravity)
   string(FIND "${source_text}" "${${a5_wind_boundary}_old}" a5_wind_found)
   if(a5_wind_found LESS 0)
    message(FATAL_ERROR "Native A5 wind producer boundary changed: ${a5_wind_boundary}")
   endif()
   string(REPLACE "${${a5_wind_boundary}_old}" "${${a5_wind_boundary}_new}" source_text "${source_text}")
  endforeach()
 elseif(relative_path STREQUAL "field/field_a5/a5_sandWorm.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(worm_header_path "${LAGI_AZEL_SOURCE_ROOT}/field/field_a5/a5_sandWorm.h")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${worm_header_path}")
  file(READ "${worm_header_path}" worm_header)
  set(worm_owner_anchor "    // size 0x144")
  string(FIND "${worm_header}" "${worm_owner_anchor}" worm_owner_found)
  if(worm_owner_found LESS 0)
   message(FATAL_ERROR "Native worm body ownership boundary changed")
  endif()
  set(worm_header "#include <memory>\n${worm_header}")
  string(REPLACE "${worm_owner_anchor}" "    std::shared_ptr<sMonsterBody> lagiBodyOwner; // appended host storage\n${worm_owner_anchor}" worm_header "${worm_header}")
  file(CONFIGURE OUTPUT "${LAGI_AZEL_GENERATED_ROOT}/a5_sandWorm_native.h" CONTENT "${worm_header}" @ONLY)
  string(REPLACE "#include \"a5_sandWorm.h\"" "#include \"a5_sandWorm_native.h\"" source_text "${source_text}")
  set(source_text "#include \"lagi/native_task_disposal.h\"\n#include \"lagi/garil_story_worm.h\"\n#include \"lagi/field_particle_follow.h\"\n${source_text}")
  set(worm_particles_anchor "// 0605f734")
  string(FIND "${source_text}" "${worm_particles_anchor}" worm_particles_found)
  if(worm_particles_found LESS 0)
   message(FATAL_ERROR "Native shared worm particle producer boundary changed")
  endif()
  string(REPLACE "${worm_particles_anchor}" "#include \"lagi_garil_worm_particles.inc\"\n\n${worm_particles_anchor}" source_text "${source_text}")
  set(worm_body_anchor "    pThis->m58_body = pBody;")
  string(FIND "${source_text}" "${worm_body_anchor}" worm_body_found)
  if(worm_body_found LESS 0)
   message(FATAL_ERROR "Native environmental worm body binding changed")
  endif()
  string(REPLACE "${worm_body_anchor}" "${worm_body_anchor}\n    pThis->lagiBodyOwner.reset(pBody);" source_text "${source_text}")
  set(worm_create_anchor "    sA5SandWorm* pThis = createSubTask<sA5SandWorm>(parent, &td);")
  string(FIND "${source_text}" "${worm_create_anchor}" worm_create_found)
  if(worm_create_found LESS 0)
   message(FATAL_ERROR "Native environmental worm task creation boundary changed")
  endif()
  string(REPLACE "${worm_create_anchor}" "${worm_create_anchor}\n    if(pThis)lagi::tasks::register_work_area_disposer(pThis,[](void* area){delete static_cast<sA5SandWorm*>(area);});" source_text "${source_text}")
  set(worm_sand_stub "Unimplemented(); // a5_sandWorm_spawnSegmentSand(pThis, &pPart->m4_worldPosition)")
  set(worm_debris_stub "Unimplemented(); // a5_sandWorm_spawnSegmentDebris(pThis, &pPart->m4_worldPosition)")
  foreach(worm_stub IN ITEMS worm_sand_stub worm_debris_stub)
   string(FIND "${source_text}" "${${worm_stub}}" worm_stub_found)
   if(worm_stub_found LESS 0)
    message(FATAL_ERROR "Native environmental worm effect boundary changed: ${worm_stub}")
   endif()
  endforeach()
  # Native environmental loop stops after its first emission; the story loop does not.
  string(REPLACE "${worm_sand_stub}" "lagiSpawnA5WormSegmentSand(&pPart->m4_worldPosition);" source_text "${source_text}")
  string(REPLACE "${worm_debris_stub}" "lagiSpawnA5WormSegmentDebris(pThis->lagiBodyOwner,i);" source_text "${source_text}")
  string(REPLACE "static void a5_sandWorm_spawnBreachSand(sA5SandWorm* /*pThis*/, sVec3_FP* pPos)" "void lagiSpawnA5WormBreachSand(sVec3_FP* pPos)" source_text "${source_text}")
  string(REPLACE "a5_sandWorm_spawnBreachSand(pThis, &pThis->m40_renderPosition);" "lagiSpawnA5WormBreachSand(&pThis->m40_renderPosition);" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_sandParticlePool.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(wind_export_anchor "// 06058f48")
  string(FIND "${source_text}" "${wind_export_anchor}" wind_export_found)
  if(wind_export_found LESS 0)
   message(FATAL_ERROR "Original A5 particle wind service boundary changed")
  endif()
  string(REPLACE "${wind_export_anchor}" "void lagiApplyA5WindToParticle(sVec3_FP* p) { a5SandParticle_ClampPosition(p); }\n\n${wind_export_anchor}" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/field_a5/a5_proximityAlertTask.cpp" AND LAGI_BATTLE_NATIVE_BUILD)
  set(source_text "#include \"lagi/garil_story_worm.h\"\n${source_text}")
  string(REPLACE "    Unimplemented();\n    (void)pParent; (void)dataAddr;\n    return nullptr;" "    return lagiCreateA5StoryWorm(pParent,gFLD_A5->getSaturnPtr(dataAddr));" source_text "${source_text}")
  string(REPLACE "    Unimplemented();\n    (void)pNpc; (void)nameTableAddr; (void)yThreshold; (void)bitIndex;" "    lagiTrackA5StoryWorm(pNpc,gFLD_A5->getSaturnPtr(nameTableAddr),yThreshold,bitIndex);" source_text "${source_text}")
  string(REPLACE "u32 callbackAddr, u32 arg)" "u32 callbackAddr, sVec3_FP* arg)" source_text "${source_text}")
  string(REPLACE "    Unimplemented();\n    (void)pTask; (void)cameraDataAddr; (void)callbackAddr; (void)arg;" "    lagiStartA5StoryWormCamera(pTask,gFLD_A5->getSaturnPtr(cameraDataAddr),callbackAddr,arg);" source_text "${source_text}")
  string(REPLACE "        a5_createNpcTracker_06067ee2(pNpc," "        if (!pNpc) return;\n        a5_createNpcTracker_06067ee2(pNpc," source_text "${source_text}")
  string(REPLACE "\n    a5_createNpcTracker_06067ee2(pNpc," "\n    if (!pNpc) return;\n    a5_createNpcTracker_06067ee2(pNpc," source_text "${source_text}")
  string(REPLACE "(u32)((u8*)pNpc + 0x14)" "lagiA5StoryWormCameraAnchor(pNpc)" source_text "${source_text}")
  string(REPLACE "        Unimplemented();\n        //a5_startProximityCamera_0606f9e4" "        a5_startProximityCamera_0606f9e4" source_text "${source_text}")
  string(REPLACE "    Unimplemented();\n    //a5_startProximityCamera_0606f9e4" "    a5_startProximityCamera_0606f9e4" source_text "${source_text}")
 elseif(relative_path STREQUAL "battle/particleEffect.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiParticleAudit.cmake")
  lagi_adapt_particle_audit("${source_text}" source_text)
 elseif(relative_path STREQUAL "field/fieldCutsceneTask3.cpp")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LagiFieldCameraAudit.cmake")
  lagi_adapt_camera_audit("${source_text}" source_text)
  # FLD_A5 060723A8..B6 integrates the authored orbit radius each tick.
  set(orbit_radius_anchor "        pThis->m1C += pThis->m3C;")
  string(FIND "${source_text}" "${orbit_radius_anchor}" orbit_radius_found)
  if(orbit_radius_found LESS 0)
   message(FATAL_ERROR "Shared orbit-camera radius boundary changed")
  endif()
  string(REPLACE "${orbit_radius_anchor}" "${orbit_radius_anchor}\n        pThis->m28 += pThis->m48;" source_text "${source_text}")
 elseif(relative_path STREQUAL "field/fieldCutsceneTask2.cpp")
  # Original A5 06071BF6..C2C uses authored roll endpoints, not task
  # state/index; 06071D10 writes camera+0x14 (rotation Z), never yaw.
  set(camera_roll_step_old [=[    m5C = intDivide(m40, fixedPoint(m38 - m34).normalized());]=])
  set(camera_roll_step_new [=[    m5C = intDivide(m40, fixedPoint(m3C->m38 - m3C->m34).normalized());]=])
  set(camera_roll_axis_old [=[        getFieldCameraStatus()->mC_rotation[1] = pThis->m20;]=])
  set(camera_roll_axis_new [=[        getFieldCameraStatus()->mC_rotation[2] = pThis->m20;]=])
  foreach(camera_roll_boundary IN ITEMS camera_roll_step camera_roll_axis)
   string(FIND "${source_text}" "${${camera_roll_boundary}_old}" camera_roll_found)
   if(camera_roll_found LESS 0)
    message(FATAL_ERROR "Shared cutscene roll boundary changed: ${camera_roll_boundary}")
   endif()
   string(REPLACE "${${camera_roll_boundary}_old}" "${${camera_roll_boundary}_new}" source_text "${source_text}")
  endforeach()
  # Original A5 06071D1A..D4C: add the LIVE tracked actor position to
  # the interpolated relative target. The upstream moving-target arm asserts.
  set(camera_tracking_old [=[        if (pThis->m24)
        {
            //0606A12C
            assert(0);
        }]=])
  string(FIND "${source_text}" "${camera_tracking_old}" camera_tracking_found)
  if(camera_tracking_found LESS 0)
   message(FATAL_ERROR "Shared cutscene moving-target boundary changed")
  endif()
  string(REPLACE "${camera_tracking_old}" [=[        if (pThis->m24)
        {
            pThis->m14 = pThis->m28 + *pThis->m24;
        }]=] source_text "${source_text}")
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_excavation_camera_cut.inc" excavation_camera_cut)
  set(camera_cut_anchor "        endCutsceneTask(pThis);")
  string(FIND "${source_text}" "${camera_cut_anchor}" camera_cut_found)
  if(camera_cut_found LESS 0)
   message(FATAL_ERROR "Excavation camera completion boundary changed")
  endif()
  string(REPLACE "void s_cutsceneTask2::Update(s_cutsceneTask2* pThis)" "${excavation_camera_cut}\nvoid s_cutsceneTask2::Update(s_cutsceneTask2* pThis)" source_text "${source_text}")
  string(REPLACE "${camera_cut_anchor}"
   "        static unsigned timelineBudget=16;\n        if(timelineBudget){--timelineBudget;lagi::platform::logging::writef(\"[FieldExitTimeline] event=cameraEnd frames=%d flags=%u fadeStopped=%d field=%d sub=%d\\n\",int(pThis->m60),unsigned(pThis->m0),int(g_fadeControls.m0_fade0.m20_stopped),int(getFieldTaskPtr()->m2C_currentFieldIndex),int(getFieldTaskPtr()->m2E_currentSubFieldIndex));}\n        lagiCutCompletedExcavationCamera();\n${camera_cut_anchor}"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/townCutscene.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_town_palette_track.inc")
  string(APPEND source_text "\n#include \"lagi_town_palette_track.inc\"\n")
  set(epk_cinematic_tick "void sCutsceneTask::Draw(sCutsceneTask* pThis)\n{")
  string(FIND "${source_text}" "${epk_cinematic_tick}" epk_cinematic_tick_found)
  if(epk_cinematic_tick_found LESS 0)
   message(FATAL_ERROR "EPK cinematic keep-awake boundary changed")
  endif()
  set(source_text "#include \"lagi/azel_movie_runtime_hooks.h\"\n${source_text}")
  string(REPLACE "${epk_cinematic_tick}" "${epk_cinematic_tick}\n    if(npcData0.mF0==0)lagiAzelCinematicKeepAwake();" source_text "${source_text}")
  set(source_text "#include \"lagi/cutscene_audio.h\"\n${source_text}")
  set(epk_actor_draw "    static void Draw(sCutsceneCommandDefaultTask* pThis)\n    {\n        pushCurrentMatrix();\n        pThis->m8.m18_drawFunction(&pThis->m8);\n        popMatrix();\n    }")
  string(FIND "${source_text}" "${epk_actor_draw}" epk_actor_found)
  if(epk_actor_found LESS 0)
   message(FATAL_ERROR "Native EPK actor draw boundary changed")
  endif()
  string(REPLACE "${epk_actor_draw}" [=[    static void Draw(sCutsceneCommandDefaultTask* pThis)
    {
        lagi::azel_bridge::begin_view_relative_submission_scope();
        pushCurrentMatrix();
        const unsigned before = lagi::azel_bridge::submission_count();
        pThis->m8.m18_drawFunction(&pThis->m8);
        popMatrix();
        lagi::azel_bridge::end_view_relative_submission_scope();
        if (pThis->lagiDrawReports < 2) {
            ++pThis->lagiDrawReports;
            lagi::platform::logging::writef("[NativeEPKActor] draw=%p bones=%u submissions=%u\n",
                static_cast<void*>(pThis), unsigned(pThis->m8.m12_numBones), lagi::azel_bridge::submission_count()-before);
        }
    }]=] source_text "${source_text}")
  string(REPLACE "    s_3dModel m8;" "    s_3dModel m8;\n    unsigned lagiDrawReports = 0;" source_text "${source_text}")
  set(epk_actor_init "    init3DModelRawData(piVar2, &piVar2->m8, 0, piVar2->m0, modelIndex, 0, pStaticPose, 0, 0);")
  string(FIND "${source_text}" "${epk_actor_init}" epk_actor_init_found)
  if(epk_actor_init_found LESS 0)
   message(FATAL_ERROR "Native EPK actor initialization boundary changed")
  endif()
  string(REPLACE "${epk_actor_init}"
   "${epk_actor_init}\n    lagi::platform::logging::writef(\"[NativeEPKActor] create=%p entity=%u model=%u bones=%u\\n\", static_cast<void*>(piVar2), unsigned(READ_BE_U32(local_r13_28+4)-0x10), unsigned(modelIndex), unsigned(piVar2->m8.m12_numBones));"
   source_text "${source_text}")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_actor.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_actor.cmake")
   lagi_adapt_e021_stream_actor("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_text.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_text.cmake")
   lagi_adapt_e021_stream_text("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_font.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_font.cmake")
   lagi_adapt_e021_stream_font("${source_text}" source_text)
  endif()
  # Generic Vita bring-up for Azel's native in-engine town cutscene subsystem.
  # Azel retains ownership of script ordering, fades, camera commands, entity
  # animation, subtitles and completion. Lagi supplies only disc transport,
  # task allocator semantics, a stable 30 Hz timeline and lifecycle cleanup.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/disc_image.h\"\n#include \"lagi/platform.h\"\n#include \"lagi/lagi_render_bridge.h\"\n#include <algorithm>\n#include <cstdint>\n#include <cstring>"
   source_text "${source_text}")

  # Streamed cameras replace the ordinary town camera during Draw. Capture
  # that authored view at its own boundary before subsequent model submissions.
  string(REPLACE
   "    updateEngineCamera(&cameraProperties2, local_10, local_18);"
   "    updateEngineCamera(&cameraProperties2, local_10, local_18);\n    lagi::azel_bridge::capture_native_scene_view_matrix();"
   source_text "${source_text}")

  # Replace desktop FILE* access with the mounted ISO9660 random-access layer.
  string(REPLACE
   [=[GfsHn GFS_Open(const std::string& name)
{
    GfsHn temp;
    temp.fHandle = fopen(name.c_str(), "rb");
    return temp;
}]=]
   [=[struct LagiGfsHandle
{
    lagi::disc::FileHandle file;
    std::uint64_t offset = 0;
};

static LagiGfsHandle* lagiGfsHandle(GfsHn handle)
{
    return reinterpret_cast<LagiGfsHandle*>(handle.fHandle);
}

GfsHn GFS_Open(const std::string& name)
{
    GfsHn temp{};
    auto* handle = new LagiGfsHandle{};
    if (!lagi::disc::open_file(name.c_str(), handle->file))
    {
        lagi::platform::logging::writef(
            "[AzelCutscene] missing stream file: %s\n", name.c_str());
        delete handle;
        return temp;
    }

    temp.fHandle = reinterpret_cast<FILE*>(handle);
    lagi::platform::logging::writef(
        "[AzelCutscene] opened %s (%u bytes) from mounted disc\n",
        name.c_str(), static_cast<unsigned>(handle->file.size));
    return temp;
}]=]
   source_text "${source_text}")

  string(REPLACE
   [=[void GFS_GetFileSize(GfsHn handle, s32* sectorSize, s32* numSector, s32* lastSize)
{
    u32 position = ftell(handle.fHandle);

    fseek(handle.fHandle, 0, SEEK_END);
    u32 size = ftell(handle.fHandle);

    fseek(handle.fHandle, position, SEEK_SET);

    *sectorSize = 0x800;
    *numSector = size / 0x800;
    *lastSize = size - (*numSector * 0x800);
}]=]
   [=[void GFS_GetFileSize(GfsHn handle, s32* sectorSize, s32* numSector, s32* lastSize)
{
    const LagiGfsHandle* stream = lagiGfsHandle(handle);
    const u32 size = stream ? stream->file.size : 0;
    *sectorSize = 0x800;
    *numSector = static_cast<s32>((size + 0x7ffu) / 0x800u);
    *lastSize = *numSector
        ? static_cast<s32>(size - static_cast<u32>(*numSector - 1) * 0x800u)
        : 0;
}]=]
   source_text "${source_text}")

  string(REPLACE
   [=[s32 GFS_NwFread(GfsHn handle, s32 numSectors, u8* buffer, s32 bufferSize)
{
    gNumSectors = numSectors;
    assert(bufferSize >= numSectors * 0x800);
    numReadBytes = numSectors * 0x800;
    return fread(buffer, numSectors, 0x800, handle.fHandle);
}]=]
   [=[s32 GFS_NwFread(GfsHn handle, s32 numSectors, u8* buffer, s32 bufferSize)
{
    LagiGfsHandle* stream = lagiGfsHandle(handle);
    const s32 requestBytes = numSectors * 0x800;
    gNumSectors = numSectors;
    assert(bufferSize >= requestBytes);
    if (!stream || !buffer || requestBytes < 0)
        return -1;

    const std::uint64_t size = stream->file.size;
    const std::uint64_t remaining =
        stream->offset < size ? size - stream->offset : 0;
    const std::size_t available = static_cast<std::size_t>(
        std::min<std::uint64_t>(
            remaining, static_cast<std::uint64_t>(requestBytes)));

    if (available &&
        !lagi::disc::read_file_at(
            stream->file, stream->offset, buffer, available))
        return -1;

    if (available < static_cast<std::size_t>(requestBytes))
        std::memset(
            buffer + available, 0,
            static_cast<std::size_t>(requestBytes) - available);

    stream->offset += static_cast<std::uint64_t>(requestBytes);
    numReadBytes = requestBytes;
    return numSectors;
}]=]
   source_text "${source_text}")

  # The Saturn work-area allocator clears task memory before Init. Recreate
  # that contract explicitly and reserve the stream's 0x8000-byte PCM scratch
  # area alongside the 0x20000-byte command ring buffer.
  string(REPLACE
   [=[void sCutsceneTask::Init(sCutsceneTask* pThis, s32 arg)
{
    pThis->m1D4 = dramAllocate(0x20000);

    sStreamingParams streamingParams;
    streamingParams.m0_streamingFile = &pThis->m4;
    streamingParams.m4_streamingFileSize = sizeof(pThis->m4);
    streamingParams.m8_buffer = pThis->m1D4;
    streamingParams.mC_bufferSize = 0x20000;
    streamingParams.m10_audioBuffer = nullptr;//TODO: figure this out
    streamingParams.m14_audioBufferSize = 0x8000;

    std::string streamFileName = readSaturnString(sSaturnPtr::createFromRaw(arg, gCurrentTownOverlay));
    findMandatoryFileOnDisc(streamFileName.c_str());
    pThis->m0 = openFileForStreaming(&streamingParams, streamFileName);

}]=]
   [=[void sCutsceneTask::Init(sCutsceneTask* pThis, s32 arg)
{
    pThis->m0 = nullptr;
    pThis->m4 = sStreamingFile{};
    pThis->m1D4 = dramAllocate(0x28000);
    if (!pThis->m1D4)
    {
        lagi::platform::logging::writef("[AzelCutscene] stream allocation failed\n");
        pThis->m4.m28.m0 = -1;
        pThis->m0 = &pThis->m4;
        return;
    }

    sStreamingParams streamingParams{};
    streamingParams.m0_streamingFile = &pThis->m4;
    streamingParams.m4_streamingFileSize = sizeof(pThis->m4);
    streamingParams.m8_buffer = pThis->m1D4;
    streamingParams.mC_bufferSize = 0x20000;
    streamingParams.m10_audioBuffer = pThis->m1D4 + 0x20000;
    streamingParams.m14_audioBufferSize = 0x8000;

    std::string streamFileName =
        readSaturnString(sSaturnPtr::createFromRaw(arg, gCurrentTownOverlay));
    lagi::platform::logging::writef(
        "[AzelCutscene] request %s arg=%08X\n",
        streamFileName.c_str(), static_cast<unsigned>(arg));

    pThis->m0 = openFileForStreaming(&streamingParams, streamFileName);
    if (!pThis->m0)
    {
        lagi::platform::logging::writef(
            "[AzelCutscene] open failed: %s\n", streamFileName.c_str());
        pThis->m4.m28.m0 = -1;
        pThis->m0 = &pThis->m4;
    }
}]=]
   source_text "${source_text}")

  # Town dialogue voice files are headerless, big-endian, mono 16-bit PCM.
  # They use the same 22.05 kHz rate as Azel's battle voice task (18 kHz on
  # Disc 4). Keep the authored town task and wait/delete lifecycle, but mark
  # these streams so Draw feeds raw samples instead of interpreting them as
  # EPK command packets.
  set(town_raw_pcm_open [=[    if (!pThis->m0)
    {
        lagi::platform::logging::writef(
            "[AzelCutscene] open failed: %s\n", streamFileName.c_str());
        pThis->m4.m28.m0 = -1;
        pThis->m0 = &pThis->m4;
    }]=])
  set(town_raw_pcm_open_marked [=[    if (!pThis->m0)
    {
        lagi::platform::logging::writef(
            "[AzelCutscene] open failed: %s\n", streamFileName.c_str());
        pThis->m4.m28.m0 = -1;
        pThis->m0 = &pThis->m4;
    }
    else if (streamFileName.size() >= 4 &&
             streamFileName.compare(streamFileName.size() - 4, 4, ".PCM") == 0)
    {
        auto* metadata = reinterpret_cast<sPCMStreamMetadata*>(
            pThis->m1D4 + 0x20000);
        *metadata = sPCMStreamMetadata{};
        const u32 sampleRate = azelCdNumber == 3 ? 18000u : 22050u;
        metadata->m0_headerSize = 0;
        metadata->m4_channels = 1;
        metadata->m5_bitDepth = 16;
        metadata->m8_sampleRateFP = sampleRate << 16;
        metadata->mC_frameRate = 60;
        metadata->m10_totalFrames = static_cast<u32>(
            (static_cast<u64>(pThis->m0->m198.m18_fileSize / 2u) * 60u) /
            sampleRate);
        pThis->m0->m194 = metadata;
        pThis->m0->m28.m60 = sampleRate;
        pThis->m0->m28.m70 = pThis->m0->m198.m18_fileSize / 2u;
        lagi::platform::logging::writef(
            "[TownPCM] raw file=%s rate=%u samples=%u frames=%u\n",
            streamFileName.c_str(), sampleRate, pThis->m0->m28.m70,
            metadata->m10_totalFrames);
    }]=])
  string(FIND "${source_text}" "${town_raw_pcm_open}" town_raw_pcm_open_found)
  if(town_raw_pcm_open_found LESS 0)
   message(FATAL_ERROR "Town raw PCM open boundary changed")
  endif()
  string(REPLACE "${town_raw_pcm_open}" "${town_raw_pcm_open_marked}"
   source_text "${source_text}")

  set(town_cutscene_draw_anchor
   "void sCutsceneTask::cutsceneDrawSub0(sCutsceneTask* pThis, s32 r5)")
  string(FIND "${source_text}" "${town_cutscene_draw_anchor}" town_pcm_draw_found)
  if(town_pcm_draw_found LESS 0)
   message(FATAL_ERROR "Town raw PCM draw boundary changed")
  endif()
  string(REPLACE "${town_cutscene_draw_anchor}" [=[static bool lagiIsRawTownPCM(const sStreamingFile* stream)
{
    return stream && stream->m194 ==
        reinterpret_cast<const sPCMStreamMetadata*>(stream->m18_audioBuffer);
}

static void lagiUpdateRawTownPCM(sStreamingFile* stream)
{
    if (!stream || stream->m28.m0 < 0 || stream->m28.m0 == 5)
        return;

    updateStreamingFileRead(stream);
    if (stream->m28.m0 == 2)
        stream->m28.m0 = 3;

    const u32 readableEnd = std::min(
        stream->m28.m24_currentPositionInFile,
        static_cast<u32>(stream->m198.m18_fileSize));
    u32 available = readableEnd > stream->m28.m28
        ? readableEnd - stream->m28.m28 : 0u;
    available &= ~1u;
    if (available)
    {
        const u32 bytes = std::min<u32>(available, 0x4000u);
        const auto* read = stream->m28.m34_pBufferRead;
        const auto* boundary = stream->m28.m38;
        const std::size_t contiguous = std::min<std::size_t>(
            bytes, static_cast<std::size_t>(boundary - read));
        const int result = lagiSubmitCutscenePCM(
            stream, read, bytes, stream->m28.m60, 1, 16,
            stream->m28.m3C, contiguous);
        if (result == 0)
        {
            executeCutsceneCommandsSub0Sub0(stream, bytes);

        }
        else if (result == -2)
        {
            lagi::platform::logging::writef(
                "[TownPCM] invalid raw stream consumed=%u bytes=%u\n",
                stream->m28.m28, bytes);
            stream->m28.m0 = -1;
        }
    }

    // Playback progress excludes frames still owned by the audio queue.
    const u32 submitted=stream->m28.m28/2u;
    const u32 queued=std::min(submitted,lagiCutscenePCMQueued(stream));
    stream->m28.m84_frameIndex=static_cast<u32>(
        (static_cast<u64>(submitted-queued)*60u)/stream->m28.m60);

    if (stream->m28.m28 >= stream->m198.m18_fileSize &&
        lagiCutscenePCMQueued(stream) == 0)
    {
        stream->m28.m84_frameIndex = stream->m194->m10_totalFrames;
        stream->m28.m0 = 5;
    }
}

void sCutsceneTask::cutsceneDrawSub0(sCutsceneTask* pThis, s32 r5)]=]
   source_text "${source_text}")
  string(REPLACE
   "    updateCutsceneStreaming(pThis->m0);"
   [=[    if (lagiIsRawTownPCM(pThis->m0))
        lagiUpdateRawTownPCM(pThis->m0);
    else
        updateCutsceneStreaming(pThis->m0);]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "TownPCM.*raw file" OR
     NOT source_text MATCHES "lagiUpdateRawTownPCM")
   message(FATAL_ERROR "Town raw PCM bridge did not apply")
  endif()

  # Battle/field sPCMVoiceTask uses the same raw mono BE16 queue as town PCM.
  set(raw_pcm_desktop_anchor "        // SoLoud playback (replaces Saturn SCSP streaming via PcmS/FUN_0600dedc/FUN_0600df52)")
  string(FIND "${source_text}" "${raw_pcm_desktop_anchor}" raw_pcm_desktop_begin)
  string(FIND "${source_text}" "// 06036224" raw_pcm_desktop_end)
  if(raw_pcm_desktop_begin LESS 0 OR raw_pcm_desktop_end LESS raw_pcm_desktop_begin)
   message(FATAL_ERROR "Shared raw PCM voice bridge boundaries changed")
  endif()
  string(SUBSTRING "${source_text}" 0 ${raw_pcm_desktop_begin} raw_pcm_prefix)
  string(SUBSTRING "${source_text}" ${raw_pcm_desktop_end} -1 raw_pcm_suffix)
  set(source_text "${raw_pcm_prefix}    }\n    return psVar1;\n}\n\nstatic void lagiUpdateRawTownPCM(sStreamingFile*);\nvoid drawPCMDebugDisplay(sStreamingFile* stream)\n{\n    lagiUpdateRawTownPCM(stream);\n}\n\n${raw_pcm_suffix}")

  # Azel owns stream completion. Stop the Vita PCM service before its teardown.
  set(town_stream_cleanup "    executeCutsceneCommandsSub2(pStreamingFile);")
  string(FIND "${source_text}" "${town_stream_cleanup}" town_stream_cleanup_found)
  if(town_stream_cleanup_found LESS 0)
   message(FATAL_ERROR "Town stream completion boundary changed")
  endif()
  string(REPLACE "${town_stream_cleanup}"
   "    lagiStopCutscenePCM(pStreamingFile);\n${town_stream_cleanup}"
   source_text "${source_text}")

  # Preserve all four bytes of a wrapped command header. The reconstructed
  # U16 write corrupts a U32 packet length/opcode at command-ring rollover.
  string(REPLACE
   "WRITE_BE_U16(puVar3, READ_BE_U32(puVar4));"
   "WRITE_BE_U32(puVar3, READ_BE_U32(puVar4)); // LAGI_STREAM_HEADER_U32"
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_STREAM_HEADER_U32")
   message(FATAL_ERROR "Cutscene command-ring header correction did not apply")
  endif()

  # The host s_fileBundle is a C++ wrapper, separate from its DRAM payload.
  # Saturn teardown must release the raw allocation and delete the wrapper.
  string(REPLACE
   "            dramFree((u8*)pThis->m0);"
   "            dramFree(pThis->m0->getRawBuffer());\n            delete pThis->m0;\n            pThis->m0 = nullptr;"
   source_text "${source_text}")
  string(REPLACE
   "            vdp1Free((u8*)pThis->m4);"
   "            vdp1Free((u8*)pThis->m4);\n            pThis->m4 = nullptr;"
   source_text "${source_text}")

  # Correct the model-bundle base used by streamed entities as well as their
  # hierarchy. Otherwise get3DModel() patches texture addresses from zero.
  string(REPLACE
   "        //patchFilePointers(iVar4->getRawBuffer(), uVar3);"
   "        piVar2->m0->setPatchFilePointers(uVar3);"
   source_text "${source_text}")
  string(REPLACE
   "    pHierarchy->patchFilePointers(piVar2->m4->m4_vdp1Memory);"
   "    // The bundle patches each hierarchy model once at its native VRAM base."
   source_text "${source_text}")
  # Sector reads contain zero padding beyond EOF. Never expose that padding
  # to the packet parser: a zero length otherwise repeats forever in shipping
  # builds, where the unknown-opcode assert cannot stop the loop.
  string(REPLACE
   "        u32 uVar2 = (psParm1->m28).m24_currentPositionInFile - (psParm1->m28).m28;"
   [=[        const u32 readableEnd = std::min(
            psParm1->m28.m24_currentPositionInFile,
            static_cast<u32>(psParm1->m198.m18_fileSize));
        u32 uVar2 = readableEnd > psParm1->m28.m28
            ? readableEnd - psParm1->m28.m28 : 0u; // LAGI_STREAM_EOF_BOUND]=]
   source_text "${source_text}")
  string(REPLACE
   "        if ((int)uVar2 < READ_BE_U32((psParm1->m28).m34_pBufferRead)) {"
   [=[        cutsceneFillCommandBuffer(psParm1, psParm1->m28.m34_pBufferRead);
        const u32 packetSize = READ_BE_U32(psParm1->m28.m34_pBufferRead);
        if (packetSize < 0x10u || (packetSize & 3u) != 0u ||
            packetSize > psParm1->m4_bufferSize - psParm1->m28.m44_headerSize)
        {
            lagi::platform::logging::writef(
                "[AzelCutscene] invalid packet size=%u consumed=%u read=%u frame=%u\n",
                packetSize, psParm1->m28.m28, readableEnd,
                psParm1->m28.m84_frameIndex);
            psParm1->m28.m0 = -1;
            return;
        }
        if (uVar2 < packetSize) {]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "LAGI_STREAM_EOF_BOUND")
   message(FATAL_ERROR "Cutscene EOF bound did not apply")
  endif()
  # Keep entity registration safe during failed/tearing-down streams.
  string(REPLACE
   "void setupCutsceneDragonSub0(sStreamingFile* r4, u32 index, u32 param_3, p_workArea param_4, s_3dModel* pModel)\n{\n    if (index < 0x11)"
   "void setupCutsceneDragonSub0(sStreamingFile* r4, u32 index, u32 param_3, p_workArea param_4, s_3dModel* pModel)\n{\n    if (!r4) return;\n    if (index < 0x11)"
   source_text "${source_text}")

  string(REPLACE
   [=[s32 scriptFunction_605861eSub0Sub0(sStreamingFile* r4)
{
    return r4->m28.m0;
}]=]
   [=[s32 scriptFunction_605861eSub0Sub0(sStreamingFile* r4)
{
    return r4 ? r4->m28.m0 : -1;
}]=]
   source_text "${source_text}")

  # Upstream reconstruction still has Saturn timer/audio service stubs. Use the
  # actual stream frame-rate against Lagi's 30 Hz game tick so Azel's command
  # timeline, camera, subtitles and animation remain data-driven.
  string(REPLACE
   [=[void syncCutsceneTimer(sStreamingFile* psParm1)
{
    Unimplemented();
}]=]
   [=[void syncCutsceneTimer(sStreamingFile* psParm1)
{
    if (!psParm1 || psParm1->m28.m0 != 4 || pauseEngine[0])
        return;

    const u32 frameRate =
        (psParm1->m194 && psParm1->m194->mC_frameRate)
            ? psParm1->m194->mC_frameRate : 60u;

    if ((psParm1->m28.m84_frameIndex % 120u) < (frameRate + 29u) / 30u)
        lagi::platform::logging::writef(
            "[AzelCutscene] timeline state=%d frame=%u total=%u commandFrame=%u consumed=%u read=%u\n",
            psParm1->m28.m0, psParm1->m28.m84_frameIndex,
            psParm1->m194 ? psParm1->m194->m10_totalFrames : 0u,
            psParm1->m28.m88, psParm1->m28.m28,
            psParm1->m28.m24_currentPositionInFile);
    psParm1->m28.m7C += frameRate;
    while (psParm1->m28.m7C >= 30u)
    {
        ++psParm1->m28.m84_frameIndex;
        psParm1->m28.m7C -= 30u;
    }
}]=]
   source_text "${source_text}")

  if(LAGI_BATTLE_NATIVE_BUILD)
   lagi_adapt_e021_stream_clock("${source_text}" source_text)
  endif()

  string(REPLACE
   [=[            if ((psParm1->m28).m8 == 0) {
                Unimplemented();

                // hack!
                (psParm1->m28).m84_frameIndex+=2;
                //assert(0);
                /*
]=]
   [=[            if ((psParm1->m28).m8 == 0) {
                /*
]=]
   source_text "${source_text}")

  # These Saturn-side hooks do not own sequencing. Keep them benign while the
  # native Azel parser advances commands and the Vita timeline drives frames.
  string(REPLACE
   [=[void cutsceneCommand0Sub1(sStreamingFile* param_1)
{
    assert(0);
}]=]
   [=[void cutsceneCommand0Sub1(sStreamingFile*)
{
}]=]
   source_text "${source_text}")

  string(REPLACE
   [=[s32 cutsceneCommand1(sStreamingFile* param_1)
{
    Unimplemented();
    return 0;
}]=]
   [=[s32 cutsceneCommand1(sStreamingFile* stream)
{
    // Native 0600ED20: sixteen-byte packet header followed by planar PCM.
    const auto* packet=stream->m28.m34_pBufferRead;
    const u32 size=READ_BE_U32(packet);
    if(size<16 || !stream->m194)return -1;
    const auto* metadata=stream->m194;
    const auto* payload=packet+16;
    const auto* boundary=stream->m28.m38;
    if(payload>=boundary)payload=stream->m28.m3C+(payload-boundary);
    const auto contiguous=std::min<size_t>(size-16,boundary-payload);
    const int result=lagiSubmitCutscenePCM(stream,payload,size-16,
        metadata->m8_sampleRateFP>>16,metadata->m4_channels,metadata->m5_bitDepth,
        stream->m28.m3C,contiguous);
    if(result==-2) {
        lagi::platform::logging::writef("[EPKAudio] invalid packet/format bytes=%u\n",size);
        stopPCMStreaming(stream);
        return -1;
    }
    return result; // busy keeps Azel's packet at the read cursor for retry
}]=]
   source_text "${source_text}")

  string(REPLACE
   [=[void pauseCutscene(sStreamingFile* r4, s32 r5)
{
    Unimplemented();
}]=]
   [=[void pauseCutscene(sStreamingFile* stream, s32 paused)
{
    lagiPauseCutscenePCM(stream,paused!=0);
}]=]
   source_text "${source_text}")

  string(REPLACE
   [=[
    Unimplemented();
}

void pauseCutscene]=]
   [=[
}

void pauseCutscene]=]
   source_text "${source_text}")

  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_close.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_close.cmake")
  lagi_adapt_native_gfs_close("${source_text}" source_text)
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   lagi_adapt_e021_playback("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e021_stream_close.inc")
   lagi_adapt_e021_stream_close("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_header.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_stream_header.cmake")
   lagi_adapt_e021_stream_header("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_actor_admission.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_actor_admission.cmake")
   lagi_adapt_e021_actor_admission("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_decoded_cache.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_decoded_cache.cmake")
   lagi_adapt_e021_actor_cache("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_retirement_guard.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_retirement_guard.cmake")
   lagi_adapt_e021_retirement_guard("${source_text}" source_text)
   if(LAGI_E022_BUILD_SERVICES)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_frame_decode.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e022_frame_decode.inc")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_frame_decode.cmake")
    lagi_adapt_e022_frame_decode("${source_text}" source_text)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_stream_hooks.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e022_control.inc" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e022_dragon_task.inc" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e022_stream.inc")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_stream_hooks.cmake")
    lagi_adapt_e022_stream_hooks("${source_text}" source_text)
   endif()
  endif()

  # Validate this generated-source bridge as one unit so future upstream edits
  # fail configuration rather than silently reverting to desktop/stub behavior.
  string(REGEX MATCHALL
   "LagiGfsHandle|stream allocation failed|pauseEngine\\[0\\] already gates"
   lagi_cutscene_bridge_markers "${source_text}")
  list(LENGTH lagi_cutscene_bridge_markers lagi_cutscene_bridge_marker_count)
  if(lagi_cutscene_bridge_marker_count LESS 3)
   message(FATAL_ERROR
    "Native town cutscene bridge did not apply completely; upstream Azel changed")
  endif()
 elseif(relative_path STREQUAL "town/camp/campDragon.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_recovery.inc"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_recovery_effect.inc")
  string(REPLACE "#include \"lightSetup.h\""
   "#include \"lightSetup.h\"\n#include \"lagi/camp_recovery.h\"" source_text "${source_text}")
  string(REPLACE "    //size: 0x624"
   "    lagi::camp::recovery::Sequence lagiRecoverySequence;\n    lagi::camp::recovery::RecoveryLight lagiRecoveryLight;\n    //size: 0x624" source_text "${source_text}")
  set(camp_recovery_start_old "    pThis->m28 = 0x28;\n    pThis->m3C = 0;")
  string(FIND "${source_text}" "${camp_recovery_start_old}" camp_recovery_start_found)
  if(camp_recovery_start_found LESS 0)
   message(FATAL_ERROR "Camp recovery setup anchor changed")
  endif()
  string(REPLACE "${camp_recovery_start_old}"
   "    pThis->lagiRecoverySequence = {}; // Native+2C/+30, not sound count/head pitch"
   source_text "${source_text}")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_recovery.inc" camp_recovery_adapter)
  set(camp_recovery_stub "static s32 sCampDragon_handlePetting(sCampDragon* pThis) {\n    Unimplemented(); // petting interaction continue\n    return 0;\n}")
  string(FIND "${source_text}" "${camp_recovery_stub}" camp_recovery_stub_found)
  if(camp_recovery_stub_found LESS 0)
   message(FATAL_ERROR "Camp recovery continuation anchor changed")
  endif()
  string(REPLACE "${camp_recovery_stub}"
   "${camp_recovery_adapter}\nstatic s32 sCampDragon_handlePetting(sCampDragon* pThis) { return lagiCampRecoveryUpdate(pThis); }"
   source_text "${source_text}")
  set(camp_feeding_stub "static s32 sCampDragon_handleFeeding(sCampDragon* pThis) {\n    Unimplemented(); // feeding interaction continue\n    return 0;\n}")
  string(FIND "${source_text}" "${camp_feeding_stub}" camp_feeding_stub_found)
  if(camp_feeding_stub_found LESS 0)
   message(FATAL_ERROR "Camp feeding continuation anchor changed")
  endif()
  string(REPLACE "${camp_feeding_stub}"
   "static s32 sCampDragon_handleFeeding(sCampDragon* pThis) { return lagiCampFeedingUpdate(pThis); }"
   source_text "${source_text}")
  set(camp_feeding_start_old "static s32 sCampDragon_handleFeedingStart(sCampDragon* pThis) {\n    pThis->m12_eventFlag = 0;\n    pThis->m3C = 0;")
  string(FIND "${source_text}" "${camp_feeding_start_old}" camp_feeding_start_found)
  if(camp_feeding_start_found LESS 0)
   message(FATAL_ERROR "Camp feeding setup anchor changed")
  endif()
  string(REPLACE "${camp_feeding_start_old}"
   "static s32 sCampDragon_handleFeedingStart(sCampDragon* pThis) {\n    pThis->m12_eventFlag = 0;\n    pThis->lagiRecoverySequence.phase = 0;"
   source_text "${source_text}")
  # Native mode1..6 use +2C/+30 for interaction timing/phases. Keep +28
  # animation sound count and +3C head pitch intact outside this exact block.
  string(FIND "${source_text}" "void sCampDragon_UpdateMode1(sCampDragon* pThis)" camp_modes_start)
  string(FIND "${source_text}" "static s32 signExtend28(s32 value)" camp_modes_end)
  if(camp_modes_start LESS 0 OR camp_modes_end LESS camp_modes_start)
   message(FATAL_ERROR "Camp interaction mode boundaries changed")
  endif()
  math(EXPR camp_modes_length "${camp_modes_end}-${camp_modes_start}")
  string(SUBSTRING "${source_text}" ${camp_modes_start} ${camp_modes_length} camp_modes_old)
  string(REPLACE "pThis->m28" "pThis->lagiRecoverySequence.timer" camp_modes_new "${camp_modes_old}")
  string(REPLACE "pThis->m3C" "pThis->lagiRecoverySequence.phase" camp_modes_new "${camp_modes_new}")
  string(REPLACE "${camp_modes_old}" "${camp_modes_new}" source_text "${source_text}")
  # Native Init06055492 loads a LONG index at entity+20. Reading its high
  # halfword registers the dragon in Edge's slot0 instead of authored slot9.
  set(camp_dragon_slot_old "npcData0.m70_npcPointerArray[readSaturnU16(arg + 0x20)].workArea = pThis;")
  string(FIND "${source_text}" "${camp_dragon_slot_old}" camp_dragon_slot_found)
  if(camp_dragon_slot_found LESS 0)
   message(FATAL_ERROR "Camp dragon registry initializer changed")
  endif()
  string(REPLACE "${camp_dragon_slot_old}"
   "npcData0.m70_npcPointerArray[readSaturnS32(arg + 0x20)].workArea = pThis;"
   source_text "${source_text}")
  # The native +E8 Edge position is a typed member after host base metadata.
  string(REPLACE "#include \"town/town.h\""
   "#include \"town/town.h\"\n#include \"town/townEdge.h\""
   source_text "${source_text}")
  set(camp_edge_position_old "sVec3_FP& edgePos = *(sVec3_FP*)((u8*)npcData0.m70_npcPointerArray[0].workArea + 0xE8);")
  string(FIND "${source_text}" "${camp_edge_position_old}" camp_edge_position_found)
  if(camp_edge_position_found LESS 0)
   message(FATAL_ERROR "Camp dragon Edge heading producer changed")
  endif()
  string(REPLACE "${camp_edge_position_old}"
   "const sVec3_FP& edgePos = static_cast<sEdgeTask*>(npcData0.m70_npcPointerArray[0].workArea)->mE8.m0_position;"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/camp/twn_camp.cpp")
  # Log once per camp entry and per authored NPC creation, not per frame.
  # The generated Azel source no longer contains its original PDS.h include.
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  string(REPLACE "    gTWN_CAMP->makeCurrent();"
   "    gTWN_CAMP->makeCurrent();\n    lagi::platform::logging::writef(\"[CampSetup] entry=%u setups=%u rider1=%u rider2=%u metGash=%u gashStory39=%u gashBlock40=%u expectedRegister=%u\\n\", unsigned(arg),unsigned(gTWN_CAMP->mTownSetups.size()), unsigned(mainGameState.gameStats.m2_rider1), unsigned(mainGameState.gameStats.m3_rider2), unsigned(mainGameState.getBit(4*8+5)), unsigned(mainGameState.getBit(39)), unsigned(mainGameState.getBit(40)), unsigned(mainGameState.getBit(39) && !mainGameState.getBit(40)));"
   source_text "${source_text}")
  string(REPLACE "    registerNpcs(gTWN_CAMP->mTownSetups, gTWN_CAMP->getSaturnPtr(0x6057f88), arg);"
   "    registerNpcs(gTWN_CAMP->mTownSetups, gTWN_CAMP->getSaturnPtr(0x6057f88), arg);\n    lagi::platform::logging::writef(\"[CampSetup] register entry=%u script=%08X setupSelection=%d scriptCount=%u\\n\", unsigned(arg), unsigned(npcData0.m104_currentScript.m0_scriptPtr.m_offset),int(npcData0.m5E),unsigned(gTWN_CAMP->mTownSetups.size()));"
   source_text "${source_text}")
  string(REPLACE "for (int i = 0; i < 8; i++)"
   "for (int i = 0; i < 9; i++)" source_text "${source_text}")
  if(NOT source_text MATCHES "for \\(int i = 0; i < 9; i\\+\\+\\)")
   message(FATAL_ERROR "Camp native ninth setup was not retained")
  endif()
  string(REPLACE "#include \"town/town.h\""
   "#include \"town/town.h\"\n#include \"town/townCutscene.h\"\n#include \"mainMenuDebugTasks.h\""
   source_text "${source_text}")
  string(REPLACE "        overlayScriptFunctions.m_zeroArg[0x0606cb54]"
   [=[        overlayScriptFunctions.m_zeroArg[0x0606CC0E] = {&setupAutoWalk, "Camp automatic walk"};
        overlayScriptFunctions.m_zeroArg[0x0606D416] = {&townIsCutsceneDone, "Camp cutscene complete"};
        overlayScriptFunctions.m_zeroArg[0x0606D580] = {&townDeleteCutscene, "Camp close cutscene"};
        overlayScriptFunctions.m_zeroArg[0x0606AECC] = {&setupCameraUpdateForCurrentMode, "Camp restore camera update"};
        overlayScriptFunctions.m_oneArg[0x0606D542] = {&townCreateCutscene, "Camp create cutscene"};
        overlayScriptFunctions.m_zeroArg[0x0606cb54]]=]
   source_text "${source_text}")
  # Camp dragons register a task, not an sNPC. The host proxy stores these
  # pointers separately, so the sNPC accessor returns null for the dragon.
  string(REPLACE "(sTownDragon*)getNpcDataByIndex(npcIndex)"
   "static_cast<sTownDragon*>(getNpcDataByIndexAsTask(npcIndex))"
   source_text "${source_text}")
  string(REPLACE "auto data = getNpcDataByIndex(arg);"
   "auto data = getNpcDataByIndexAsTask(arg);"
   source_text "${source_text}")
  string(REPLACE "sTownDragon* pDragon = (sTownDragon*)data;"
   "sTownDragon* pDragon = static_cast<sTownDragon*>(data);"
   source_text "${source_text}")
  string(REGEX MATCHALL "getNpcDataByIndexAsTask\\(" camp_task_lookups "${source_text}")
  list(LENGTH camp_task_lookups camp_task_lookup_count)
  if(NOT camp_task_lookup_count EQUAL 7)
   message(FATAL_ERROR "Camp dragon task lookup adapter did not apply completely")
  endif()
  string(REPLACE "// Setup camera fixed for camp"
   [=[static s32 lagiCampRecoveryFinished(s32 npcIndex)
{
    auto* dragon = static_cast<sTownDragon*>(getNpcDataByIndexAsTask(npcIndex));
    return dragon->m11_subState < 10;
}

static s32 lagiCampStartFeeding(s32 npcIndex)
{
    auto* dragon = static_cast<sTownDragon*>(getNpcDataByIndexAsTask(npcIndex));
    dragon->m11_subState = 12;
    return 0x11;
}

static s32 lagiCampFeedingFinished(s32 npcIndex)
{
    auto* dragon = static_cast<sTownDragon*>(getNpcDataByIndexAsTask(npcIndex));
    return dragon->m11_subState < 12;
}

static s32 lagiCampRewardPetting()
{
    auto& flags = mainGameState.bitField[0x263];
    if (flags & 0x80) return -128;
    increaseGameResource(0xB, 2);
    flags |= 0x80;
    return static_cast<s8>(flags);
}

static s32 lagiCampRewardInteraction()
{
    auto& flags = mainGameState.bitField[0x262];
    if (flags & 1) return 1;
    increaseGameResource(0xB, 1);
    flags |= 1;
    return static_cast<s8>(flags);
}

static s32 lagiCampFinishInteraction(s32 npcIndex)
{
    auto* dragon = static_cast<sTownDragon*>(getNpcDataByIndexAsTask(npcIndex));
    if (dragon->m11_subState < 9) dragon->m11_subState = 7;
    return lagiCampRewardPetting();
}

static s32 lagiCampUseScriptedPlayerAnimations()
{
    auto* edge = static_cast<sEdgeTask*>(getNpcDataByIndexAsTask(0));
    edge->m30_animationTable = gCurrentTownOverlay->getSaturnPtr(0x0607FA84);
    const s32 flags = edge->mC | 1;
    edge->mC = static_cast<s8>(flags);
    return flags;
}

static s32 lagiCampUseNormalPlayerAnimations()
{
    auto* edge = static_cast<sEdgeTask*>(getNpcDataByIndexAsTask(0));
    edge->m30_animationTable = gCurrentTownOverlay->getSaturnPtr(0x0608015C);
    const s32 flags = edge->mC & 0xFE;
    edge->mC = static_cast<s8>(flags);
    return flags;
}

static s32 lagiCampDisableLookAtDecay(s32 npcIndex)
{
    auto* npc = getNpcDataByIndex(npcIndex);
    const s32 flags = npc->mC | 8;
    npc->mC = static_cast<s8>(flags);
    return flags;
}

static s32 lagiCampEnableLookAtDecay(s32 npcIndex)
{
    auto* npc = getNpcDataByIndex(npcIndex);
    const s32 flags = npc->mC & 0xF7;
    npc->mC = static_cast<s8>(flags);
    return flags;
}

static s32 lagiCampNpcMotionFinished(s32 npcIndex)
{
    return (getNpcDataByIndex(npcIndex)->mC & 6) == 0;
}

static s32 lagiCampRandomChoice(s32 limit)
{
    return static_cast<s32>(performModulo2(static_cast<u32>(limit), randomNumber()));
}

// Setup camera fixed for camp]=]
   source_text "${source_text}")
  string(REPLACE "        overlayScriptFunctions.m_oneArg[0x6056484] = {&scriptFunction_6056484, \"scriptFunction_6056484\"};"
   [=[        overlayScriptFunctions.m_oneArg[0x6056484] = {&scriptFunction_6056484, "scriptFunction_6056484"};
        overlayScriptFunctions.m_oneArg[0x060564B4] = {&lagiCampRecoveryFinished, "Camp recovery finished"};
        overlayScriptFunctions.m_oneArg[0x06056408] = {&lagiCampStartFeeding, "Camp start feeding"};
        overlayScriptFunctions.m_oneArg[0x0605641C] = {&lagiCampFeedingFinished, "Camp feeding finished"};
        overlayScriptFunctions.m_zeroArg[0x060564D6] = {&lagiCampRewardPetting, "Camp petting reward"};
        overlayScriptFunctions.m_zeroArg[0x060564FE] = {&lagiCampRewardInteraction, "Camp interaction reward"};
        overlayScriptFunctions.m_oneArg[0x06056526] = {&lagiCampFinishInteraction, "Camp finish interaction"};
        overlayScriptFunctions.m_zeroArg[0x06071A78] = {&lagiCampUseScriptedPlayerAnimations, "Camp scripted player animations"};
        overlayScriptFunctions.m_zeroArg[0x06071A90] = {&lagiCampUseNormalPlayerAnimations, "Camp normal player animations"};
        overlayScriptFunctions.m_oneArg[0x0607091E] = {&lagiCampDisableLookAtDecay, "Camp disable look-at decay"};
        overlayScriptFunctions.m_oneArg[0x06070932] = {&lagiCampEnableLookAtDecay, "Camp enable look-at decay"};
        overlayScriptFunctions.m_oneArg[0x06070946] = {&lagiCampNpcMotionFinished, "Camp NPC motion finished"};
        overlayScriptFunctions.m_oneArg[0x0606D790] = {&lagiCampRandomChoice, "Camp random choice"};]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "0x060564B4\\] = \\{&lagiCampRecoveryFinished")
   message(FATAL_ERROR "Native Camp recovery wait binding did not apply")
  endif()
  string(PREPEND source_text "#include \"lagi/native_town_npc_script.h\"\n")
  string(REPLACE "        overlayScriptFunctions.m_zeroArg[0x0606cb54]"
   [=[        overlayScriptFunctions.m_threeArg[0x06070198] = {&lagiTownScriptTurnNpcTowardsNpc, "Camp turn NPC toward NPC"};
        overlayScriptFunctions.m_twoArg[0x06070268] = {&lagiTownScriptTurnNpcBack, "Camp restore NPC angle"};
        overlayScriptFunctions.m_threeArg[0x06070560] = {&lagiTownScriptSetNpcAnimation, "Camp NPC animation"};
        overlayScriptFunctions.m_threeArg[0x06070664] = {&lagiTownScriptScheduleNpcAnimation, "Camp queued NPC animation"};
        overlayScriptFunctions.m_zeroArg[0x0606cb54]]=]
   source_text "${source_text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_interactive_actor.inc")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_interactive_actor.inc" camp_interactive_actor)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/include/lagi/native_town_npc_body.h")
  string(APPEND camp_interactive_actor "\n#include \"lagi/native_town_npc_body.h\"\n")
  # CAMP0606F3F0/0606F530/0606F59A/0606FD50/0606FF04 share the NPC
  # representation and active task bodies. Supply Camp's original control map,
  # patrol, idle table and segmented child instead of the translated stubs.
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_camp_npc_controls.inc"
   "${LAGI_AZEL_SOURCE_ROOT}/town/townEdge.cpp")
  # The shared script-wrapper extraction moved to townScript.cpp; the Camp
  # actor generator still independently consumes the original Zoah body.
  set(camp_shared_npc_source "${LAGI_AZEL_SOURCE_ROOT}/town/zoah/twn_zoah.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${camp_shared_npc_source}")
  file(READ "${camp_shared_npc_source}" camp_actor_source)
  string(FIND "${camp_actor_source}" "static void updateZoahNPCSub1(sNPC* pThis)" camp_actor_start)
  string(FIND "${camp_actor_source}" "// Script: create cutscene EPK player" camp_actor_end)
  if(camp_actor_start LESS 0 OR camp_actor_end LESS camp_actor_start)
   message(FATAL_ERROR "Shared Camp actor body boundaries changed")
  endif()
  math(EXPR camp_actor_length "${camp_actor_end}-${camp_actor_start}")
  string(SUBSTRING "${camp_actor_source}" ${camp_actor_start} ${camp_actor_length} camp_actor_source)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_motion.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_motion.cmake")
  lagi_adapt_zoah_npc_motion("${camp_actor_source}" camp_actor_source)
  file(READ "${LAGI_AZEL_SOURCE_ROOT}/town/townEdge.cpp" camp_edge_source)
  string(FIND "${camp_edge_source}" "void updateEdgeSub3Sub0(sEdgeTask* pThis)" camp_idle_start)
  string(FIND "${camp_edge_source}" "void updateEdgeSub3(sEdgeTask* pThis)\n{" camp_idle_end)
  if(camp_idle_start LESS 0 OR camp_idle_end LESS camp_idle_start)
   message(FATAL_ERROR "Native NPC idle selector boundaries changed")
  endif()
  math(EXPR camp_idle_length "${camp_idle_end}-${camp_idle_start}")
  string(SUBSTRING "${camp_edge_source}" ${camp_idle_start} ${camp_idle_length} camp_idle_body)
  string(REPLACE "void updateEdgeSub3Sub0(sEdgeTask* pThis)"
   "static void lagiCampNpcIdle(sNPC* pThis, s16&)" camp_idle_body "${camp_idle_body}")
  string(REPLACE "gTWN_RUIN->getSaturnPtr(0x60604B0)"
   "gCurrentTownOverlay->getSaturnPtr(0x06080180)" camp_idle_body "${camp_idle_body}")
  string(FIND "${camp_actor_source}" "static void updateZoahNPCIdle(" camp_actor_idle_start)
  string(FIND "${camp_actor_source}" "// Walk/run control state" camp_actor_idle_end)
  if(camp_actor_idle_start LESS 0 OR camp_actor_idle_end LESS camp_actor_idle_start)
   message(FATAL_ERROR "Shared NPC idle body boundaries changed")
  endif()
  math(EXPR camp_actor_idle_length "${camp_actor_idle_end}-${camp_actor_idle_start}")
  string(SUBSTRING "${camp_actor_source}" ${camp_actor_idle_start} ${camp_actor_idle_length} camp_actor_idle_old)
  string(REPLACE "${camp_actor_idle_old}" "${camp_idle_body}" camp_actor_source "${camp_actor_source}")
  string(REPLACE "updateZoahNPCIdle" "lagiCampNpcIdle" camp_actor_source "${camp_actor_source}")
  string(REPLACE "updateZoahNPC" "lagiCampNpc" camp_actor_source "${camp_actor_source}")
  string(REPLACE "sZoahNPC" "sLagiCampNPC" camp_actor_source "${camp_actor_source}")
  string(REPLACE "createZoahNPC" "lagiCreateCampNPC" camp_actor_source "${camp_actor_source}")
  string(REPLACE "initEdgeNPC(pThis, arg);" "lagiCampNpcInit(pThis, arg);" camp_actor_source "${camp_actor_source}")
  string(REPLACE "Unimplemented(); // FUN_06096fc4" "lagiCreateNativeTownNpcBody(pThis,gCurrentTownOverlay->getSaturnPtr(0x0607EAFC),gCurrentTownOverlay->getSaturnPtr(0x0607EB88));" camp_actor_source "${camp_actor_source}")
  string(REPLACE "static void Draw2(sLagiCampNPC* pThis)\n    {\n        pushCurrentMatrix();"
   "static void Draw2(sLagiCampNPC* pThis)\n    {\n        lagi::azel_bridge::begin_view_relative_submission_scope();\n        pushCurrentMatrix();" camp_actor_source "${camp_actor_source}")
  string(REPLACE "        popMatrix();\n    }\n\n    static void Delete"
   "        popMatrix();\n        lagi::azel_bridge::end_view_relative_submission_scope();\n    }\n\n    static void Delete" camp_actor_source "${camp_actor_source}")
  string(REPLACE "return createSubTaskWithArgWithCopy<sLagiCampNPC, sSaturnPtr>(parent, arg);"
   "auto* task = createSubTaskWithArgWithCopy<sLagiCampNPC, sSaturnPtr>(parent, arg);\n    lagi::tasks::register_work_area_disposer(task, [](void* area) { delete static_cast<sLagiCampNPC*>(area); });\n    return task;" camp_actor_source "${camp_actor_source}")
  if(camp_actor_source MATCHES "Unimplemented|gTWN_RUIN|initEdgeNPC\\(" OR
     NOT camp_actor_source MATCHES "lagiCreateNativeTownNpcBody\\(pThis," OR
     NOT camp_actor_source MATCHES "register_work_area_disposer")
   message(FATAL_ERROR "Native Camp actor cutover did not apply completely")
  endif()
  string(APPEND camp_interactive_actor "\n#include \"lagi_camp_npc_controls.inc\"\n#include \"lagi/native_task_disposal.h\"\n${camp_actor_source}\n")
  string(REPLACE "struct TWN_CAMP_data : public sTownOverlay" "${camp_interactive_actor}\nstruct TWN_CAMP_data : public sTownOverlay" source_text "${source_text}")
  string(REPLACE "        case 0x60800E8:"
   "        case 0x06080148:\n            assert(size == 0x17C);\n            return lagiCreateCampNPC(parent, arg);\n        case 0x0607B5BC:\n            assert(size == 0x1B4);\n            return lagiCreateCampInteractiveActor(parent, arg);\n        case 0x60800E8:" source_text "${source_text}")
  string(REPLACE "        for (int i = 0; i < 9; i++) {"
   "        overlayScriptFunctions.m_oneArg[0x06057B62] = {&lagiCampInteractiveActorReady, \"Camp interactive actor ready\"};\n        overlayScriptFunctions.m_oneArg[0x06057B76] = {&lagiCampToggleInteractiveActor, \"Camp toggle interactive actor\"};\n        for (int i = 0; i < 9; i++) {" source_text "${source_text}")
  # Report the original PRG descriptor and NPC slot before factory dispatch.
  string(REPLACE "return lagiCreateCampNPC(parent, arg);"
   "lagi::platform::logging::writef(\"[CampNPC] kind=person descriptor=%08X slot=%u\\n\",unsigned(arg.m_offset),unsigned(readSaturnU16(arg + 0x20)));\n            return lagiCreateCampNPC(parent, arg);"
   source_text "${source_text}")
  string(REPLACE "return lagiCreateCampInteractiveActor(parent, arg);"
   "lagi::platform::logging::writef(\"[CampNPC] kind=interactive descriptor=%08X slot=%u\\n\",unsigned(arg.m_offset),unsigned(readSaturnU16(arg + 0x20)));\n            return lagiCreateCampInteractiveActor(parent, arg);"
   source_text "${source_text}")
  if(NOT source_text MATCHES "return lagiCreateCampInteractiveActor" OR
     NOT source_text MATCHES "m_oneArg\\[0x06057B62\\]" OR
     NOT source_text MATCHES "m_oneArg\\[0x06057B76\\]")
   message(FATAL_ERROR "Camp interactive actor task/script binding did not apply")
  endif()
 elseif(relative_path STREQUAL "town/camp/campVdp2Plane.cpp")
  # Camp's projection service writes two signed words.
  string(REPLACE "s16 m30_vdp1ProjectionParam[1];"
   "s16 m30_vdp1ProjectionParam[2];" source_text "${source_text}")
 elseif(relative_path STREQUAL "town/exca/twn_exca.cpp")
  # VDP2 pattern names are Saturn big-endian bytes, unlike host-generated
  # rotation/coefficient work areas. Preserve the authored 0x5000 entries
  # without native little-endian u32 stores changing them into 0x0050.
  string(REPLACE
   [=[        u32* pVram = (u32*)getVdp2Vram(0x60800);
        for (int i = 0; i < 0x200; i++)
        {
            pVram[0] = 0x50005000;
            pVram[1] = 0x50005000;
            pVram[2] = 0x50005000;
            pVram[3] = 0x50005000;
            pVram += 4;
        }]=]
   [=[        for (u32 patternOffset = 0; patternOffset < 0x2000; patternOffset += 2)
        {
            setVdp2VramU16(0x60800 + patternOffset, 0x5000);
        }]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "setVdp2VramU16\\(0x60800 \\+ patternOffset, 0x5000\\)")
   message(FATAL_ERROR "Excavation VDP2 pattern endian adapter did not apply")
  endif()
 elseif(relative_path STREQUAL "town/townMainLogic.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_main_logic.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_main_logic.cmake")
   lagi_adapt_e021_main_logic("${source_text}" source_text)
   if(LAGI_E022_BUILD_SERVICES)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_main_logic.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_main_logic.cmake")
    lagi_adapt_e022_main_logic_init("${source_text}" source_text)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_main_logic_callbacks.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_e022_main_logic.inc")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_main_logic_callbacks.cmake")
    lagi_adapt_e022_main_logic_callbacks("${source_text}" source_text)
   endif()
  endif()
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")
  string(REPLACE
   "    generateCameraMatrix(&cameraProperties2, pThis->m38_interpolatedCameraPosition, var18, pThis->m50_upVector);"
   "    generateCameraMatrix(&cameraProperties2, pThis->m38_interpolatedCameraPosition, var18, pThis->m50_upVector);\n    lagi::azel_bridge::capture_native_scene_view_matrix();"
   source_text "${source_text}")
  if(NOT source_text MATCHES "capture_native_scene_view_matrix")
   message(FATAL_ERROR "Native town view capture did not apply")
  endif()
  # Correct two reconstructed hard-coded town LCS physical-button tests to
  # match the original manual: B cancels LCS, while A/C enter/select it.
  # Keep this in the generated build copy so extern/Azel remains untouched.
  string(REPLACE
   "if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 1)"
   "if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 2)"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/townScript.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   lagi_adapt_e021_termination("${source_text}" source_text)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake")
   lagi_adapt_e021_script_containment("${source_text}" source_text)
   if(LAGI_E022_BUILD_SERVICES)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_script_containment.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_script_containment.cmake")
    lagi_adapt_e022_script_containment("${source_text}" source_text)
   endif()
  endif()
  # On an unsupported authored opcode, retain the exact Saturn script cursor
  # and result in the synchronous Vita fatal trace before the existing assert.
  # No interpreter behavior or error handling is changed.
  set(town_unknown_opcode_old [=[
        default:
            assert(0);
        }
    } while (1);
}]=])
  set(town_unknown_opcode_new [=[
        default:
            lagiSetTownScriptFatalContext((r14 - 1).m_offset,
                unsigned(r0_opcode), r13_pThis->m118_currentResult);
            assert(0);
        }
    } while (1);
}]=])
  string(FIND "${source_text}" "${town_unknown_opcode_old}" town_unknown_opcode_found)
  if(town_unknown_opcode_found LESS 0)
   message(FATAL_ERROR "Town script unknown-opcode fatal anchor changed")
  endif()
  string(REPLACE "${town_unknown_opcode_old}" "${town_unknown_opcode_new}"
    source_text "${source_text}")
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
    "#include \"lagi/lagi_azel_upstream_prelude.h\"\nextern \"C\" void lagiSetTownScriptFatalContext(unsigned, unsigned, int);"
    source_text "${source_text}")
  # A second bytecode form (opcode 31) waits on a native return value.
  # Like opcode 7, its continuation is determined by the authored argument
  # count before entering a callback. Preserve that cursor independently of
  # any callback or dispatcher side effects, retaining the original retry.
  set(town_wait_native_old [=[
        case 31: // wait for native function to return != 0
            {
                sSaturnPtr r14Back = r14 - 1;
                r14 = callNativeWithArguments(r13_pThis, r14);
                if (r13_pThis->m118_currentResult == 0)
                {
                    return r14Back;
                }
            }
            break;]=])
  set(town_wait_native_new [=[
        case 31: // wait for native function to return != 0
            {
                const sSaturnPtr callStart = r14;
                const sSaturnPtr r14Back = callStart - 1;
                const u8 argumentCount = readSaturnU8(callStart);
                const sSaturnPtr functionAndArguments = getAlignOn4(callStart + 1);
                const sSaturnPtr authoredNext =
                    functionAndArguments + (argumentCount + 1) * 4;
                lagiSetTownScriptNativeContext(31, r14Back.m_offset,
                    argumentCount, 0, authoredNext.m_offset);
                const sSaturnPtr dispatcherNext =
                    callNativeWithArguments(r13_pThis, callStart);
                lagiSetTownScriptNativeContext(31, r14Back.m_offset,
                    argumentCount, dispatcherNext.m_offset, authoredNext.m_offset);
                if (r13_pThis->m118_currentResult == 0)
                {
                    return r14Back;
                }
                r14 = authoredNext;
            }
            break;]=])
  string(FIND "${source_text}" "${town_wait_native_old}" town_wait_native_found)
  if(town_wait_native_found LESS 0)
   message(FATAL_ERROR "Town native-wait cursor anchor changed")
  endif()
  string(REPLACE "${town_wait_native_old}" "${town_wait_native_new}"
    source_text "${source_text}")
  string(REPLACE "extern \"C\" void lagiSetTownScriptFatalContext(unsigned, unsigned, int);"
    "extern \"C\" void lagiSetTownScriptFatalContext(unsigned, unsigned, int);\nextern \"C\" void lagiSetTownScriptNativeContext(unsigned, unsigned, unsigned, unsigned, unsigned);"
    source_text "${source_text}")
  # Saturn MAIN0600D028 loads the signed operand threshold 1000.
  # Town opcodes 15-18 and 20 add 3334 only at or above that threshold
  # (0600D27A, 0600D2BA, 0600D306, 0600D348, 0600D37E).
  foreach(operand IN ITEMS r4 var0)
   set(town_bit_guard "if (${operand} < 1000)")
   string(REGEX MATCHALL "if \\(${operand} < 1000\\)" town_bit_guards "${source_text}")
   list(LENGTH town_bit_guards town_bit_guard_count)
   if((operand STREQUAL "r4" AND NOT town_bit_guard_count EQUAL 3) OR
      (operand STREQUAL "var0" AND NOT town_bit_guard_count EQUAL 2))
    message(FATAL_ERROR "Town script bit operand boundary changed for ${operand}")
   endif()
   string(REPLACE "${town_bit_guard}" "if (${operand} >= 1000)" source_text "${source_text}")
  endforeach()

  # Upstream incorrectly reads the high byte of the first Saturn EA in the
  # switch table. TWN_CAMP.PRG 06057FA1 declares 9 entries; its first target
  # begins with 0x06, incorrectly excluding camp entries 6, 7, and 8.
  set(camp_switch_bad "r13_pThis->m118_currentResult < readSaturnU8(r14)")
  string(FIND "${source_text}" "${camp_switch_bad}" camp_switch_bad_found)
  if(camp_switch_bad_found LESS 0)
   message(FATAL_ERROR "Town script opcode 21 dispatch boundary changed")
  endif()
  string(REPLACE "${camp_switch_bad}" "r13_pThis->m118_currentResult < arg"
   source_text "${source_text}")
  # A second request to open already-open bars is a no-op. Falling into
  # opcode 27 consumes the following native call as a string pointer.
  set(town_bars_open_tail [=[                return r14;
            }
        case 27: // draw string]=])
  string(FIND "${source_text}" "${town_bars_open_tail}" town_bars_open_position)
  if(town_bars_open_position LESS 0)
   message(FATAL_ERROR "Town cinematic bar opcode boundary changed")
  endif()
  string(REPLACE "${town_bars_open_tail}"
   "                return r14;\n            }\n            break;\n        case 27: // draw string"
   source_text "${source_text}")
  # Native callbacks may touch the active script owner. Preserve the authored
  # bytecode continuation before dispatch instead of recomputing it from a
  # caller-local argument count after the callback returns. The matching Vita
  # dump changed argc 2 to 0 across 06070268, which shortened the call by 8
  # bytes and resumed inside its operands.
  set(town_native_return_old [=[    sSaturnPtr functionEA = readSaturnEA(r14);

    switch (numArguments)]=])
  set(town_native_return_new [=[    sSaturnPtr functionEA = readSaturnEA(r14);
    const sSaturnPtr authoredNext = r14 + (numArguments + 1) * 4;

    switch (numArguments)]=])
  string(FIND "${source_text}" "${town_native_return_old}" town_native_return_found)
  if(town_native_return_found LESS 0)
   message(FATAL_ERROR "Town native-call return boundary changed")
  endif()
  string(REPLACE "${town_native_return_old}" "${town_native_return_new}"
   source_text "${source_text}")
  string(REPLACE "    return r14 + (numArguments + 1) * 4;"
   "    return authoredNext;" source_text "${source_text}")
  # A matching Vita core resumed Camp's two-argument 06070268 call at
  # 06058F28 (its first argument) instead of the authored next opcode at
  # 06058F30. Compute the bytecode cursor before native dispatch and enforce
  # it afterward. This is output-preserving for every valid call and prevents
  # native service work from changing interpreter control flow.
  set(town_native_cursor_old [=[        case 7: //callNative
            r14 = callNativeWithArguments(r13_pThis, r14);

            // hack: this isn't in the original assembly, but allow returning null for unhandled functions and just stopping the script
            //if (r14.isNull())
            //    return r14;
            break;]=])
  set(town_native_cursor_new [=[        case 7: //callNative
        {
            const sSaturnPtr callStart = r14;
            const u8 argumentCount = readSaturnU8(callStart);
            const sSaturnPtr functionAndArguments = getAlignOn4(callStart + 1);
            const sSaturnPtr authoredNext =
                functionAndArguments + (argumentCount + 1) * 4;
            // Capture the pending call before the callback can fault.
            lagiSetTownScriptNativeContext(7, (callStart - 1).m_offset,
                argumentCount, 0, authoredNext.m_offset);
            const sSaturnPtr dispatcherNext =
                callNativeWithArguments(r13_pThis, callStart);
            lagiSetTownScriptNativeContext(7, (callStart - 1).m_offset,
                argumentCount, dispatcherNext.m_offset, authoredNext.m_offset);
            if (dispatcherNext != authoredNext)
            {
                PDS_Log("[TownScriptCursor] call=%08X argc=%u returned=%08X authored=%08X\n",
                    callStart.m_offset - 1, unsigned(argumentCount),
                    dispatcherNext.m_offset, authoredNext.m_offset);
            }
            r14 = authoredNext;
            break;
        }]=])
  string(FIND "${source_text}" "${town_native_cursor_old}" town_native_cursor_found)
  if(town_native_cursor_found LESS 0)
   message(FATAL_ERROR "Town native-call cursor boundary changed")
  endif()
  string(REPLACE "${town_native_cursor_old}" "${town_native_cursor_new}"
   source_text "${source_text}")
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"kernel/moduleManager.h\"\n#include \"lagi/town_yes_no.h\""
   source_text "${source_text}")
  # MAIN06026DA4, called by Camp's authored save-station script, opens the
  # existing save menu and records the current town status with zero indices.
  string(REPLACE "sKernelScriptFunctions gKernelScriptFunctions ="
   [=[static s32 lagiTownOpenSaveMenu()
{
    setupSaveParams(0, 0, 0);
    gSaveGameStatus.m8_gameMode = gGameStatus.m4_gameStatus;
    return 0;
}

sKernelScriptFunctions gKernelScriptFunctions =]=]
   source_text "${source_text}")
  string(REPLACE "        {0x600CDD4, {&getNpcData0_5d, \"getNpcData0_5d\"}},"
   "        {0x600CDD4, {&getNpcData0_5d, \"getNpcData0_5d\"}},\n        {0x06026DA4, {&lagiTownOpenSaveMenu, \"town save menu\"}},"
   source_text "${source_text}")
  if(NOT source_text MATCHES "0x06026DA4, \\{&lagiTownOpenSaveMenu")
   message(FATAL_ERROR "Native town save-menu script binding did not apply")
  endif()
  string(REPLACE "        case 39: // multi-choice"
   [=[        case 38: // native MAIN0600D660 Yes/No prompt, no operands
        {
            if (r13_pThis->m170_multiChoiceTask) {
                if (r13_pThis->m170_multiChoiceTask->m0_Status != 4)
                    return r14 - 1;
                r13_pThis->mF0 = 0;
                return r14;
            }
            if (r13_pThis->m16C_displayStringTask) {
                r13_pThis->m16C_displayStringTask->getTask()->markFinished();
                return r14 - 1;
            }
            lagiStartTownYesNoDialog(currentResTask, &r13_pThis->m170_multiChoiceTask,
                                    &r13_pThis->m118_currentResult);
            return r14 - 1;
        }
        case 39: // multi-choice]=]
   source_text "${source_text}")
  if(NOT source_text MATCHES "case 38: // native MAIN0600D660")
   message(FATAL_ERROR "Native town Yes/No opcode adapter did not apply")
  endif()
  string(REPLACE
   "    assert(0);\n    return NULL;\n    //return npcData0.m70_npcPointerArray[r4].pNPC;"
   "    return npcData0.m70_npcPointerArray[r4].workArea;"
   source_text "${source_text}")
  if(NOT source_text MATCHES "return npcData0.m70_npcPointerArray\\[r4\\].workArea;")
   message(FATAL_ERROR "Native town task lookup adapter did not apply")
  endif()
  # Dialogue advancement is physically Saturn B/C regardless of a stale or
  # legacy saved action table. Retain any configured action masks as well.
  set(town_dialog_confirm_old [=[(graphicEngineStatus.m4514.mD8_buttonConfig[0][1] | graphicEngineStatus.m4514.mD8_buttonConfig[0][2])]=])
  set(town_dialog_confirm_new [=[(graphicEngineStatus.m4514.mD8_buttonConfig[0][1] | graphicEngineStatus.m4514.mD8_buttonConfig[0][2] | 0x0006u)]=])
  string(FIND "${source_text}" "${town_dialog_confirm_old}" town_dialog_confirm_found)
  if(town_dialog_confirm_found LESS 0)
   message(FATAL_ERROR "Town dialogue confirm-mask boundary changed")
  endif()
  string(REPLACE "${town_dialog_confirm_old}" "${town_dialog_confirm_new}"
   source_text "${source_text}")
  string(REPLACE
   "if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 6)"
   "if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 5)"
   source_text "${source_text}")
 elseif(relative_path STREQUAL "town/townCamera.cpp")
  # Camp and Caravan use the same native positional lighting setup and
  # draw contract (tests/native_town_point_light_disc_test.py).
  # Activate once after reset, never push the selector stack per Draw.
  # Keep other overlays unchanged until their live producer paths are audited.
  set(camp_point_setup_old [=[    resetProjectVector();
    cameraTaskPtr->m2 = 1;
    cameraTaskPtr->m0_colorMode = 2;]=])
  set(camp_point_setup_new [=[    resetProjectVector();
    if (gCurrentTownOverlay &&
        (gCurrentTownOverlay->m_name == "TWN_CAMP.PRG" ||
         gCurrentTownOverlay->m_name == "TWN_CARA.PRG")) {
        dragonFieldTaskDrawSub1Sub0();
    }
    cameraTaskPtr->m2 = 1;
    cameraTaskPtr->m0_colorMode = 2;]=])
  string(FIND "${source_text}" "${camp_point_setup_old}" camp_point_setup_found)
  if(camp_point_setup_found LESS 0)
   message(FATAL_ERROR "Camp positional light setup boundary changed")
  endif()
  string(REPLACE "${camp_point_setup_old}" "${camp_point_setup_new}" source_text "${source_text}")
  # Bounded evidence for authored position/color/range and active selector.
  set(camp_point_draw_old [=[    setupLight(0, 0, 0, pThis->m10.toU32());]=])
  set(camp_point_draw_new [=[    setupLight(0, 0, 0, pThis->m10.toU32());
    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_CAMP.PRG") {
        extern u16 loc_601FA9E;
        static unsigned reports=0;
        static unsigned previousSelector=0;
        const unsigned selector=unsigned(loc_601FA9E);
        if (reports<32u && (reports<8u || selector!=previousSelector)) {
            ++reports;
            lagi::platform::logging::writef("[CampPointLight] selector=%04X pos=%d,%d,%d rgb=%06X range=%08X intensity=%08X\n",
                selector,local_14[0].asS32(),local_14[1].asS32(),local_14[2].asS32(),
                unsigned(pThis->m10.toU32()),unsigned(pThis->m2C),unsigned(pThis->m30_colorIntensity));
        }
        previousSelector=selector;
    }]=])
  string(FIND "${source_text}" "${camp_point_draw_old}" camp_point_draw_found)
  if(camp_point_draw_found LESS 0)
   message(FATAL_ERROR "Camp positional light draw boundary changed")
  endif()
  string(REPLACE "${camp_point_draw_old}" "${camp_point_draw_new}" source_text "${source_text}")
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  string(REPLACE "void townCamera_update(sCameraTask* pThis)" [=[static void lagiTraceTownLight(const char* source,sSaturnPtr data)
{
    lagi::platform::logging::writef(
        "[NativeCameraLight] source=%s status=%02X rgb=%06X falloff=%06X,%06X,%06X\n",
        source,unsigned(gGameStatus.m4_gameStatus),unsigned(readSaturnRGB8(data).toU32()),
        unsigned(readSaturnRGB8(data+3).toU32()),unsigned(readSaturnRGB8(data+6).toU32()),
        unsigned(readSaturnRGB8(data+9).toU32()));
}

void townCamera_update(sCameraTask* pThis)]=] source_text "${source_text}")
  foreach(light_arg IN ITEMS lightData r5Ptr)
   set(light_line "    generateLightFalloffMap(readSaturnRGB8(${light_arg} + 3).toU32(), readSaturnRGB8(${light_arg} + 6).toU32(), readSaturnRGB8(${light_arg} + 9).toU32());")
   string(FIND "${source_text}" "${light_line}" camera_light_found)
   if(camera_light_found LESS 0)
    message(FATAL_ERROR "Native town light color boundary changed")
   endif()
   string(REPLACE "${light_line}" "${light_line}\n    lagiTraceTownLight(\"${light_arg}\",${light_arg});" source_text "${source_text}")
  endforeach()
 elseif(relative_path STREQUAL "town/town.cpp")
  if(LAGI_BATTLE_NATIVE_BUILD)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_script_containment.cmake")
   lagi_adapt_e021_grid_admission("${source_text}" source_text)
  endif()
  # Trace Gash's PRG record 0607B660 (resource index 36 = Z_A_GS.MCB)
  # from the authored script through native grid object creation.
  set(source_text "#include \"lagi/platform.h\"\n${source_text}")
  set(gash_register_anchor "s32 initNPCFromStruct(sSaturnPtr r4)\n{")
  string(FIND "${source_text}" "${gash_register_anchor}" gash_register_found)
  if(gash_register_found LESS 0)
   message(FATAL_ERROR "Gash registration adapter anchor changed")
  endif()
  string(REPLACE "${gash_register_anchor}"
   "${gash_register_anchor}\n    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == \"TWN_CAMP.PRG\" && r4.m_offset == 0x0607B660) {\n        lagi::platform::logging::writef(\"[CampGashRegister] record=%08X resource=%d factory=%08X poolFree=%d grid=%dx%d currentCell=%d,%d\\n\", unsigned(r4.m_offset), int(readSaturnS32(r4)), unsigned(readSaturnEA(r4 + 4).m_offset), gTownGrid.m144_nextFreeObjectListNode != nullptr, int(gTownGrid.m0_sizeX), int(gTownGrid.m4_sizeY), int(gTownGrid.m10_currentX), int(gTownGrid.m14_currentY));\n    }"
   source_text "${source_text}")
  set(gash_cell_anchor "            sSaturnPtr r12 = readSaturnEA(r14->m4 + 4);")
  string(FIND "${source_text}" "${gash_cell_anchor}" gash_cell_found)
  if(gash_cell_found LESS 0)
   message(FATAL_ERROR "Gash cell factory adapter anchor changed")
  endif()
  string(REPLACE "${gash_cell_anchor}"
   "${gash_cell_anchor}\n            if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == \"TWN_CAMP.PRG\" && r14->m4.m_offset == 0x0607B660) {\n                lagi::platform::logging::writef(\"[CampGashGrid] cell=%d,%d record=%08X factory=%08X resource=%d\\n\", r4_currentX, r5_currentY, unsigned(r14->m4.m_offset), unsigned(r12.m_offset), int(r3));\n            }"
   source_text "${source_text}")
  set(gash_setup_anchor "    npcData0.m5E = arg;")
  string(FIND "${source_text}" "${gash_setup_anchor}" gash_setup_found)
  if(gash_setup_found LESS 0)
   message(FATAL_ERROR "Camp setup selection adapter anchor changed")
  endif()
  string(REPLACE "${gash_setup_anchor}"
   "    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == \"TWN_CAMP.PRG\") {\n        lagi::platform::logging::writef(\"[CampSetupSelect] entry=%d selected=%d prior=%d\\n\", int(npcData0.m5D), int(arg), int(npcData0.m5E));\n    }\n${gash_setup_anchor}"
   source_text "${source_text}")

  # The ring is 8x8, not two rows. Overlay replacement clears the object
  # list; stale cells in any other row must not survive into its reset.
  set(town_ring_old "    gWorldGrid.m40_cellTasks[0].fill(nullptr);\n    gWorldGrid.m40_cellTasks[1].fill(nullptr);")
  string(FIND "${source_text}" "${town_ring_old}" town_ring_found)
  if(town_ring_found LESS 0)
   message(FATAL_ERROR "Town grid ring reset boundary changed")
  endif()
  string(REPLACE "${town_ring_old}" "    for (auto& row : gWorldGrid.m40_cellTasks) row.fill(nullptr); // LAGI_FULL_TOWN_RING_RESET" source_text "${source_text}")
  # First-flight progression reaches Azel's native E006 cinematic and then
  # the Excavation town. Preserve both authentic dispatches; later unrelated
  # town overlays remain trimmed until their own dependencies are integrated.
  string(REPLACE
   "    else if (overlayFileName == \"TWN_EXCA.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_EXCA;\n    }\n    else if (overlayFileName == \"TWN_E006.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E006;\n    }\n    else if (overlayFileName == \"TWN_E011.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E011;\n    }\n    else if (overlayFileName == \"TWN_E014.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E014;\n    }\n    else if (overlayFileName == \"TWN_CAMP.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_CAMP;\n    }\n    else if (overlayFileName == \"TWN_ZOAH.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_ZOAH;\n    }\n    else if (overlayFileName == \"TWN_CARA.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_CARA;\n    }\n    else if (overlayFileName == \"TWN_SEEK.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_SEEK;\n    }"
   "    else if (overlayFileName == \"TWN_EXCA.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_EXCA;\n    }\n    else if (overlayFileName == \"TWN_E006.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E006;\n    }"
   source_text "${source_text}")

  if(LAGI_BATTLE_NATIVE_BUILD)
   # Status 08 after FLD_A3 selects the real E011 cinematic, not E006.
   string(REPLACE
    "    else if (overlayFileName == \"TWN_E006.PRG\")"
    "    else if (overlayFileName == \"TWN_E011.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E011;\n    }\n    else if (overlayFileName == \"TWN_E014.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_E014;\n    }\n    else if (overlayFileName == \"TWN_E006.PRG\")"
    source_text "${source_text}")
  endif()

  if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
   string(REPLACE
    "    else if (overlayFileName == \"TWN_E006.PRG\")"
    "    else if (overlayFileName == \"TWN_CAMP.PRG\")\n    {\n        gFieldOverlayFunction = overlayStart_TWN_CAMP;\n    }\n    else if (overlayFileName == \"TWN_E006.PRG\")"
    source_text "${source_text}")
  endif()
  if(LAGI_E021_ACTIVATE)
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_dispatch.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_playback.cmake")
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e021_dispatch.cmake")
   lagi_adapt_e021_town_dispatch("${source_text}" source_text)
   if(LAGI_E022_ACTIVATE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_dispatch.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_e022_dispatch.cmake")
    lagi_adapt_e022_town_dispatch("${source_text}" source_text)
   endif()
  endif()
  # Vita bridge for the authentic upstream static world-grid submission path.
  # This modifies only the generated build copy, never extern/Azel.
  string(REPLACE
   "#include \"lagi/lagi_azel_upstream_prelude.h\""
   "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"lagi/lagi_render_bridge.h\""
   source_text "${source_text}")

  # Preserve Azel's pre-view world transform for static world-grid objects.
  # Neptune applies the authentic town camera later, so feeding it
  # pCurrentMatrix (view*cell*object) would apply the camera twice. Scope this
  # only to the static-cell addObjectToDrawList() boundary; actors/NPCs keep
  # their native runtime capture path.
  string(REPLACE
   "                        if (offset)\n                        {\n                            addObjectToDrawList(pThis->m0_fileBundle->get3DModel(offset));\n                        }"
   "                        if (offset)\n                        {\n                            sMatrix4x3 lagiWorldMatrix;\n                            initMatrixToIdentity(&lagiWorldMatrix);\n                            translateMatrix(pThis->mC_position, &lagiWorldMatrix);\n                            translateMatrix(readSaturnVec3(r14 + 4), &lagiWorldMatrix);\n\n                            sVec3_S16_12_4 lagiRotation;\n                            lagiRotation[0] = readSaturnS16(r14 + 0x10);\n                            lagiRotation[1] = readSaturnS16(r14 + 0x12);\n                            lagiRotation[2] = readSaturnS16(r14 + 0x14);\n                            rotateMatrixZYX_s16(lagiRotation, &lagiWorldMatrix);\n\n                            lagi::azel_bridge::SubmissionState lagiState{};\n                            for (unsigned int lagiRow = 0; lagiRow < 3; ++lagiRow)\n                            {\n                                for (unsigned int lagiCol = 0; lagiCol < 4; ++lagiCol)\n                                {\n                                    lagiState.modelMatrix[lagiRow * 4u + lagiCol] =\n                                        lagiWorldMatrix.m[lagiRow][lagiCol].asS32();\n                                }\n                            }\n                            lagiState.hasModelMatrix = true;\n                            lagiState.dynamic = false;\n                            lagi::azel_bridge::capture_current_light(lagiState);\n\n                            lagi::azel_bridge::set_town_submission_context(\n                                -1,\n                                static_cast<std::uint32_t>(pThis->m8_cellPtr.m_offset),\n                                static_cast<std::uint32_t>(r14.m_offset),\n                                static_cast<std::uint32_t>(offset),\n                                lagiState);\n\n                            addObjectToDrawList(pThis->m0_fileBundle->get3DModel(offset));\n                        }"
   source_text "${source_text}")
  endif()

  # Preserve Azel's title/menu ownership while supplying the Vita persistence
  # boundary and real slot availability. extern/Azel remains untouched.
  if(relative_path STREQUAL "titleScreen.cpp")
   string(REPLACE
    "#include \"o_title.h\""
    "#include \"o_title.h\"\n#include \"lagi/azel_save_platform.h\""
    source_text "${source_text}")
   string(REPLACE
    [=[bool hasSaveGame()
{
    PDS_unimplemented("hasSaveGame");
    return true;
}]=]
    [=[bool hasSaveGame()
{
    return lagiAzelSaveHasAnyValidSlot() != 0;
}]=]
    source_text "${source_text}")
   string(REPLACE
    "        pWorkArea->m_menu[0].m_isEnabled = (azelCdNumber == 0); // new game enabled only is first disk"
    "        pWorkArea->m_menu[0].m_isEnabled = (azelCdNumber == 0); // new game enabled only is first disk\n        pWorkArea->m_menu[1].m_isEnabled = hasSaveGame();"
    source_text "${source_text}")
  elseif(relative_path STREQUAL "kernel/loadSavegameScreen.cpp")
   if(LAGI_BATTLE_NATIVE_BUILD)
    set(source_text "#include \"lagi/resident_video.h\"\n${source_text}")
    string(REPLACE "    addToMemoryLayout(buffer, 0x1E800);" "    addToMemoryLayout(buffer, 0x1E800);\n    lagi::resident_video::save_scope(buffer,{{lagi::resident_video::Space::vdp1,0x12000,0x3D00},{lagi::resident_video::Space::vdp2,0x20000,0x1A900},{lagi::resident_video::Space::cram,0xA00,0x200}});" source_text "${source_text}")
    string(REPLACE "        dramFree(backup);" "        lagi::resident_video::restore_scope(backup);\n        dramFree(backup);" source_text "${source_text}")
   endif()
   string(REPLACE
    [=[    static void DrawLoad(sSaveTask* pThis)
    {]=]
    [=[    static void DrawLoad(sSaveTask* pThis)
    {
        // LAGI_LOAD_TRANSITION_TRACE: bounded, read-only state-change evidence.
        static s32 traceState = -1;
        static s32 traceOperation = -1;
        static unsigned traceBudget = 24;
        if (traceBudget && (traceState != pThis->m4_status || traceOperation != pThis->m38_operationResult))
        {
            const auto& regs = vdp2Controls.m20_registers[0];
            lagi::platform::logging::writef(
                "[LoadTransition] state=%d operation=%d device=%d slot=%d version=%08X CLOFEN=%04X CLOFSL=%04X A=(%d,%d,%d) B=(%d,%d,%d) fadeCounter=%d stopped=%d\n",
                int(pThis->m4_status), int(pThis->m38_operationResult), int(pThis->m14_selectedDevice),
                int(pThis->m20_selectedFileInDevice), unsigned(gSaveGameStatus.m4_version),
                unsigned(regs.m110_CLOFEN), unsigned(regs.m112_CLOFSL),
                int(regs.m114_COAR), int(regs.m116_COAG), int(regs.m118_COAB),
                int(regs.m11A_COBR), int(regs.m11C_COBG), int(regs.m11E_COBB),
                int(g_fadeControls.m0_fade0.m1E_counter), int(g_fadeControls.m0_fade0.m20_stopped));
            lagi::platform::logging::writef(
                "[LoadTransitionMap] BGON=%04X CHCTLA=%04X CHCTLB=%04X MPOFN=%04X MPABN0=%04X MPABN1=%04X MPABN3=%04X\n",
                unsigned(regs.m20_BGON), unsigned(regs.m28_CHCTLA), unsigned(regs.m2A_CHCTLB),
                unsigned(regs.m3C_MPOFN), unsigned(regs.m40_MPABN0), unsigned(regs.m44_MPABN1), unsigned(regs.m4C_MPABN3));
            traceState = pThis->m4_status;
            traceOperation = pThis->m38_operationResult;
            --traceBudget;
        }]=]
    source_text "${source_text}")
   string(REPLACE "#include \"loadSavegameScreen.h\""
    "#include \"loadSavegameScreen.h\"\n#include \"lagi/platform.h\""
    source_text "${source_text}")
   if(NOT source_text MATCHES "LAGI_LOAD_TRANSITION_TRACE")
    message(FATAL_ERROR "Native load-transition trace anchor changed")
   endif()
   # Native 06026DF8 mini-data +4 is saved play frames, not the device ID.
   string(REPLACE "    s32 m4_device;\n    std::string m8_playerName;"
    "    s32 m4_playFrames; // LAGI_SAVE_PREVIEW_TIME\n    std::string m8_playerName;"
    source_text "${source_text}")
   string(REPLACE "            outputData->m4_device = device;"
    "            outputData->m4_playFrames = loadedGameState->mC_mainGameState.gameStats.m3C_frameCounter;"
    source_text "${source_text}")
   # Native 060191C4, including the US executable's exact format strings.
   # Native 060192C2: pre-tested count loop, COMMON F734, helper 06015BFC.
   string(REPLACE
    [=[    static void saveScreenDisplaySlotData2(s16*, s32)
    {
        Unimplemented();
    }]=]
    [=[    static void saveScreenDisplaySlotData2(s16* position, s32 dragonLevel)
    {
        // LAGI_SAVE_PREVIEW_RANK: valid native range 0..7; reject corrupt data.
        if (dragonLevel < 0 || dragonLevel > 7) return;
        auto data = gCommonFile->getSaturnPtr(0x20F734);
        for (s32 i = 0; i < dragonLevel; ++i, data = data + 8)
        {
            const s_menuSprite sprite = {
                readSaturnS16(data), readSaturnS16(data + 2),
                readSaturnS16(data + 4), readSaturnS16(data + 6)};
            drawMenuSprite(&sprite, position[0], position[1], 0x760);
        }
    }]=]
    source_text "${source_text}")
   if(NOT source_text MATCHES "LAGI_SAVE_PREVIEW_RANK")
    message(FATAL_ERROR "Native save rank anchor changed")
   endif()
   # Native slot strings follow the rank routine's generated-source patch.
   string(REPLACE
    [=[            drawObjectName(pSaveData->m4_miniData.m8_playerName.c_str());
            break;]=]
    [=[            drawObjectName(pSaveData->m4_miniData.m8_playerName.c_str());
            // LAGI_SAVE_PREVIEW_FIELDS: native player/dragon/time/rider level.
            vdp2StringContext.m4_cursorX = vdp2StringContext.mC_X + 2;
            vdp2StringContext.m8_cursorY = vdp2StringContext.m10_Y + 3;
            drawObjectName(pSaveData->m4_miniData.m19_dragonName.c_str());
            if (pThis->m20_stringRenderingX < 0x18)
            {
                const s32 minutes = std::min<s32>(intDivide(0xE10, pSaveData->m4_miniData.m4_playFrames), 0x176F);
                const s32 hours = intDivide(60, minutes);
                vdp2PrintStatus.m10_palette = 0xC000;
                vdp2DebugPrintSetPosition(pThis->m20_stringRenderingX + 0x14, pThis->m22_stringRenderingY + 1);
                vdp2PrintfLargeFont("%2d:%02d", hours, minutes - hours * 60);
                vdp2DebugPrintSetPosition(pThis->m20_stringRenderingX + 0x14, pThis->m22_stringRenderingY + 3);
                vdp2PrintfLargeFont("LV %2d", static_cast<int>(pSaveData->m4_miniData.m0_level) + 1);
            }
            break;]=]
    source_text "${source_text}")
   if(NOT source_text MATCHES "LAGI_SAVE_PREVIEW_FIELDS" OR NOT source_text MATCHES "LAGI_SAVE_PREVIEW_TIME")
    message(FATAL_ERROR "Native save-preview anchors changed")
   endif()
   string(REPLACE
    "#include \"3dEngine_textureCache.h\""
    "#include \"3dEngine_textureCache.h\"\n#include \"lagi/azel_save_platform.h\""
    source_text "${source_text}")
   string(REPLACE "m4_version == 0x10000" "m4_version == 0x10001" source_text "${source_text}")
   string(REPLACE "m4_version = 0x10000" "m4_version = 0x10001" source_text "${source_text}")
   string(REPLACE "// structure of the save data"
    "static_assert(sizeof(s_gameStats) - offsetof(s_gameStats, m24_growth) == 48, \"Growth save extension layout\");\n// structure of the save data"
    source_text "${source_text}")
   # Saturn work areas are cleared before Init. The C++ task host uses plain
   # `new T`, so establish the load-overlay dispatch state explicitly before
   # its first Draw. Otherwise Continue may branch on an indeterminate status.
   string(REPLACE
    "    static void Init(sLoadSavegameScreen* pThis, p_workArea pParent)\n    {\n        pThis->m4 = pParent;"
    "    static void Init(sLoadSavegameScreen* pThis, p_workArea pParent)\n    {\n        // LAGI_LOAD_SCREEN_ZERO_INIT\n        pThis->m0_status = 0;\n        pThis->m4 = pParent;"
    source_text "${source_text}")
   # The native save/load task likewise expects its state and optional child
   # pointer to begin cleared. Preserve Azel's Init sequence after restoring
   # that original allocator contract at the Vita integration boundary.
   string(REPLACE
    "    static void Init(sSaveTask* pThis)\n    {\n        pThis->mCC = backupMemoryForSaveScreen();"
    "    static void Init(sSaveTask* pThis)\n    {\n        // LAGI_SAVE_TASK_ZERO_INIT\n        // Saturn work areas are cleared before Init. Initialize every scalar\n        // consumed by the native save/load pipeline before any child Draw.\n        pThis->m0 = 0;\n        pThis->m4_status = 0;\n        pThis->m8 = -1;\n        pThis->mC = 0;\n        pThis->m10 = 0;\n        pThis->m14_selectedDevice = -1;\n        pThis->m18 = nullptr;\n        pThis->m1C[0] = pThis->m1C[1] = pThis->m1C[2] = -1;\n        pThis->m20_selectedFileInDevice = -1;\n        pThis->m24 = nullptr;\n        pThis->m28_slotInfoDisplayTask[0] = nullptr;\n        pThis->m28_slotInfoDisplayTask[1] = nullptr;\n        pThis->m28_slotInfoDisplayTask[2] = nullptr;\n        pThis->m34_pSaveProgressTask = nullptr;\n        pThis->m38_operationResult = 0;\n        pThis->m3C[0].m0_slotStatus = 0;\n        pThis->m3C[1].m0_slotStatus = 0;\n        pThis->m3C[2].m0_slotStatus = 0;\n        pThis->mCC = backupMemoryForSaveScreen();"
    source_text "${source_text}")
   string(REPLACE
    "        pThis->mC = r5;\n        pThis->m20_stringRenderingX = intDivide(8, readSaturnS16(r5));"
    "        // LAGI_SAVE_SLOT_TASK_ZERO_INIT\n        pThis->m0 = -1;\n        pThis->m4_delay = 0;\n        pThis->m8 = nullptr;\n        pThis->mC = r5;\n        pThis->m10_status = 0;\n        pThis->m14 = 0;\n        pThis->m18 = 0;\n        pThis->m1C_posX = 0;\n        pThis->m1E_posY = 0;\n        pThis->m20_stringRenderingX = intDivide(8, readSaturnS16(r5));"
    source_text "${source_text}")
   string(REPLACE
    "    sSaveProgressTask* pNewTask = createSubTaskFromFunction<sSaveProgressTask>(parent, saveProgressTask_update);\n    pNewTask->m0 = &parent->m3C[parent->m20_selectedFileInDevice];"
    "    sSaveProgressTask* pNewTask = createSubTaskFromFunction<sSaveProgressTask>(parent, saveProgressTask_update);\n    // LAGI_SAVE_PROGRESS_ZERO_INIT\n    pNewTask->m10_status = 0;\n    pNewTask->m14 = 0;\n    pNewTask->m18 = 0;\n    pNewTask->m0 = &parent->m3C[parent->m20_selectedFileInDevice];"
    source_text "${source_text}")
   string(REPLACE
    [=[s32 writeSaveData(s32 deviceId, const std::string* filename, char* description, void* buffer, int size)
{
    char finalSaveFileName[1024];
    sprintf(finalSaveFileName, "save\\%d\\%s", deviceId, filename->c_str());
    FILE* fHandle = fopen(finalSaveFileName, "wb+");
    if (fHandle)
    {
        fwrite(buffer, size, 1, fHandle);
        fclose(fHandle);
        return 0;
    }
    return -1;
}]=]
    [=[s32 writeSaveData(s32 deviceId, const std::string* filename, char*, void* buffer, int size)
{
    return filename && buffer && size > 0
        ? lagiAzelSaveWrite(deviceId, filename->c_str(), buffer, static_cast<std::size_t>(size))
        : -1;
}]=]
    source_text "${source_text}")
   string(REPLACE
    [=[s32 readFrombackup(s32 deviceId, const std::string* filename, sSaveDataRaw* buffer)
{
    char finalSaveFileName[1024];
    sprintf(finalSaveFileName, "save\\%d\\%s", deviceId, filename->c_str());
    FILE* fHandle = fopen(finalSaveFileName, "rb");
    if (fHandle)
    {
        fread(buffer, sizeof(sSaveDataRaw), 1, fHandle);
        fclose(fHandle);
        return 0;
    }
    return -1;
}]=]
    [=[s32 readFrombackup(s32 deviceId, const std::string* filename, sSaveDataRaw* buffer)
{
    return filename && buffer
        ? lagiAzelSaveReadGrowth(deviceId, filename->c_str(), buffer, sizeof(sSaveDataRaw), offsetof(sSaveDataRaw, mC_mainGameState) + offsetof(s_mainGameState, gameStats) + offsetof(s_gameStats, m24_growth))
        : -1;
}]=]
    source_text "${source_text}")
   string(REPLACE
    [=[s32 getBupStatusWithBuffer(s32 slotIndex, u32 dataSize)
{
    return 1;
}

s32 getBupStatus(s32 slotIndex)
{
    return 0;
}]=]
    [=[s32 getBupStatusWithBuffer(s32 slotIndex, u32)
{
    return lagiAzelSaveFreeSlots(slotIndex);
}

s32 getBupStatus(s32 slotIndex)
{
    return lagiAzelSaveDeviceAvailable(slotIndex) ? 0 : -1;
}]=]
    source_text "${source_text}")
   string(REPLACE
    [=[        char finalSaveFileName[1024];
        sprintf(finalSaveFileName, "save\\%d\\%s", device, saveFileName.c_str());

        FILE* fHandle = fopen(finalSaveFileName, "rb");
        if (fHandle)
        {
            sSaveDataRaw* pNewGameState = new sSaveDataRaw;
            fread(pNewGameState, sizeof(sSaveDataRaw), 1, fHandle);
            fclose(fHandle);
            return pNewGameState;
        }

        return NULL;]=]
    [=[        sSaveDataRaw* pNewGameState = new sSaveDataRaw;
        if (lagiAzelSaveReadGrowth(device, saveFileName.c_str(),
                pNewGameState, sizeof(sSaveDataRaw), offsetof(sSaveDataRaw, mC_mainGameState) + offsetof(s_mainGameState, gameStats) + offsetof(s_gameStats, m24_growth)) == 0)
            return pNewGameState;
        delete pNewGameState;
        return NULL;]=]
    source_text "${source_text}")
   string(REPLACE
    "                assert(0); //060196c4 this would create the icon for the disabled slot"
    "                auto* unavailable = createSubTask<sLagiUnavailableBackupDevice>(pThis);\n                unavailable->device = i;"
    source_text "${source_text}")
   string(REPLACE
    "        //clearSaveText(pThis->m10); // TODO: unload SAVE.FNT"
    "        lagiAzelUnloadFontByIndex(pThis->m10); // Native 06019BD4 calls 060250E6."
    source_text "${source_text}")
   string(REPLACE
    "            DisplayMenuMsg(stringArray[pThis->m14_selectedDevice]);\n        }\n        if (loadDrawSub1Sub0"
    "            DisplayMenuMsg(stringArray[pThis->m14_selectedDevice]);\n            return; // LAGI_SAVE_CANCEL_CURSOR: do not reactivate the hidden file cursor.\n        }\n        if (loadDrawSub1Sub0"
    source_text "${source_text}")
   if(NOT source_text MATCHES "LAGI_SAVE_CANCEL_CURSOR")
    message(FATAL_ERROR "Save file-selector cancellation adapter did not apply")
   endif()
   string(REPLACE
    "            pThis->m14 = 0;\n            pThis->m10_status++;\n        case 3:"
    "            pThis->m14 = 9; // LAGI_SAVE_SLOT_EXIT: native 060193AE\n            pThis->m10_status++;\n        case 3:"
    source_text "${source_text}")
   if(NOT source_text MATCHES "LAGI_SAVE_SLOT_EXIT")
    message(FATAL_ERROR "Save slot exit countdown adapter did not apply")
   endif()
   string(REPLACE
    "u16 saveMenuData_[]{"
    [=[// LAGI_UNAVAILABLE_BACKUP_DEVICE: native 060190BE/060190C8 task.
// COMMON.DAT 0020F724 supplies the covering sprite; 0020F770 is
// init data pointing to the device coordinates at 0020F764.
struct sLagiUnavailableBackupDevice : s_workAreaTemplate<sLagiUnavailableBackupDevice>
{
    static void Draw(sLagiUnavailableBackupDevice* pThis)
    {
        const auto spriteData = gCommonFile->getSaturnPtr(0x20F724);
        const s_menuSprite sprite = {
            readSaturnS16(spriteData), readSaturnS16(spriteData + 2),
            readSaturnS16(spriteData + 4), readSaturnS16(spriteData + 6)};
        const auto position = gCommonFile->getSaturnPtr(0x20F764) + pThis->device * 4;
        const auto& layer = graphicEngineStatus.m40BC_layersConfig[0];
        drawMenuSprite2(&sprite, readSaturnS16(position) - layer.scrollX,
            readSaturnS16(position + 2) - layer.scrollY, 0x500);
    }
    static TypedTaskDefinition* getTypedTaskDefinition()
    {
        static TypedTaskDefinition definition = {nullptr, nullptr, &Draw, nullptr};
        return &definition;
    }
    s32 device = 0;
};

u16 saveMenuData_[]{]=]
    source_text "${source_text}")
   string(REPLACE
    "                Unimplemented(); // TODO: setSoundOutputMode not yet implemented"
    "                // Audio output-mode restoration is deferred until that Saturn option is exposed."
    source_text "${source_text}")
   string(REPLACE
    "        Unimplemented();\n    }\n\n    // 06019bd4"
    "    }\n\n    // 06019bd4"
    source_text "${source_text}")
   string(REPLACE
    "            drawObjectName(locationTable[pSaveSlotInfo->m4_miniData.m2_location].c_str());"
    "            // LAGI_SAVE_LOCATION_BOUND\n            {\n                const auto location = static_cast<unsigned int>(pSaveSlotInfo->m4_miniData.m2_location);\n                drawObjectName(location < locationTable.size() ? locationTable[location].c_str() : \"Unknown location\");\n            }"
    source_text "${source_text}")
   string(REGEX MATCHALL "LAGI_SAVE_LOCATION_BOUND"
    lagi_save_location_matches "${source_text}")
   list(LENGTH lagi_save_location_matches lagi_save_location_count)
   if(NOT lagi_save_location_count EQUAL 1)
    message(FATAL_ERROR "Save location bound patch did not apply exactly once")
   endif()
   # Upstream's overwrite dialog is a stub that immediately proceeds to the
   # write. Restore the pending confirmation state without replacing the
   # native save task or touching existing files during startup/diagnostics.
   string(REPLACE
    [=[        default:
            assert(0);
        }
    case 1:
        DisplayMenuMsg("Will erase old file. Execute?\n");
        Unimplemented(); pThis->m10_status = 3;
        //pThis->m10_status++;
        break;
    case 2:
        if (pThis->m14)
        {
            return;
        }
        if (pThis->m18 == 0)
        {
            *pThis->mC_pOperationResult = 1;
            pThis->getTask()->markFinished();
            return;
        }
        pThis->m10_status++;
        break;]=]
    [=[        default:
            assert(0);
        }
        return; // Do not fall through: an empty slot needs no overwrite prompt.
    case 1:
        // LAGI_SAVE_OVERWRITE_CONFIRM
        DisplayMenuMsg("Overwrite old file? Confirm: Yes / Cancel: No");
        pThis->m10_status = 2;
        return; // Never reuse the button edge that selected the slot.
    case 2:
    {
        const auto buttons = graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown;
        if (buttons & 1) // Cancel wins if both actions are pressed.
        {
            playSystemSoundEffect(1);
            *pThis->mC_pOperationResult = 1;
            pThis->getTask()->markFinished();
            return;
        }
        if (buttons & 6)
        {
            playSystemSoundEffect(0);
            pThis->m10_status = 3;
        }
        return;
    }]=]
    source_text "${source_text}")
   string(REPLACE
    [=[            case 1:
                displaySaveLocation(pThis, saveStrings);
                break;
            default:
                assert(0);]=]
    [=[            case 1:
                displaySaveLocation(pThis, saveStrings);
                break;
            case 2: // LAGI_SAVE_WRITE_FAILURE_RECOVERY
                // Keep the native failure message and slot selector usable.
                playSystemSoundEffect(5);
                break;
            default:
                assert(0);]=]
    source_text "${source_text}")
   string(REGEX MATCHALL "LAGI_SAVE_WRITE_FAILURE_RECOVERY"
    lagi_save_failure_matches "${source_text}")
   list(LENGTH lagi_save_failure_matches lagi_save_failure_count)
   if(NOT lagi_save_failure_count EQUAL 1)
    message(FATAL_ERROR "Save failure recovery patch did not apply exactly once")
   endif()
   string(REGEX MATCHALL "LAGI_SAVE_OVERWRITE_CONFIRM"
    lagi_save_confirm_matches "${source_text}")
   list(LENGTH lagi_save_confirm_matches lagi_save_confirm_count)
   if(NOT lagi_save_confirm_count EQUAL 1)
    message(FATAL_ERROR "Save overwrite confirmation patch did not apply exactly once")
   endif()
   string(REGEX MATCHALL
    "LAGI_(LOAD_SCREEN|SAVE_TASK|SAVE_SLOT_TASK|SAVE_PROGRESS)_ZERO_INIT"
    lagi_save_zero_init_matches
    "${source_text}")
   list(LENGTH lagi_save_zero_init_matches lagi_save_zero_init_match_count)
   if(NOT lagi_save_zero_init_match_count EQUAL 4)
    message(FATAL_ERROR
     "Save/load zero-init patches did not apply exactly four times: found "
     "${lagi_save_zero_init_match_count} matches")
   endif()
  elseif(relative_path STREQUAL "menu/inventoryMenu.cpp")
   string(REPLACE
    "void useInventoryItem(s_inventoryMenu* pThis)\n{\n    Unimplemented();\n}"
    [=[void inventoryMenuTaskDrawSub1(s_inventoryMenu* pThis);
void inventoryMenuTaskDrawSub2(s_inventoryMenu* pThis, s32 item);
void inventoryMenuTaskDrawSub0(s_inventoryMenu* pThis, s32 categoryId);
static s16 lagiInventoryBerserkBPCost(s16 baseCost);

static bool lagiInventoryConsumeHeal(eItems item)
{
    // Native 0600FAB8: authoritative nine-entry table at COMMON 00208A20.
    for (int i = 0; i < 9; ++i)
    {
        const auto entry = gCommonFile->getSaturnPtr(0x208A20) + i * 6;
        if (readSaturnS16(entry) != item) continue;
        const s16 hpHeal = readSaturnS16(entry + 2);
        const s16 bpHeal = readSaturnS16(entry + 4);
        auto& stats = mainGameState.gameStats;
        if (!mainGameState.consumables[item] ||
            ((!hpHeal || stats.m10_currentHP >= stats.mB8_maxHP) &&
             (!bpHeal || stats.m14_currentBP >= stats.mBA_maxBP)))
            return false;
        --mainGameState.consumables[item];
        const s32 hp = stats.m10_currentHP + hpHeal;
        const s32 bp = stats.m14_currentBP + bpHeal;
        stats.m10_currentHP = static_cast<s16>(hp > stats.mB8_maxHP ? stats.mB8_maxHP : hp);
        stats.m14_currentBP = static_cast<s16>(bp > stats.mBA_maxBP ? stats.mBA_maxBP : bp);
        return true;
    }
    return false;
}

static s16 lagiInventoryBerserkHeal(eItems item)
{
    // Native 06007432 table at 06042E3C; 060073F8 fixed-point scaling.
    s16 base = 0;
    switch (item)
    {
    case 0xAA: base = 400; break;
    case 0xAB: base = 900; break;
    case 0xAC: base = 20000; break;
    default: return 0;
    }
    const fixedPoint spr = FP_Div((s32)mainGameState.gameStats.mC2_dragonSpr, 200);
    const fixedPoint scale = fixedPoint(0xCCCC) + MTH_Mul(fixedPoint(0x6666), spr);
    const fixedPoint result = MTH_Mul(fixedPoint::fromInteger(base), scale);
    return static_cast<s16>((result.asS32() + 0x8000) >> 16);
}

void useInventoryItem(s_inventoryMenu* pThis)
{
    // LAGI_NATIVE_INVENTORY_WEAPON_USE: native 06018570 / 0601869E.
    const int index = pThis->m4_currentPageInItemList * 5 + pThis->m24_currentSelectedItemInCurrentItemPage;
    if (index < 0 || index >= pThis->m30_numItemsInCurrentCategory ||
        index >= static_cast<int>(pThis->m34_itemsInCurrentCategory.size()))
        return;
    const auto item = pThis->m34_itemsInCurrentCategory[index];
    if (!(getObjectListEntry(item)->m0_flags & pThis->m10))
    {
        playSystemSoundEffect(5);
        return;
    }
    if (pThis->m1C_selectedCategory == 3)
    {
        mainGameState.gameStats.mA_weaponType =
            mainGameState.gameStats.mA_weaponType == item ? static_cast<eItems>(0) : item;
        playSystemSoundEffect(7);
        inventoryMenuTaskDrawSub1(pThis);
        inventoryMenuTaskDrawSub2(pThis, item);
        return;
    }
    if (pThis->m1C_selectedCategory == 2)
    {
        // Native 06018634..06018694: no BP spent unless healing succeeds.
        auto& stats = mainGameState.gameStats;
        if (stats.m10_currentHP >= stats.mB8_maxHP)
        {
            playSystemSoundEffect(5);
            return;
        }
        const s16 heal = lagiInventoryBerserkHeal(item);
        const s16 cost = lagiInventoryBerserkBPCost(readSaturnS16(
            gCommonFile->getSaturnPtr(0x20C3F4) + 12 * item + 2));
        if (!heal || cost > stats.m14_currentBP)
        {
            playSystemSoundEffect(5);
            return;
        }
        stats.m14_currentBP -= cost;
        const s32 hp = stats.m10_currentHP + heal;
        stats.m10_currentHP = static_cast<s16>(hp > stats.mB8_maxHP ? stats.mB8_maxHP : hp);
        playSystemSoundEffect(stats.m1_dragonLevel == 8 ? 0x21 : 0x1A);
        return;
    }
    if (pThis->m1C_selectedCategory == 0)
    {
        if (!lagiInventoryConsumeHeal(item))
        {
            playSystemSoundEffect(5);
            return;
        }
        playSystemSoundEffect(mainGameState.gameStats.m1_dragonLevel == 8 ? 0x21 : 0x1A);
        inventoryMenuTaskDrawSub0(pThis, 0);
        if (pThis->m30_numItemsInCurrentCategory == 0)
        {
            pThis->m2C_hasCategoryAtLeastOneEntry[0] = 0;
            switchVdp2MenuTileToHightlighted(inventoryMenuSpriteTable[0], 2, 2, 0x630);
            displayInventoryCategoryDescription(pThis);
            return;
        }
        // Native 06018420 rebuilds around the consumed item's old position.
        // Bound that position when the removed item was the final row.
        const int selected = index < pThis->m30_numItemsInCurrentCategory
            ? index : pThis->m30_numItemsInCurrentCategory - 1;
        pThis->m4_currentPageInItemList = selected / 5;
        pThis->m24_currentSelectedItemInCurrentItemPage = selected % 5;
        pThis->m20_menuCursorCategory->m0_selectedEntry = -1;
        pThis->m28_menuCursorItem->m0 = selected % 5;
        inventoryMenuTaskDrawSub1(pThis);
        inventoryMenuTaskDrawSub2(pThis, pThis->m34_itemsInCurrentCategory[selected]);
        return;
    }
    // Key-item native handlers remain to port.
    Unimplemented();
}]=]
    source_text "${source_text}")
   string(REPLACE
    "void inventoryMenuTaskDrawSub2(s_inventoryMenu* pThis, s32 param_2)\n{\n    Unimplemented();\n}"
    [=[void inventoryMenuTaskDrawSub2(s_inventoryMenu* pThis, s32 param_2)
{
    // LAGI_NATIVE_INVENTORY_DETAILS: native 06017F7A..06018052.
    setupVDP2StringRendering(3, 0x38, 0x26, 4);
    clearVdp2TextArea();
    if (param_2 < 0) return;
    const auto item = static_cast<eItems>(param_2);
    vdp2StringContext.m0 = 0;
    auto printCommon = [](u32 address) {
        printVdp2String2(readSaturnString(gCommonFile->getSaturnPtr(address)).c_str());
    };
    if (pThis->m1C_selectedCategory == 2)
    {
        drawObjectName(item == 0
            ? readSaturnString(gCommonFile->getSaturnPtr(0x20D882)).c_str()
            : getObjectListEntry(item)->m8_description.c_str());
        vdp2StringContext.m4_cursorX = vdp2StringContext.mC_X;
        vdp2StringContext.m8_cursorY = vdp2StringContext.m10_Y + 2;
        // Original pointer table at 0604329C, indexed by Berserk page.
        static const u32 classes[6] = {0x20D896, 0x20D8AF, 0x20D8CE,
            0x20D8E9, 0x20D904, 0x20D925};
        printCommon(classes[pThis->m4_currentPageInItemList]);
        return;
    }
    drawObjectName(getObjectListEntry(item)->m8_description.c_str());
    if (pThis->m1C_selectedCategory != 3) return;
    vdp2StringContext.m4_cursorX = vdp2StringContext.mC_X;
    vdp2StringContext.m8_cursorY = vdp2StringContext.m10_Y + 2;
    drawObjectName(readSaturnString(gCommonFile->getSaturnPtr(0x20D86C)).c_str());
    s16 modifier = 0;
    for (const auto& weapon : weaponTable)
    {
        if (weapon.m0_weaponType < 0) break;
        if (weapon.m0_weaponType != item) continue;
        const u32 product = (static_cast<u32>(weapon.m4.asS32()) - 0x10000u) * 100u + 0x8000u;
        modifier = static_cast<s16>(product >> 16);
        break;
    }
    int width = 4;
    if (modifier > 0)
    {
        printCommon(modifier > 99 ? 0x20D87A : 0x20D87D);
        width = modifier > 99 ? 3 : 2;
    }
    printVdp2Number2(modifier, width);
    printCommon(0x20D877);
}]=]
    source_text "${source_text}")
   string(REPLACE
    "#include \"items.h\""
    "#include \"items.h\"\n#include \"battle/gunShotRootTask.h\""
    source_text "${source_text}")
   string(REPLACE
    "    case 2: // berserks\n        assert(0);\n        break;"
    [=[    case 2: // LAGI_NATIVE_BERSERK_ROWS: native 06017C62..06017C9E.
        while (*currentCategoryItemList >= 0)
        {
            const auto item = static_cast<eItems>(*currentCategoryItemList++);
            *psVar4++ = mainGameState.getItemCount(item) ? item : static_cast<eItems>(0);
        }
        break;]=]
    source_text "${source_text}")
   string(REPLACE
    "void inventoryPrintBerserk(s32, eItems, s32)\n{\n    Unimplemented();\n}"
    [=[// Native 06007378; same fixed-point implementation as battleCommandMenu.cpp.
// That battle translation unit is not part of the Vita source set.
static s16 lagiInventoryBerserkBPCost(s16 baseCost)
{
    const fixedPoint spr = FP_Div((s32)mainGameState.gameStats.mC2_dragonSpr, 200);
    const fixedPoint reduction = MTH_Mul(fixedPoint(0x6666), spr);
    const fixedPoint result = MTH_Mul(fixedPoint::fromInteger(baseCost), fixedPoint(0x13333) - reduction);
    return (s16)((result.asS32() + 0x8000) >> 16);
}

void inventoryPrintBerserk(s32 row, eItems item, s32 contextFlags)
{
    // LAGI_NATIVE_BERSERK_PRINT: native 060181A0..06018284.
    const auto data = gCommonFile->getSaturnPtr(0x20C3F4) + 12 * item;
    const s16 cost = lagiInventoryBerserkBPCost(readSaturnS16(data + 2));
    if (item == 0) return;
    vdp2StringContext.m0 = 9;
    if ((getObjectListEntry(item)->m0_flags & contextFlags) &&
        mainGameState.gameStats.m1_dragonLevel < 8)
        vdp2StringContext.m0 = 0;
    displayObjectIcon(0, 0xC, row + 0x24, getObjectIcon(item));
    drawObjectName(getObjectListEntry(item)->m4_name.c_str());
    vdp2StringContext.m4_cursorX = vdp2StringContext.mC_X + 0x16;
    vdp2StringContext.m8_cursorY = vdp2StringContext.m10_Y + row +
        (row < 0 ? vdp2StringContext.m18_Height : 0);
    printVdp2Number2(cost, 3);
    printVdp2String2(readSaturnString(gCommonFile->getSaturnPtr(0x20D93C)).c_str());
}]=]
    source_text "${source_text}")
   set(inventory_delete_old "void inventoryMenuTaskDelete(s_inventoryMenu* pThis)\n{\n    Unimplemented();\n}")
   set(inventory_delete_new "void inventoryMenuTaskDelete(s_inventoryMenu* pThis)\n{\n    lagiAzelUnloadFontByIndex(pThis->mC); // LAGI_INVENTORY_FONT_DELETE: native 06018B4C.\n}")
   string(FIND "${source_text}" "${inventory_delete_old}" inventory_delete_position)
   if(inventory_delete_position LESS 0)
    message(FATAL_ERROR "Native inventory font cleanup target changed")
   endif()
   string(REPLACE "${inventory_delete_old}" "${inventory_delete_new}" source_text "${source_text}")
   string(REPLACE
    "        if (i < pThis->m30_numItemsInCurrentCategory) {"
    "        // LAGI_INVENTORY_PAGE_BOUND\n        const int itemIndex = 5 * pThis->m4_currentPageInItemList + i;\n        if (itemIndex >= 0 && itemIndex < pThis->m30_numItemsInCurrentCategory &&\n            itemIndex < static_cast<int>(pThis->m34_itemsInCurrentCategory.size())) {"
    source_text "${source_text}")
   string(REGEX MATCHALL "LAGI_INVENTORY_PAGE_BOUND"
    lagi_inventory_page_matches "${source_text}")
   list(LENGTH lagi_inventory_page_matches lagi_inventory_page_count)
   if(NOT lagi_inventory_page_count EQUAL 1)
    message(FATAL_ERROR "Inventory page bound patch did not apply exactly once")
   endif()
  elseif(relative_path STREQUAL "kernel/menuCursor.cpp")
   string(REPLACE
    "    if (pWorkArea->m0_selectedEntry < 0)\n        return;"
    "    if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 0x37)\n        PDS_Log(\"[MenuCursor] entry=%d blink=%d pressed=%04X\\n\", pWorkArea->m0_selectedEntry, pWorkArea->mC, graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown);\n    if (pWorkArea->m0_selectedEntry < 0)\n        return;"
    source_text "${source_text}")
   string(REPLACE
    "    if (pThis->m0 < 0)\n        return;"
    "    if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 0x37)\n        PDS_Log(\"[MenuCursor2] entry=%d frame=%d countdown=%d vsync=%d pressed=%04X\\n\", pThis->m0, pThis->m8, pThis->mC, vblankData.m14_numVsyncPerFrame, graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown);\n    if (pThis->m0 < 0)\n        return;"
    source_text "${source_text}")
   string(REPLACE
    "    pThis->m4 = pMenuData->m0;\n    pThis->m8 = pMenuData->m4;"
    "    // LAGI_MENU_CURSOR_ZERO_INIT\n    pThis->m0_selectedEntry = -1;\n    pThis->m4 = pMenuData->m0;\n    pThis->m8 = pMenuData->m4;\n    pThis->mC = 0;"
    source_text "${source_text}")
   string(REPLACE
    "    pThis->m4 = config;\n    pThis->mC = 2;"
    "    // LAGI_MENU_CURSOR2_ZERO_INIT\n    pThis->m0 = -1;\n    pThis->m4 = config;\n    pThis->m8 = 0;\n    pThis->mC = 2;"
    source_text "${source_text}")
   string(REGEX MATCHALL
    "LAGI_MENU_CURSOR2?_ZERO_INIT"
    lagi_menu_cursor_zero_init_matches
    "${source_text}")
   list(LENGTH lagi_menu_cursor_zero_init_matches lagi_menu_cursor_zero_init_match_count)
   if(NOT lagi_menu_cursor_zero_init_match_count EQUAL 2)
    message(FATAL_ERROR
     "Menu cursor zero-init patches did not apply exactly twice: found "
     "${lagi_menu_cursor_zero_init_match_count} matches")
   endif()
  endif()

  if(source_text STREQUAL original_text)
  message(FATAL_ERROR
   "Upstream Azel source no longer contains the expected PDS.h include: "
   "${relative_path}")
 endif()

 if(LAGI_BATTLE_NATIVE_BUILD AND relative_path STREQUAL "battle/BTL_A3/baldor.cpp")
  set(valley_defeat [=[        pThis->m40_enemyLifeMeterTask->m31 |= 1;
        pThis->m40_enemyLifeMeterTask->m31 |= 8;]=])
  string(FIND "${source_text}" "${valley_defeat}" valley_defeat_found)
  if(valley_defeat_found LESS 0)
   message(FATAL_ERROR "Valley life-meter defeat boundary changed")
  endif()
  string(REPLACE "${valley_defeat}"
   "        lagiBattleEnemyDefeated(pThis->m40_enemyLifeMeterTask);" source_text "${source_text}")
  set(source_text "#include \"lagi_battle_enemy_lifecycle.h\"\n${source_text}")
 endif()

 if(LAGI_CARAVAN_BUILD_SERVICES AND (relative_path STREQUAL "town/town.cpp" OR relative_path STREQUAL "kernel/moduleManager.cpp"))
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_dispatch.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_caravan_dispatch.cmake")
  if(relative_path STREQUAL "town/town.cpp")
   lagi_adapt_town_subscene_owner("${source_text}" source_text)
   if(LAGI_CARAVAN_ACTIVATE)
    lagi_adapt_caravan_town_dispatch("${source_text}" source_text)
   endif()
  elseif(LAGI_CARAVAN_ACTIVATE)
   lagi_adapt_caravan_module_dispatch("${source_text}" source_text)
  endif()
 endif()

 if(relative_path STREQUAL "town/townCutscene.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_voice.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_voice.cmake")
  lagi_adapt_native_town_voice("${source_text}" source_text)
 endif()
 if(relative_path STREQUAL "town/townScript.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_voice.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_voice.cmake")
  lagi_adapt_native_town_voice_script("${source_text}" source_text)
 endif()

 if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3 AND
    (relative_path STREQUAL "town/townScript.cpp" OR relative_path STREQUAL "town/cara/twn_cara.cpp"))
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_script.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_town_npc_script.cmake")
  if(relative_path STREQUAL "town/townScript.cpp")
   set(npc_script_zoah "${LAGI_AZEL_SOURCE_ROOT}/town/zoah/twn_zoah.cpp")
   set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${npc_script_zoah}")
   file(READ "${npc_script_zoah}" npc_script_zoah_text)
   lagi_make_town_npc_script_bodies("${original_text}" "${npc_script_zoah_text}" npc_script_bodies)
   string(APPEND source_text "\n#include \"lagi/native_town_npc_script.h\"\n${npc_script_bodies}")
  else()
   lagi_adapt_caravan_npc_script("${source_text}" source_text)
  endif()
 endif()

 if(LAGI_CARAVAN_BUILD_SERVICES AND relative_path STREQUAL "town/townScript.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_town_shop_presentation.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_town_shop_draw.inc")
  string(APPEND source_text "\n#include \"lagi_town_shop_presentation.inc\"\n#include \"lagi_town_shop_draw.inc\"\n")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/integration/lagi_town_shop_task.inc")
  string(APPEND source_text "\n#include \"lagi_town_shop_task.inc\"\n")
  # Yield the CURRENT interpreter invocation at the authored continuation.
  # Scheduler pausing alone only prevents future Update calls.
  set(shop_yield_anchor [=[            r14 = authoredNext;
            break;
        }]=])
  string(FIND "${source_text}" "${shop_yield_anchor}" shop_yield_first)
  string(FIND "${source_text}" "${shop_yield_anchor}" shop_yield_last REVERSE)
  if(shop_yield_first LESS 0 OR NOT shop_yield_first EQUAL shop_yield_last)
   message(FATAL_ERROR "Native shop VM yield anchor changed")
  endif()
  string(REPLACE "${shop_yield_anchor}" [=[            if(lagiShopOwnsScriptPause())return authoredNext;
            r14 = authoredNext;
            break;
        }]=] source_text "${source_text}")
  string(PREPEND source_text "static bool lagiShopOwnsScriptPause();\n")
 endif()
 if(LAGI_CARAVAN_SHOP_ACTIVATE AND relative_path STREQUAL "town/cara/twn_cara.cpp")
  set(shop_binding_anchor [=[        overlayScriptFunctions.m_twoArg[0x06075bf8] = {&townCamera_setup, "townCamera_setup"};]=])
  string(FIND "${source_text}" "${shop_binding_anchor}" shop_binding_first)
  string(FIND "${source_text}" "${shop_binding_anchor}" shop_binding_last REVERSE)
  if(shop_binding_first LESS 0 OR NOT shop_binding_first EQUAL shop_binding_last OR source_text MATCHES "0x06077[cC]80")
   message(FATAL_ERROR "Native Caravan shop binding anchor changed")
  endif()
  string(REPLACE "${shop_binding_anchor}" [=[        overlayScriptFunctions.m_twoArg[0x06075bf8] = {&townCamera_setup, "townCamera_setup"};
        overlayScriptFunctions.m_twoArg[0x06077c80] = {&lagiOpenNativeTownShop, "native town shop"};]=] source_text "${source_text}")
  string(APPEND source_text "\n")
  string(REPLACE "#include \"lagi/lagi_azel_upstream_prelude.h\"" "#include \"lagi/lagi_azel_upstream_prelude.h\"\ns32 lagiOpenNativeTownShop(s32,s32);" source_text "${source_text}")
 endif()

 string(REPLACE "/" "_" generated_name "${relative_path}")
 if(relative_path MATCHES "^battle/BTL_.*[.]cpp$" AND LAGI_BATTLE_NATIVE_BUILD)
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/battle_sky.cmake")
  lagi_battle_sky(source_text)
 endif()
 set(output_path "${LAGI_AZEL_GENERATED_ROOT}/${generated_name}")
 # Configuration/link-audit changes must not recompile every unchanged native
 # translation unit. Preserve the existing output timestamp when bytes match.
 set(existing_source_text "")
 if(EXISTS "${output_path}")
  file(READ "${output_path}" existing_source_text)
 endif()
 if(NOT existing_source_text STREQUAL source_text)
  file(WRITE "${output_path}" "${source_text}")
 endif()
 set_source_files_properties("${output_path}" PROPERTIES GENERATED TRUE)
 if(relative_path MATCHES "^battle/interpolators/")
  set_property(SOURCE "${output_path}" APPEND PROPERTY INCLUDE_DIRECTORIES
   "${LAGI_AZEL_SOURCE_ROOT}/battle/interpolators")
 endif()
 set(${out_var} "${output_path}" PARENT_SCOPE)
endfunction()

set(LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES
 PDS.cpp
 rootTask.cpp
 titleScreen.cpp
 o_title.cpp
 common.cpp
 common_generated.cpp
 dummy.cpp
 trigo.cpp
 3dEngine.cpp
 VDP1.cpp
 3dModels.cpp
 processModel.cpp
 VDP2.cpp
 menu_dragonMorph.cpp
 dragonData.cpp
 mainMenuDebugTasks.cpp
 menu/inventoryMenu.cpp
 collision.cpp
 kernel/grid.cpp
 kernel/fileBundle.cpp
 kernel/graphicalObject.cpp
 kernel/animation.cpp
 kernel/vdp1Allocator.cpp
 kernel/fade.cpp
 kernel/cinematicBarsTask.cpp
 kernel/dialogTask.cpp
 kernel/receiveItemTask.cpp
 kernel/moduleManager.cpp
 movie/movie.cpp
 kernel/loadSavegameScreen.cpp
 kernel/textDisplay.cpp
 items.cpp
 menu_dragon.cpp
 field.cpp
 field/fieldEncounterTask.cpp
 field/fieldCamera.cpp
 field/fieldDragon.cpp
 field/fieldPCMTask.cpp
 audio/pcmVoiceTask.cpp
 field/fieldVisibilityGrid.cpp
 field/fieldRadar.cpp
 field/fieldCutsceneTask.cpp
 field/fieldCutsceneTask2.cpp
 field/fieldCutsceneTask3.cpp
 field/exitField.cpp
 field/fieldItemBoxDefinition.cpp
 field/fieldItemBox.cpp
 field/fieldItemBox_type0.cpp
 field/fieldItemBox_type1.cpp
 field/fieldItemBox_type2.cpp
 field/fieldSavePoint.cpp
 field/fieldParticlePool.cpp
 field/fieldDebrisScatter.cpp
 field/battleStart.cpp
 field/fieldDragonMovement.cpp
 field/fieldDragonInput.cpp
 field/fieldDialog.cpp
 field/fieldScriptWaitTask.cpp
 field/dragonLightWingEvolution.cpp
 field/field_a3/a3_0_task4.cpp
 field/field_a3/a3_2_crashedImperialShip.cpp
 field/field_a3/a3_background_layer.cpp
 field/field_a3/a3_birds.cpp
 field/field_a3/a3_crane_lower.cpp
 field/field_a3/a3_crane_upper.cpp
 field/field_a3/a3_dynamic_mine_cart.cpp
 field/field_a3/a3_fan.cpp
 field/field_a3/a3_flag.cpp
 field/field_a3/a3_static_mine_cart.cpp
 field/field_a3/a3_waterfall.cpp
 field/field_a3/o_fld_a3.cpp
 field/field_a3/o_fld_a3_0.cpp
 field/field_a3/o_fld_a3_1.cpp
 field/field_a3/o_fld_a3_2.cpp
 field/field_a3/o_fld_a3_3.cpp
 field/field_a3/o_fld_a3_4.cpp
 field/field_a3/o_fld_a3_5.cpp
 field/field_a3/o_fld_a3_6.cpp
 field/field_a3/o_fld_a3_7.cpp
 field/field_a3/o_fld_a3_8.cpp
 field/field_a3/o_fld_a3_9.cpp
 field/field_a3/o_fld_a3_A.cpp
 field/field_a3/o_fld_a3_B.cpp
 field/field_a3/o_fld_a3_C.cpp
 LCS.cpp
 field/field_d5/o_fld_d5.cpp
 field/field_d5/d5_nameEntry.cpp
 field/field_d5/d5_particles.cpp
 field/field_d5/d5_starfield.cpp
 field/field_d5/d5_gameOver.cpp
 dragonMorphing.cpp
 dragonRider.cpp
 battle/battleManager.cpp
 battle/battleDebugList.cpp
 battle/battleOverlay.cpp
 battle/battlePowerGauge.cpp
 battle/gunShotRootTask.cpp
 kernel/menuSprite.cpp
 kernel/menuCursor.cpp
 kernel/flagEditor.cpp
 shared/vdp2PlaneTask.cpp
 battle/BTL_A3/BTL_A3_map6.cpp
 audio/systemSounds.cpp
 town/townCutscene.cpp
 town/town.cpp
 town/townScript.cpp
 town/townEdge.cpp
 town/townMainLogic.cpp
 town/townCamera.cpp
 town/townLCS.cpp
 town/collisionRegistry.cpp
 kernel/worldGrid.cpp
 # E006 is Azel's native destination after the first FLD_A3 flight segment.
 # Its VDP2 background task is shared with the upstream excavation overlay.
 town/exca/twn_exca.cpp
 town/excaEntity.cpp
 town/townDragon.cpp
 town/e006/twn_e006.cpp
 town/ruin/twn_ruin.cpp
 town/ruin/twn_ruin_lock.cpp
)

if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES
  town/camp/twn_camp.cpp
  town/camp/campVdp2Plane.cpp
  town/camp/campDragon.cpp
  town/camp/campDragonNameEntry.cpp)
endif()
if(LAGI_CARAVAN_BUILD_SERVICES)
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES town/cara/twn_cara.cpp)
endif()
if(LAGI_BATTLE_NATIVE_BUILD)
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES town/e011/twn_e011.cpp town/e014/twn_e014.cpp)
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES
  battle/BTL_A3_2/BTL_A3_2.cpp
  battle/BTL_A3_2/BTL_A3_2_data.cpp
  battle/BTL_A3_2/BTL_A3_2_map.cpp
  battle/BTL_A3_2/BTL_A3_2_particles.cpp
  battle/BTL_A3_2/Arachnoth.cpp
  battle/BTL_A3_2/ArachnothSubPart.cpp
  battle/BTL_A3_2/ArachnothTentacle.cpp)
 file(READ "${LAGI_AZEL_SOURCE_ROOT}/kernel/rayDisplay.cpp" battle_ray_source)
 string(FIND "${battle_ray_source}" "s32 rayComputeDisplayMatrix_fixedWidth(" battle_ray_begin)
 string(FIND "${battle_ray_source}" "void sendRaySegmentToVdp1(" battle_ray_end)
 if(battle_ray_begin LESS 0 OR battle_ray_end LESS battle_ray_begin)
  message(FATAL_ERROR "Native battle ray projection boundary changed")
 endif()
 math(EXPR battle_ray_length "${battle_ray_end}-${battle_ray_begin}")
 string(SUBSTRING "${battle_ray_source}" ${battle_ray_begin} ${battle_ray_length} battle_ray_projection)
 set(battle_ray_include "${CMAKE_CURRENT_BINARY_DIR}/lagi_battle_ray_projection.inc")
 set(battle_ray_existing "")
 if(EXISTS "${battle_ray_include}")
  file(READ "${battle_ray_include}" battle_ray_existing)
 endif()
 if(NOT battle_ray_existing STREQUAL battle_ray_projection)
  file(WRITE "${battle_ray_include}" "${battle_ray_projection}")
 endif()
 string(FIND "${battle_ray_projection}" "s32 rayComputeDisplayMatrix_2Width(" world_ray_end)
 if(world_ray_end LESS 0)
  message(FATAL_ERROR "Native world-ray projection boundary changed")
 endif()
 string(SUBSTRING "${battle_ray_projection}" 0 ${world_ray_end} world_ray_projection)
 string(FIND "${world_ray_projection}" "isGunShotVisible(param_1, param_3)" world_ray_visibility)
 if(world_ray_visibility LESS 0)
  message(FATAL_ERROR "Native world-ray depth clip call changed")
 endif()
 string(REPLACE "s32 rayComputeDisplayMatrix_fixedWidth(" "static s32 lagiWorldRayProjection(" world_ray_projection "${world_ray_projection}")
 string(REPLACE "isGunShotVisible(param_1, param_3)" "lagiWorldRayClipDepth(param_1, param_3)" world_ray_projection "${world_ray_projection}")
 set(world_ray_include "${CMAKE_CURRENT_BINARY_DIR}/lagi_world_ray_projection.inc")
 set(world_ray_existing "")
 if(EXISTS "${world_ray_include}")
  file(READ "${world_ray_include}" world_ray_existing)
 endif()
 if(NOT world_ray_existing STREQUAL world_ray_projection)
  file(WRITE "${world_ray_include}" "${world_ray_projection}")
 endif()
 # Real native dependencies, generated through the same Vita adapter boundary.
 # Dispatch remains disabled until the engine/overlay lifecycle is complete.
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES
  battle/battleEngine.cpp
  battle/battleEngineSub0.cpp
  battle/battleEngineSub1.cpp
  battle/battleMainTask.cpp
  battle/battleGenericData.cpp
  battle/battleDragon.cpp
  battle/battleGrid.cpp
  battle/BTL_A3/BTL_A3.cpp
  battle/BTL_A3/BTL_A3_data.cpp
  battle/BTL_T0/BTL_T0.cpp
  battle/interpolators/FPInterpolator.cpp
  battle/interpolators/vec2FPInterpolator.cpp
  kernel/monsterPart.cpp
 )
 # Include the real shared battle services and every A3 formation/environment
 # module, rather than replacing unresolved engine factories with stubs.
 file(GLOB LAGI_BATTLE_SHARED_AND_A3 CONFIGURE_DEPENDS
  RELATIVE "${LAGI_AZEL_SOURCE_ROOT}"
  "${LAGI_AZEL_SOURCE_ROOT}/battle/*.cpp"
  "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A3/*.cpp")
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES ${LAGI_BATTLE_SHARED_AND_A3})
 file(GLOB LAGI_TUTORIAL_A7_SOURCES CONFIGURE_DEPENDS
  RELATIVE "${LAGI_AZEL_SOURCE_ROOT}"
  "${LAGI_AZEL_SOURCE_ROOT}/field/field_a7/*.cpp")
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES ${LAGI_TUTORIAL_A7_SOURCES})
 if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
  # Keep all native A5 subfields and their shared object/environment services.
  # Do not replace unlinked factories with stubs or redirect Garil to A3.
  file(GLOB LAGI_WORLD_A5_SOURCES CONFIGURE_DEPENDS
   RELATIVE "${LAGI_AZEL_SOURCE_ROOT}"
   "${LAGI_AZEL_SOURCE_ROOT}/field/field_a5/*.cpp")
  list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES ${LAGI_WORLD_A5_SOURCES})
  # The A5 PRG family (normal desert, Rahab, and Zusu) uses the existing
  # native battle main-task/engine path; compile the original Azel modules.
  file(GLOB LAGI_BATTLE_A5_SOURCES CONFIGURE_DEPENDS
   RELATIVE "${LAGI_AZEL_SOURCE_ROOT}"
   "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A5/*.cpp")
  list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES ${LAGI_BATTLE_A5_SOURCES})
  list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES
   field/fieldModelRender.cpp field/fieldAnimRingSubTask.cpp)
  if(LAGI_FORBIDDEN_ZONE)
   list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES field/fieldHorizon.cpp
    battle/BTL_A7/BTL_A7.cpp battle/BTL_A7/BTL_A7_data.cpp battle/BTL_A7/BTL_A7_env.cpp)
  endif()
 endif()
 list(APPEND LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES field/fieldSpline.cpp field/fieldBeamSpark.cpp)
 list(REMOVE_DUPLICATES LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES)
endif()

set(LAGI_AZEL_UPSTREAM_SOURCES)
foreach(relative_source IN LISTS LAGI_AZEL_TOWN_RUNTIME_RELATIVE_SOURCES)
 lagi_prepare_upstream_azel_source("${relative_source}" generated_source)
 list(APPEND LAGI_AZEL_UPSTREAM_SOURCES "${generated_source}")
endforeach()

# DSP native corpus is optional. Empty corpus keeps the interpreter available.
set(LAGI_DSP_CORPUS "${CMAKE_SOURCE_DIR}/dsp_programs" CACHE PATH "Local LDSP capture directory")
find_program(LAGI_DSP_PYTHON NAMES python python3 HINTS "$ENV{USERPROFILE}/.cache/codex-runtimes/codex-primary-runtime/dependencies/python")
if(NOT LAGI_DSP_PYTHON)
 message(FATAL_ERROR "DSP generation needs Python 3; set LAGI_DSP_PYTHON to its executable")
endif()
file(GLOB_RECURSE LAGI_DSP_CAPTURES CONFIGURE_DEPENDS "${LAGI_DSP_CORPUS}/*.ldsp")
set(LAGI_DSP_AOT "${CMAKE_BINARY_DIR}/lagi_dsp_aot.inc")
add_custom_command(OUTPUT "${LAGI_DSP_AOT}"
 COMMAND "${LAGI_DSP_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/generate_scspdsp_aot.py"
  --corpus "${LAGI_DSP_CORPUS}" --output "${LAGI_DSP_AOT}"
 DEPENDS "${CMAKE_SOURCE_DIR}/tools/generate_scspdsp_aot.py"
  "${CMAKE_SOURCE_DIR}/src/integration/lagi_dsp_fields.def" ${LAGI_DSP_CAPTURES}
 VERBATIM)
file(READ "${CMAKE_SOURCE_DIR}/extern/Azel/ThirdParty/aosdk/eng_ssf/scsp.c" lagi_scsp_source)
set(lagi_dsp_init_anchor "memset(SCSP,0,sizeof(*SCSP));")
string(FIND "${lagi_scsp_source}" "${lagi_dsp_init_anchor}" lagi_dsp_init_match)
string(FIND "${lagi_scsp_source}" "${lagi_dsp_init_anchor}" lagi_dsp_init_last REVERSE)
if(lagi_dsp_init_match LESS 0 OR NOT lagi_dsp_init_match EQUAL lagi_dsp_init_last)
 message(FATAL_ERROR "SCSP DSP initialization anchor changed")
endif()
string(REPLACE
 "${lagi_dsp_init_anchor}"
 "${lagi_dsp_init_anchor}\n\t\tSCSPDSP_Init(&SCSP->DSP);"
 lagi_scsp_source "${lagi_scsp_source}")
set(lagi_mpro_anchor "*((unsigned short *) (SCSP->DSP.MPRO+(addr-0x800)/2))=val;")
string(FIND "${lagi_scsp_source}" "${lagi_mpro_anchor}" lagi_mpro_match)
string(FIND "${lagi_scsp_source}" "${lagi_mpro_anchor}" lagi_mpro_last REVERSE)
if(lagi_mpro_match LESS 0 OR NOT lagi_mpro_match EQUAL lagi_mpro_last)
 message(FATAL_ERROR "SCSP MPRO write hook anchor changed")
endif()
# Step 2B: bounded sample of illegal IRA writes; retain original assignment and Start trigger.
string(REPLACE "${lagi_mpro_anchor}" "{ static unsigned lagi_bad_ira_total, lagi_bad_ira_batch; if (LAGI_AUDIO_DIAGNOSTICS && addr == 0xBF0) lagi_bad_ira_batch = 0; if (SCSP->DSP.MPRO[(addr-0x800)/2] != val) { if (LAGI_AUDIO_DIAGNOSTICS && ((addr-0x800) & 7) == 2 && ((val >> 6) & 0x3F) >= 0x32 && lagi_bad_ira_batch < 4 && lagi_bad_ira_total < 64) { ++lagi_bad_ira_batch; ++lagi_bad_ira_total; lagi_dsp_log(\"[LagiDSPWrite] pc=%06X addr=%03X step=%u old=%04X new=%04X IRA=%02X\\n\", (unsigned)m68k_get_reg(0,M68K_REG_PC), (unsigned)addr, (unsigned)((addr-0x800)/8), (unsigned)SCSP->DSP.MPRO[(addr-0x800)/2], (unsigned)val, (unsigned)((val >> 6) & 0x3F)); } lagi_dsp_program_written(&SCSP->DSP); } ${lagi_mpro_anchor} }" lagi_scsp_source "${lagi_scsp_source}")
set(LAGI_SCSP_SERVICE "${CMAKE_BINARY_DIR}/lagi_scsp_service.c")
file(WRITE "${LAGI_SCSP_SERVICE}" "#include \"lagi_dsp_platform.h\"\n#include \"eng_ssf/m68k.h\"\n${lagi_scsp_source}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/extern/Azel/ThirdParty/aosdk/eng_ssf/scsp.c")

add_executable(lagi
 src/main.cpp
 src/platform/vita/vita_platform.cpp
 src/platform/vita/vita_input.cpp
 src/platform/vita/vita_filesystem.cpp
 src/platform/vita/vita_log.cpp
 src/platform/vita/iso9660.cpp
 src/platform/vita/neptune_renderer.cpp
 ${LAGI_COLOR_V_OBJ}
 ${LAGI_COLOR_F_OBJ}
 ${LAGI_GOURAUD_MESH_OBJECTS}
 ${LAGI_GOURAUD_DEBUG_F_OBJ}
 ${LAGI_TEXTURED_LIT_F_OBJ}
 ${LAGI_TEXTURED_LIT_OPAQUE_F_OBJ}
 ${LAGI_TEXTURED_LIT_HALF_F_OBJ}
 ${LAGI_TEXTURED_LIT_NEWTON_F_OBJ}
 ${LAGI_TEXTURED_PAYLOAD_PROBE_F_OBJ}
 ${LAGI_TEXTURED_GOURAUD_NOINVERSE_F_OBJ}
 ${LAGI_TEXTURED_GOURAUD_NOQUANT_F_OBJ}
 ${LAGI_TEXTURED_RGB555_NOGOURAUD_F_OBJ}
 ${LAGI_TEXTURED_GOURAUD_FINALQUANT_F_OBJ}
 ${LAGI_TEXTURED_GOURAUD_SCANLINE_F_OBJ}
 ${LAGI_GOURAUD_SCANLINE_GRAY_F_OBJ}
 ${LAGI_GOURAUD_PAYLOAD_V_OBJ}
 ${LAGI_GPU_CORNER_OBJ}
 ${LAGI_GOURAUD_SUBDIV_V_OBJ}
 ${LAGI_TEXTURED_GOURAUD_SUBDIV_F_OBJ}
 ${LAGI_GOURAUD_SUBDIV_GRAY_F_OBJ}
 ${LAGI_TEXTURE_V_OBJ}
 ${LAGI_TEXTURE_F_OBJ}
 ${LAGI_STOCHASTIC_F_OBJ}
 ${LAGI_STOCHASTIC_GOURAUD_F_OBJ}
 ${LAGI_MESH_F_OBJ}
 ${LAGI_CINEPAK_F_OBJ}
 ${LAGI_VDP2_NBG_F_OBJ}
 ${LAGI_RGBA_PRESENT_OBJ}
 ${LAGI_SCENE_NBG0_OBJ}
 ${LAGI_SPRITE_COMPOSITE_OBJ}
 ${LAGI_RBG_RATIO_COMPOSITE_OBJ}
 ${LAGI_RBG_LINE_MAP_COMPOSITE_OBJ}
 ${LAGI_RBG_LINE_ROW_COMPOSITE_OBJ}
 $<$<BOOL:${LAGI_RBG_SIMPLE_ADD_COMPOSITE}>:${LAGI_RBG_SIMPLE_ADD_COMPOSITE_OBJ}>
 ${LAGI_RBG_DIAGNOSTIC_OBJ}
 ${LAGI_VDP2_UI_PRIORITY_OBJ}
 ${LAGI_NBG1_DOT_0_OBJ}
 ${LAGI_NBG1_DOT_1_OBJ}
 ${LAGI_COLOR_MESH_OBJ}
 ${LAGI_RBG_TILE_OBJ}
 ${LAGI_RBG_PAGES_OBJ}
 ${LAGI_RBG_ROWS_OBJ}
 ${LAGI_VDP2_RBG0_F_OBJ}
 src/platform/vita/vita_audio.cpp
 src/platform/vita/frontend_music.cpp
 src/frontend_font.cpp
 src/platform/vita/frontend_font_vita.cpp
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kcpu.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopac.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopdm.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopnz.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kops.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/sat_hw.c
 ${LAGI_SCSP_SERVICE}
 ${LAGI_DSP_AOT}
 src/integration/lagi_scspdsp_predecoded.c
 src/integration/lagi_dsp_platform_vita.cpp
 src/movie/film_demuxer.cpp
 src/movie/cinepak_decoder.cpp
 src/movie/cinepak_sgx_decoder.cpp
 src/movie/movie_player.cpp
 src/integration/azel_movie_bridge.cpp
 src/integration/lagi_azel_movie_runtime.cpp
 src/integration/lagi_runtime.cpp
 src/integration/lagi_input_bridge.cpp
 src/integration/lagi_scene_bridge.cpp
 src/integration/lagi_diagnostics.cpp
 src/integration/lagi_render_bridge.cpp
 src/integration/lagi_live_model_adapter.cpp
 src/integration/lagi_direct_boot.cpp
 src/integration/lagi_town_bootstrap.cpp
 src/integration/lagi_town_runtime.cpp
 src/integration/lagi_town_collision.cpp
 src/integration/lagi_town_tasks.cpp
 src/integration/lagi_town_yes_no_vita.cpp
 src/integration/lagi_ruin_room_debug.cpp
 src/integration/lagi_edge_debug.cpp
 src/integration/lagi_fixedpoint_vita.cpp
 src/integration/lagi_heap_vita.cpp
 src/integration/lagi_task_vita.cpp
 src/integration/lagi_saturn_memory_vita.cpp
 src/integration/lagi_disc_file_vita.cpp
 src/integration/lagi_save_platform_vita.cpp
 src/integration/lagi_azel_books_menu.cpp
 src/integration/lagi_azel_books_resource.cpp
 src/integration/lagi_azel_map_menu.cpp
 src/integration/lagi_azel_map_context.cpp
 src/integration/lagi_map_menu_vita.cpp
 src/integration/lagi_map_parent_vita.cpp
 src/integration/lagi_map_parent_source_vita.cpp
 src/integration/lagi_map_message_vita.cpp
 src/integration/lagi_map_selection_vita.cpp
 src/integration/lagi_map_confirmation_vita.cpp
 src/integration/lagi_map_transition_vita.cpp
 src/integration/lagi_map_availability_vita.cpp
 src/integration/lagi_map_resources_vita.cpp
 src/integration/lagi_map_view_vita.cpp
 src/integration/lagi_azel_field_radar.cpp
 src/integration/lagi_azel_field_navigator.cpp
 src/integration/lagi_system_menu_vita.cpp
 src/integration/lagi_common_overlay_vita.cpp
 src/integration/lagi_sound_table_vita.cpp
 src/integration/lagi_dragon_common_vita.cpp
 src/integration/lagi_hotpoint_vita.cpp
 src/integration/lagi_audio_vita.cpp
 src/integration/lagi_renderer_host_vita.cpp
 src/integration/lagi_vdp1_animated_quad_vita.cpp
 ${LAGI_AZEL_UPSTREAM_SOURCES}
)

if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
 target_sources(lagi PRIVATE src/integration/lagi_world_map_panels.cpp)
endif()

# Neptune performs the measured field transforms, lighting, material decoding
# and submission preparation. Bring-up configurations often have no build type,
# so make its optimization explicit rather than depending on Release flags.
# Keep floating-point operation order; hardware A/B can disable this separately.
option(LAGI_MENU_BACKING_CACHE "Reuse exact unchanged two-plane menu backing textures" ON)
target_compile_definitions(lagi PRIVATE LAGI_MENU_BACKING_CACHE=$<BOOL:${LAGI_MENU_BACKING_CACHE}>)
option(LAGI_OPTIMIZE_NEPTUNE "Optimize Neptune CPU renderer" ON)
option(LAGI_NEPTUNE_O3 "Test -O3 instead of -O2 for the Neptune renderer only" OFF)
if(LAGI_NEPTUNE_O3 AND NOT LAGI_OPTIMIZE_NEPTUNE)
 message(FATAL_ERROR "LAGI_NEPTUNE_O3 requires LAGI_OPTIMIZE_NEPTUNE")
endif()
if(LAGI_OPTIMIZE_NEPTUNE)
 set(_lagi_neptune_opt_level -O2)
 if(LAGI_NEPTUNE_O3)
  set(_lagi_neptune_opt_level -O3)
 endif()
 set_source_files_properties(
  src/platform/vita/neptune_renderer.cpp
  PROPERTIES COMPILE_OPTIONS "${_lagi_neptune_opt_level};-fno-fast-math;-ffp-contract=off"
             COMPILE_DEFINITIONS "LAGI_NEPTUNE_OPTIMIZED=1"
 )
else()
 set_source_files_properties(
  src/platform/vita/neptune_renderer.cpp
  PROPERTIES COMPILE_DEFINITIONS "LAGI_NEPTUNE_OPTIMIZED=0"
 )
endif()

# Isolated A/B candidate: do not change native simulation or renderer shaders.
# Default OFF until a matched hardware encounter establishes benefit/correctness.
option(LAGI_OPTIMIZE_RENDER_BRIDGE "Experiment: optimize Lagi scene submission bridge" ON)
if(LAGI_OPTIMIZE_RENDER_BRIDGE)
 set_source_files_properties(src/integration/lagi_render_bridge.cpp
  PROPERTIES COMPILE_OPTIONS "-O2;-fwrapv;-fno-strict-aliasing;-fno-fast-math;-ffp-contract=off"
             COMPILE_DEFINITIONS "LAGI_RENDER_BRIDGE_OPTIMIZED=1")
else()
 set_source_files_properties(src/integration/lagi_render_bridge.cpp
  PROPERTIES COMPILE_DEFINITIONS "LAGI_RENDER_BRIDGE_OPTIMIZED=0")
endif()

# The SCSP DSP interpreter is the measured native-audio hotspot. Optimize only
# the Lagi-owned replacement; keep the rest of the bring-up build unchanged.
set_source_files_properties(
 src/integration/lagi_scspdsp_predecoded.c
 PROPERTIES COMPILE_OPTIONS "-O2"
)

# Optimize the native SCSP slot mixer and hardware service independently from
# the DSP interpreter so each audio-stage gain remains hardware-testable.
set_source_files_properties(
 extern/Azel/ThirdParty/aosdk/eng_ssf/sat_hw.c
 ${LAGI_SCSP_SERVICE}
 PROPERTIES COMPILE_OPTIONS "-O2"
)

# The 68K service consumes most of the remaining per-quantum budget. Keep its
# optimization isolated from both the SCSP checkpoint and the rest of Lagi.
set_source_files_properties(
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kcpu.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopac.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopdm.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kopnz.c
 extern/Azel/ThirdParty/aosdk/eng_ssf/m68kops.c
 PROPERTIES COMPILE_OPTIONS "-O2"
)

target_compile_definitions(lagi PRIVATE LAGI_BATTLE_HUD_EXTENSIONS=$<BOOL:${LAGI_BATTLE_HUD_EXTENSIONS}>)
target_include_directories(lagi BEFORE PRIVATE "${LAGI_AZEL_GENERATED_ROOT}")
target_include_directories(lagi PRIVATE include
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/town"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/town/ruin"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/town/exca"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/town/e006"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/town/e011"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/kernel"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/audio"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/ThirdParty/aosdk"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/ThirdParty/aosdk/eng_ssf"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/shared"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/field"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/field/field_a3"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/field/field_a5"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/field/field_a7"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/field/field_d5"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/battle"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/battle/BTL_A3"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/battle/BTL_A3_2"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/battle/BTL_A5"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib/menu"
 "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel"
)
target_compile_definitions(lagi PRIVATE LAGI_PLATFORM_VITA=1 LAGI_NEPTUNE_RENDERER=1 USE_NULL_RENDERER=1 SHIPPING_BUILD=1 LAGI_FULLRES=$<BOOL:${LAGI_FULLRES}> LAGI_STOCHASTIC_FILTER=$<BOOL:${LAGI_STOCHASTIC_FILTER}> LAGI_DITHER_LOOKUP=$<BOOL:${LAGI_DITHER_LOOKUP}>)
target_compile_definitions(lagi PRIVATE LAGI_E021_ACTIVATE=$<BOOL:${LAGI_E021_ACTIVATE}>)
target_compile_definitions(lagi PRIVATE LAGI_VDP2_SPRITE_COMPOSITE=$<BOOL:${LAGI_VDP2_SPRITE_COMPOSITE}>)
target_compile_definitions(lagi PRIVATE LAGI_GPU_PASS_TIMING=$<BOOL:${LAGI_GPU_PASS_TIMING}>)
# P1.4B.9 accepted pacing for fresh production caches. Preserve explicit
# overrides and allow fresh diagnostic configurations to opt out.
set(_lagi_overlap ON)
if(LAGI_NATIVE_GPU_LIGHTING_AUDIT OR LAGI_GPU_PASS_TIMING OR LAGI_NATIVE_TEMPORAL_POINT)
  set(_lagi_overlap OFF)
endif()
option(LAGI_NATIVE_CLEAR_OVERLAP "Overlap sprite transfer clear with CPU lighting" ${_lagi_overlap})
option(LAGI_TEXT_BANK_TRIAL "Measure full text bank exchange with fixed clear overlap" OFF)
set(_lagi_exchange ON)
if(LAGI_TEXT_BANK_TRIAL OR LAGI_NATIVE_CLEAR_TRIAL OR NOT LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY OR LAGI_VDP2_INCREMENTAL_VERIFY)
  set(_lagi_exchange OFF)
endif()
option(LAGI_TEXT_BANK_EXCHANGE "Exchange complete native text snapshots continuously" ${_lagi_exchange})
if(LAGI_TEXT_BANK_EXCHANGE AND (LAGI_TEXT_BANK_TRIAL OR LAGI_NATIVE_CLEAR_TRIAL))
  message(FATAL_ERROR "Fixed text exchange cannot be combined with an alternating trial")
endif()
if(LAGI_TEXT_BANK_EXCHANGE OR LAGI_TEXT_BANK_TRIAL)
  if(NOT LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY OR LAGI_VDP2_INCREMENTAL_VERIFY)
    message(FATAL_ERROR "Text exchange requires incremental snapshot copy without verification")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_TEXT_BANK_EXCHANGE=1)
endif()
if(LAGI_TEXT_BANK_TRIAL)
  if(NOT LAGI_NATIVE_CLEAR_OVERLAP OR LAGI_NATIVE_CLEAR_TRIAL)
    message(FATAL_ERROR "Text bank trial requires fixed clear overlap and incremental snapshot copy without verification")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_TEXT_BANK_TRIAL=1)
endif()
if(LAGI_NATIVE_CLEAR_TRIAL AND NOT LAGI_NATIVE_CLEAR_OVERLAP)
  message(FATAL_ERROR "Clear trial requires clear overlap")
endif()
if(LAGI_NATIVE_CLEAR_OVERLAP)
  if(LAGI_NATIVE_GPU_LIGHTING_AUDIT OR LAGI_GPU_PASS_TIMING OR LAGI_NATIVE_TEMPORAL_POINT)
    message(FATAL_ERROR "Use ordinary CPU lighting without pass drains for clear overlap")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_CLEAR_OVERLAP=1 LAGI_NATIVE_CLEAR_TRIAL=$<BOOL:${LAGI_NATIVE_CLEAR_TRIAL}>)
endif()
if(LAGI_NATIVE_TEMPORAL_POINT)
  if(NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR NOT LAGI_NATIVE_POINT_IDENTITY_EVAL OR
     LAGI_NATIVE_POINT_VIEW_REUSE OR LAGI_NATIVE_GPU_LIGHTING_AUDIT OR LAGI_NATIVE_INDEXED_LIGHTING_AUDIT)
    message(FATAL_ERROR "Temporal point reuse requires frame cache and identity evaluation without view reuse or GPU/indexed audits")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_TEMPORAL_POINT=1)
endif()
target_compile_definitions(lagi PRIVATE LAGI_GROUND_PROJECTION_TRACE=$<BOOL:${LAGI_GROUND_PROJECTION_TRACE}> LAGI_GROUND_EFFECT_DEPTH_BIAS=$<BOOL:${LAGI_GROUND_EFFECT_DEPTH_BIAS}> LAGI_NATIVE_SHADOW_PLANE_ALIGN=$<BOOL:${LAGI_NATIVE_SHADOW_PLANE_ALIGN}> LAGI_NATIVE_ORDERED_RANGE_INDEX=$<BOOL:${LAGI_NATIVE_ORDERED_RANGE_INDEX}> LAGI_NATIVE_PRIMARY_CORNER_CACHE=$<BOOL:${LAGI_NATIVE_PRIMARY_CORNER_CACHE}> LAGI_NATIVE_FRAME_CORNER_CACHE=$<BOOL:${LAGI_NATIVE_FRAME_CORNER_CACHE}> LAGI_NATIVE_POINT_IDENTITY_EVAL=$<BOOL:${LAGI_NATIVE_POINT_IDENTITY_EVAL}> LAGI_NATIVE_POINT_RANGE_REJECT=$<BOOL:${LAGI_NATIVE_POINT_RANGE_REJECT}> LAGI_NATIVE_RBG_RESOLVE_REUSE=$<BOOL:${LAGI_NATIVE_RBG_RESOLVE_REUSE}> LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE=$<BOOL:${LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE}> LAGI_NATIVE_SHADOW_TRACE=$<BOOL:${LAGI_NATIVE_SHADOW_TRACE}> LAGI_WORLD_SPRITE_TRACE=$<BOOL:${LAGI_WORLD_SPRITE_TRACE}>)
target_compile_definitions(lagi PRIVATE LAGI_BATTLE_VFX_TRACE=$<BOOL:${LAGI_BATTLE_VFX_TRACE}>)
target_compile_definitions(lagi PRIVATE LAGI_BATTLE_POSITION_TRACE=$<BOOL:${LAGI_BATTLE_POSITION_TRACE}>)
target_compile_definitions(lagi PRIVATE LAGI_BATTLE_MATRIX_TRACE=$<BOOL:${LAGI_BATTLE_MATRIX_TRACE}>)
target_compile_definitions(lagi PRIVATE LAGI_NATIVE_VIEW_EXACT_INVERSE=$<BOOL:${LAGI_NATIVE_VIEW_EXACT_INVERSE}>)
target_compile_definitions(lagi PRIVATE LAGI_VDP2_STAGING_TRACE=$<BOOL:${LAGI_VDP2_STAGING_TRACE}> LAGI_VDP2_DIRTY_AUDIT=$<BOOL:${LAGI_VDP2_DIRTY_AUDIT}>)
target_compile_definitions(lagi PRIVATE LAGI_VDP2_NEON_BLOCK_COMPARE=$<BOOL:${LAGI_VDP2_NEON_BLOCK_COMPARE}> LAGI_VDP2_INCREMENTAL_COMPARE=$<BOOL:${LAGI_VDP2_INCREMENTAL_COMPARE}> LAGI_VDP2_INCREMENTAL_VERIFY=$<BOOL:${LAGI_VDP2_INCREMENTAL_VERIFY}> LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY=$<BOOL:${LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY}>)
if(LAGI_VDP2_NEON_BLOCK_COMPARE)
 target_sources(lagi PRIVATE src/platform/vita/vdp2_block_equal.cpp)
 # Isolate CPU ISA/codegen changes from the rest of Neptune.
 set_source_files_properties(src/platform/vita/vdp2_block_equal.cpp
  PROPERTIES COMPILE_OPTIONS "-O3;-mfpu=neon")
endif()
target_compile_definitions(lagi PRIVATE LAGI_VDP1_REPLAY_SKIP_CLEAR=$<BOOL:${LAGI_VDP1_REPLAY_SKIP_CLEAR}> LAGI_VDP1_RETAIN_COLOR_PROBE=$<BOOL:${LAGI_VDP1_RETAIN_COLOR_PROBE}> LAGI_VDP1_DIRECT_RETAIN_COLOR=$<BOOL:${LAGI_VDP1_DIRECT_RETAIN_COLOR}>)
target_compile_definitions(lagi PRIVATE LAGI_AUDIO_DIAGNOSTICS=$<BOOL:${LAGI_AUDIO_DIAGNOSTICS}>)
target_compile_definitions(lagi PRIVATE LAGI_RBG_DECODED_PAGES=$<BOOL:${LAGI_RBG_DECODED_PAGES}>)
if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
 set_source_files_properties(
  "${LAGI_AZEL_GENERATED_ROOT}/town_camp_twn_camp.cpp"
  "${LAGI_AZEL_GENERATED_ROOT}/town_camp_campVdp2Plane.cpp"
  "${LAGI_AZEL_GENERATED_ROOT}/town_camp_campDragon.cpp"
  "${LAGI_AZEL_GENERATED_ROOT}/town_camp_campDragonNameEntry.cpp"
  PROPERTIES INCLUDE_DIRECTORIES "${LAGI_AZEL_SOURCE_ROOT}/town/camp")
endif()
if(LAGI_CARAVAN_BUILD_SERVICES)
 set_source_files_properties(
  "${LAGI_AZEL_GENERATED_ROOT}/town_cara_twn_cara.cpp"
  PROPERTIES INCLUDE_DIRECTORIES "${LAGI_AZEL_SOURCE_ROOT}/town/cara")
 # Retain the native entry and its transitive callback graph even though the
 # town dispatcher is still trimmed. An ordinary compile would not detect
 # unresolved dependencies hidden by --gc-sections.
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z21overlayStart_TWN_CARAP10s_workAreaj")
 # Also retain the shop service with runtime admission OFF, so the first
 # Vita build catches unresolved service dependencies before activation.
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z22lagiOpenNativeTownShopii")
endif()
target_compile_definitions(lagi PRIVATE LAGI_WORLD_MAP_BRINGUP=$<AND:$<BOOL:${LAGI_WORLD_MAP_BRINGUP}>,$<BOOL:${LAGI_BATTLE_EXECUTE_A3}>>)
target_compile_definitions(lagi PRIVATE LAGI_RBG_COEFFICIENT_ROWS=$<BOOL:${LAGI_RBG_COEFFICIENT_ROWS}>)
target_compile_definitions(lagi PRIVATE LAGI_RBG_LINE_COLOR_NATIVE_MAP=$<BOOL:${LAGI_RBG_LINE_COLOR_NATIVE_MAP}>)
target_compile_definitions(lagi PRIVATE LAGI_RBG_LINE_ROW_COMPOSITE=$<BOOL:${LAGI_RBG_LINE_ROW_COMPOSITE}>)
target_compile_definitions(lagi PRIVATE LAGI_RBG_SIMPLE_ADD_COMPOSITE=$<BOOL:${LAGI_RBG_SIMPLE_ADD_COMPOSITE}>)
target_compile_definitions(lagi PRIVATE LAGI_FIELD_MOTION_TRACE=$<BOOL:${LAGI_FIELD_MOTION_TRACE}>)
option(LAGI_NATIVE_DEFER_BASE_STREAMS "Defer redundant live Full base writes and retain identity indices" OFF)
if(LAGI_NATIVE_DEFER_BASE_STREAMS)
  set_property(SOURCE src/platform/vita/neptune_renderer.cpp APPEND PROPERTY
    COMPILE_DEFINITIONS LAGI_NATIVE_DEFER_BASE_STREAMS=1)
endif()
option(LAGI_FIELD_PERSISTENT_SLOTS "Preserve physical field subdivision slots across static membership changes" OFF)
if(LAGI_FIELD_PERSISTENT_SLOTS)
  if(NOT LAGI_FIELD_PLACEMENT_CACHE OR NOT LAGI_FIELD_SUBDIV_CACHE OR NOT LAGI_NATIVE_DEFER_BASE_STREAMS
     OR NEPTUNE_GEOMETRY_PAYLOAD_PROBE OR NEPTUNE_RESIDENT_SUBDIV_INDICES OR NEPTUNE_SPLIT_SUBDIV_STREAMS
     OR NEPTUNE_RESIDENT_MODEL_GEOMETRY)
    message(FATAL_ERROR "Persistent field slots require placement, subdivision and deferred base paths with canonical indices and interleaved geometry")
  endif()
  set_property(SOURCE src/platform/vita/neptune_renderer.cpp APPEND PROPERTY
    COMPILE_DEFINITIONS LAGI_FIELD_PERSISTENT_SLOTS=1)
endif()
option(LAGI_FIELD_PLACEMENT_PREP "Reuse fully preserved field placement preparation" OFF)
if(LAGI_FIELD_PLACEMENT_PREP)
  if(NOT LAGI_FIELD_PERSISTENT_SLOTS OR LAGI_FIELD_REBUILD_TRACE)
    message(FATAL_ERROR "Field placement preparation requires persistent slots without rebuild tracing")
  endif()
  set_property(SOURCE src/platform/vita/neptune_renderer.cpp APPEND PROPERTY
    COMPILE_DEFINITIONS LAGI_FIELD_PLACEMENT_PREP=1)
endif()
option(LAGI_FIELD_COMPACT_LOG "Keep field deadlines and correctness checks without detailed timing traces" OFF)
if(LAGI_FIELD_COMPACT_LOG)
  if(NOT LAGI_FIELD_PLACEMENT_PREP)
    message(FATAL_ERROR "Compact field logging requires placement preparation")
  endif()
  set_property(SOURCE src/platform/vita/neptune_renderer.cpp APPEND PROPERTY
    COMPILE_DEFINITIONS LAGI_FIELD_COMPACT_LOG=1)
endif()
option(LAGI_FIELD_REBUILD_TRACE "Join field cache and prepare work to display deadlines" OFF)
if(LAGI_FIELD_REBUILD_TRACE)
  if(NOT LAGI_FIELD_CACHE_TRACE OR NOT LAGI_FIELD_PLACEMENT_CACHE OR NOT LAGI_FIELD_SUBDIV_CACHE
     OR NOT LAGI_TEXT_BANK_EXCHANGE OR NOT LAGI_NATIVE_CLEAR_OVERLAP OR NEPTUNE_GEOMETRY_PAYLOAD_PROBE)
    message(FATAL_ERROR "Rebuild tracing requires fixed pacing, field caches and cache trace without the payload probe")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_FIELD_REBUILD_TRACE=1)
endif()
target_compile_definitions(lagi PRIVATE LAGI_FIELD_CACHE_TRACE=$<BOOL:${LAGI_FIELD_CACHE_TRACE}>)
target_compile_definitions(lagi PRIVATE LAGI_FIELD_PLACEMENT_CACHE=$<BOOL:${LAGI_FIELD_PLACEMENT_CACHE}>)
target_compile_definitions(lagi PRIVATE LAGI_FIELD_SUBDIV_CACHE=$<BOOL:${LAGI_FIELD_SUBDIV_CACHE}>)
target_compile_definitions(lagi PRIVATE LAGI_FIELD_TEXTURE_DECOUPLE=$<BOOL:${LAGI_FIELD_TEXTURE_DECOUPLE}>)
target_compile_definitions(lagi PRIVATE LAGI_FIELD_CRAM_REVERSE_INDEX=$<BOOL:${LAGI_FIELD_CRAM_REVERSE_INDEX}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_GEOMETRY_OBSERVE=$<BOOL:${NEPTUNE_GEOMETRY_OBSERVE}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_GEOMETRY_ARENA_PROBE=$<BOOL:${NEPTUNE_GEOMETRY_ARENA_PROBE}> NEPTUNE_GEOMETRY_ARENA_MIB=${NEPTUNE_GEOMETRY_ARENA_MIB})
 target_compile_definitions(lagi PRIVATE NEPTUNE_GEOMETRY_PAYLOAD_PROBE=$<BOOL:${NEPTUNE_GEOMETRY_PAYLOAD_PROBE}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_SUBDIV_INDICES=$<BOOL:${NEPTUNE_RESIDENT_SUBDIV_INDICES}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_SPLIT_SUBDIV_STREAMS=$<BOOL:${NEPTUNE_SPLIT_SUBDIV_STREAMS}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_SPLIT_SUBDIV_PRIMARY=$<BOOL:${NEPTUNE_SPLIT_SUBDIV_PRIMARY}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_MODEL_GEOMETRY=$<BOOL:${NEPTUNE_RESIDENT_MODEL_GEOMETRY}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_GEOMETRY_PROOFS=$<BOOL:${NEPTUNE_RESIDENT_GEOMETRY_PROOFS}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT=$<BOOL:${NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ=$<BOOL:${NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ}>)
 target_compile_definitions(lagi PRIVATE NEPTUNE_RESIDENT_PARTIAL_CERTIFIED=$<BOOL:${NEPTUNE_RESIDENT_PARTIAL_CERTIFIED}>)
 target_compile_definitions(lagi PRIVATE LAGI_NATIVE_BILLBOARD_BASIS_REUSE=$<BOOL:${LAGI_NATIVE_BILLBOARD_BASIS_REUSE}> LAGI_NATIVE_POINT_VIEW_REUSE=$<BOOL:${LAGI_NATIVE_POINT_VIEW_REUSE}> NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT=$<BOOL:${NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT}>)
 target_compile_definitions(lagi PRIVATE LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE=$<BOOL:${LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE}>)
 target_compile_definitions(lagi PRIVATE LAGI_NATIVE_MODEL_WORK_AUDIT=$<BOOL:${LAGI_NATIVE_MODEL_WORK_AUDIT}> LAGI_NATIVE_POINT_EXACT_QUOTIENT=$<BOOL:${LAGI_NATIVE_POINT_EXACT_QUOTIENT}> LAGI_NATIVE_POINT_NEON_ROTATE=$<BOOL:${LAGI_NATIVE_POINT_NEON_ROTATE}> LAGI_NATIVE_NEON_SHADE_GRID=$<BOOL:${LAGI_NATIVE_NEON_SHADE_GRID}>)
 if(LAGI_NATIVE_GPU_LIGHTING_AB)
  if(NOT LAGI_NATIVE_GPU_LIGHTING_AUDIT OR LAGI_GPU_PASS_TIMING OR
     LAGI_NATIVE_POINT_VIEW_REUSE OR LAGI_NATIVE_NEON_SHADE_GRID)
   message(FATAL_ERROR "Lighting comparison requires the GPU audit without competing timing or SIMD experiments")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_GPU_LIGHTING_AB=1)
 endif()
 if(LAGI_NATIVE_GPU_LIGHTING_AUDIT)
  if(NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR NOT LAGI_NATIVE_POINT_IDENTITY_EVAL OR
     LAGI_NATIVE_INDEXED_LIGHTING_AUDIT OR LAGI_NATIVE_MODEL_WORK_AUDIT OR
     LAGI_NATIVE_OCCLUSION_AUDIT OR LAGI_NATIVE_COARSE_AUDIT OR
     LAGI_NATIVE_POINT_NEON_ROTATE OR LAGI_NATIVE_POINT_EXACT_QUOTIENT)
   message(FATAL_ERROR "GPU lighting audit needs the scalar frame cache and no competing audits")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_GPU_LIGHTING_AUDIT=1)
 endif()
 if(LAGI_NATIVE_INDEXED_LIGHTING_AUDIT)
  if(NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR NOT LAGI_NATIVE_POINT_IDENTITY_EVAL OR
     LAGI_NATIVE_OCCLUSION_AUDIT OR LAGI_NATIVE_COARSE_AUDIT OR LAGI_NATIVE_MODEL_WORK_AUDIT OR
     LAGI_NATIVE_POINT_VIEW_REUSE OR LAGI_NATIVE_POINT_NEON_ROTATE OR LAGI_NATIVE_POINT_EXACT_QUOTIENT)
   message(FATAL_ERROR "Indexed lighting audit requires Build A frame corner/identity evaluation with other workload audits off")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_INDEXED_LIGHTING_AUDIT=1)
 endif()
 if(LAGI_NATIVE_COARSE_AUDIT)
  if(NOT LAGI_NATIVE_OCCLUSION_FAST_AUDIT OR NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR
     NOT LAGI_VDP1_RETAIN_COLOR_PROBE OR NOT LAGI_NATIVE_OCCLUSION_WINDING STREQUAL "1")
   message(FATAL_ERROR "Coarse audit requires fast audit, frame corner cache, retain probe and winding 1")
  endif()
  target_compile_definitions(lagi PRIVATE LAGI_NATIVE_COARSE_AUDIT=1)
 endif()
 target_compile_definitions(lagi PRIVATE LAGI_NATIVE_OCCLUSION_AUDIT=$<BOOL:${LAGI_NATIVE_OCCLUSION_AUDIT}> LAGI_NATIVE_OCCLUSION_FAST_AUDIT=$<BOOL:${LAGI_NATIVE_OCCLUSION_FAST_AUDIT}> LAGI_NATIVE_OCCLUSION_WINDING=${LAGI_NATIVE_OCCLUSION_WINDING})
if((LAGI_NATIVE_POINT_EXACT_QUOTIENT OR LAGI_NATIVE_POINT_NEON_ROTATE) AND
   (NOT LAGI_NATIVE_FRAME_CORNER_CACHE OR NOT LAGI_NATIVE_POINT_IDENTITY_EVAL))
 message(FATAL_ERROR "Native point arithmetic candidates require frame corner cache and identity evaluation")
endif()
if(LAGI_NATIVE_POINT_NEON_ROTATE OR LAGI_NATIVE_NEON_SHADE_GRID)
 target_sources(lagi PRIVATE src/platform/vita/native_point_neon.cpp)
 set_source_files_properties(src/platform/vita/native_point_neon.cpp
  PROPERTIES COMPILE_OPTIONS "-O3;-mfpu=neon;-fno-fast-math;-ffp-contract=off")
endif()
# Temporary bring-up aid only. The long-term target is the complete Azel
# runtime graph, not a Ruins-only binary. While enabled, this trims unreachable
# code so adapter work can proceed against the first playable scene without
# forcing every game subsystem to be integrated at once.
if(LAGI_AZEL_RUINS_LINK_TRIM)
 target_compile_options(lagi PRIVATE -ffunction-sections -fdata-sections)
 target_link_options(lagi PRIVATE -Wl,--gc-sections)
 if(LAGI_BATTLE_NATIVE_BUILD)
  target_sources(lagi PRIVATE src/platform/vita/vita_fatal_trace.cpp)
  target_link_options(lagi PRIVATE -Wl,--wrap=abort -Wl,--wrap=__assert_func -Wl,--wrap=__cxa_throw -Wl,--wrap=_ZSt21__glibcxx_assert_failPKciS0_S0_)
 endif()
endif()

# The converter appends SCE metadata to the executable segment. Default page
# alignment can leave too little space before data for some DSP corpus sizes.
target_link_options(lagi PRIVATE "-Wl,-T,${CMAKE_SOURCE_DIR}/tools/vita_sce_gap.ld")
if(LAGI_BATTLE_LINK_AUDIT)
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z32lagiCreateTutorialLaserEnemyTaskRK27LagiTutorialLaserEnemySpawn")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z32lagiCreateTutorialLaserFormationRK31LagiTutorialLaserFormationSpawn")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z28lagiDispatchTutorialModelHitjR17sBattleTargetable")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z26lagiInitTutorialLaserEnemyRK30LagiTutorialLaserEnemyInitViewiRK8sVec3_FP10sSaturnPtrRKSt5arrayIjLj4EEPFjPvESA_")
 target_link_options(lagi PRIVATE
  "-Wl,--undefined=_Z28lagiUpdateTutorialLaserEnemyRK26LagiTutorialLaserEnemyViewRK27LagiTutorialLaserEnemyHooks"
  "-Wl,--undefined=_Z29lagiUpdateTutorialModelMotionRK25LagiBattleModelMotionView")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z25lagiDrawBattleEnemyModelsRjsRK8sVec3_FPS2_RSt6vectorI9s_3dModelSaIS4_EE")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z32lagiUpdateBattleEnemyModelDamage25LagiBattleModelDamageViewRK26LagiBattleModelDamageHooks")
 target_link_options(lagi PRIVATE
  "-Wl,--undefined=_Z27lagiCreateBattleEnemyModelsP14s_workAreaCopyP12s_fileBundleRhRSt6vectorI9s_3dModelSaIS5_EE10sSaturnPtrh"
  "-Wl,--undefined=_Z31lagiInitBattleEnemyModelTargetsP14s_workAreaCopyjRSt6vectorI9s_3dModelSaIS2_EER26LagiBattleModelTargetStateRKSt5arrayIjLj4EE"
  "-Wl,--undefined=_Z33lagiRetireBattleEnemyModelTargetsP14s_workAreaCopyRjRSt6vectorI9s_3dModelSaIS3_EEPFvS0_E")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z19overlayStart_BTL_A3P10s_workArea")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z19overlayStart_BTL_T0P10s_workArea")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z31displayRaySegmentFromWorldSpaceP8sVec3_FPitttt")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z15beamSpark_spawnP10s_workAreaP13sBeamSparkArg")
 target_link_options(lagi PRIVATE "-Wl,--undefined=_Z23lagiDisplayWorldPolygonPK8sVec3_FPti")
endif()
set_property(TARGET lagi APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/tools/vita_sce_gap.ld")
set_property(SOURCE src/integration/lagi_runtime.cpp src/integration/lagi_input_bridge.cpp APPEND PROPERTY COMPILE_DEFINITIONS
 LAGI_BATTLE_BUILD_NATIVE=$<BOOL:${LAGI_BATTLE_NATIVE_BUILD}>
 LAGI_BATTLE_BUILD_EXECUTE_A3=$<BOOL:${LAGI_BATTLE_EXECUTE_A3}>
 LAGI_BATTLE_BUILD_LINK_AUDIT=$<BOOL:${LAGI_BATTLE_LINK_AUDIT}>)
option(LAGI_RECORD_AZEL_INPUT "Record per-update Azel input for Saturn replay" OFF)
if(LAGI_RECORD_AZEL_INPUT)
 set_property(SOURCE src/integration/lagi_input_bridge.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_RECORD_AZEL_INPUT=1)
endif()
target_include_directories(lagi PRIVATE "${CMAKE_BINARY_DIR}" "${CMAKE_SOURCE_DIR}/src/integration")
# Retain the legacy Musashi license notice in the executable. Metadata only.
target_sources(lagi PRIVATE src/integration/lagi_license_notice.c)
target_link_options(lagi PRIVATE "-Wl,--undefined=lagi_legacy_musashi_notice")
target_link_libraries(lagi m SceAppMgr_stub SceAudio_stub SceCtrl_stub SceDisplay_stub SceGxm_stub SceKernelThreadMgr_stub SceProcessmgr_stub SceSysmem_stub SceSysmodule_stub)
# VitaSDK libstdc++ uses a weak pthread_cancel reference to choose atomic
# shared/weak ownership updates. Native sceKernel threads don't pull pthread
# from its archive by themselves. Link the runtime as a unit so the probe and
# the other weak gthread operations resolve together.
target_link_libraries(lagi "-Wl,--whole-archive" pthread "-Wl,--no-whole-archive")
if(LAGI_BATTLE_NATIVE_BUILD)
 target_sources(lagi PRIVATE src/integration/lagi_battle_projectile_vita.cpp)
 target_sources(lagi PRIVATE src/integration/lagi_e021_tasks_vita.cpp)
 if(LAGI_E022_BUILD_SERVICES)
  target_sources(lagi PRIVATE src/integration/lagi_e022_tasks_vita.cpp)
 endif()
 target_sources(lagi PRIVATE src/integration/lagi_garil_story_worm.cpp)
 target_sources(lagi PRIVATE src/integration/lagi_native_field_cells.cpp src/integration/lagi_garil_mound.cpp)
 target_sources(lagi PRIVATE src/integration/lagi_native_vector_transition.cpp)
 target_sources(lagi PRIVATE src/integration/lagi_battle_models_vita.cpp src/integration/lagi_battle_rays_vita.cpp src/integration/lagi_world_ray_vita.cpp src/integration/lagi_world_polygon_vita.cpp src/integration/lagi_battle_graphics_vita.cpp src/integration/lagi_resident_video_vita.cpp src/integration/lagi_allocator_tables_vita.cpp src/integration/lagi_battle_damage_digits_vita.cpp)
 set_property(SOURCE src/integration/lagi_task_vita.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_NATIVE_TASK_HEAP_CLEANUP=1)
 set_property(SOURCE src/integration/lagi_disc_file_vita.cpp src/integration/lagi_map_resources_vita.cpp src/integration/lagi_azel_books_menu.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_TRACK_RESIDENT_VIDEO=1)
endif()
if(LAGI_BATTLE_EXECUTE_A3)
 if(LAGI_FORBIDDEN_ZONE)
  set_property(SOURCE src/integration/lagi_battle_startup_vita.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_FORBIDDEN_ZONE=1)
  target_include_directories(lagi PRIVATE "${LAGI_AZEL_SOURCE_ROOT}/battle/BTL_A7")
  target_sources(lagi PRIVATE src/integration/lagi_a7_battle.cpp)
  set(LAGI_CENTER_AZEL_ROOT "" CACHE PATH "Optional AzelLib directory for the FZ center encounter (e00955ef)")
  if(LAGI_CENTER_AZEL_ROOT)
   include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/native_center_battle.cmake")
  endif()
 endif()
 target_sources(lagi PRIVATE src/integration/lagi_battle_startup_vita.cpp src/integration/lagi_world_boundary_vita.cpp src/integration/lagi_world_map_model.cpp src/integration/lagi_world_map_display.cpp src/integration/lagi_world_map_travel.cpp src/integration/lagi_world_map_arrival.cpp src/integration/lagi_world_map_label.cpp src/integration/lagi_world_map_sprite_text.cpp src/integration/lagi_world_map_message.cpp src/integration/lagi_world_map_ground.cpp src/integration/lagi_world_map_destinations_draw.cpp)
 if(LAGI_WORLD_MAP_BRINGUP AND LAGI_BATTLE_EXECUTE_A3)
  target_sources(lagi PRIVATE src/integration/lagi_garil_script_native.cpp src/integration/lagi_garil_placement.cpp src/integration/lagi_garil_script_choice.cpp)
 endif()
 set_property(SOURCE src/integration/lagi_audio_vita.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_BATTLE_AUDIO_STACK=1)
endif()

if(LAGI_AZEL_PROBE)
 if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib")
  message(FATAL_ERROR "Azel submodule missing. Run: git submodule update --init --recursive")
 endif()
 add_library(lagi_azel_probe OBJECT src/integration/lagi_probe.cpp)
 target_include_directories(lagi_azel_probe PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib"
  "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel"
 )
 target_compile_definitions(lagi_azel_probe PRIVATE USE_NULL_RENDERER=1 LAGI_PLATFORM_VITA=1)

 add_library(lagi_azel_fixedpoint OBJECT
  src/integration/lagi_fixedpoint_vita.cpp
  src/integration/lagi_heap_vita.cpp
  src/integration/lagi_task_vita.cpp
 )
 target_include_directories(lagi_azel_fixedpoint PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel/AzelLib"
  "${CMAKE_CURRENT_SOURCE_DIR}/extern/Azel"
 )
 target_compile_definitions(lagi_azel_fixedpoint PRIVATE
  USE_NULL_RENDERER=1
  LAGI_PLATFORM_VITA=1
  SHIPPING_BUILD=1
 )
endif()

vita_create_self(lagi.self lagi UNSAFE)
# Frontend files live in app0:frontend after VPK install. The game BIN/CUE
# images deliberately remain external in ux0:data/lagi/Disc N.
set(LAGI_FRONTEND_VPK_FILES)
foreach(frontend_file IN ITEMS
 background outer_frame radial gold ivory missing highlight
 row info legend disc_1 disc_2 disc_3 disc_4
 status_o status_x control_cross control_dpad control_lstick)
 set(frontend_path "${CMAKE_CURRENT_SOURCE_DIR}/assets/frontend/${frontend_file}.rgba")
 if(NOT EXISTS "${frontend_path}")
  message(FATAL_ERROR "Required frontend asset missing: ${frontend_path}")
 endif()
 list(APPEND LAGI_FRONTEND_VPK_FILES
      "${frontend_path}" "frontend/${frontend_file}.rgba")
endforeach()
# Music and sound-effect assets are optional during development. When supplied
# in assets/frontend they are bundled automatically on reconfigure.
foreach(frontend_audio IN ITEMS bgm.mp3 navigate.wav confirm.wav)
 set(frontend_path "${CMAKE_CURRENT_SOURCE_DIR}/assets/frontend/${frontend_audio}")
 if(EXISTS "${frontend_path}")
  list(APPEND LAGI_FRONTEND_VPK_FILES
       "${frontend_path}" "frontend/${frontend_audio}")
 endif()
endforeach()

set(LAGI_MANUAL_VPK_FILES)
foreach(manual_page RANGE 1 26)
 if(manual_page LESS 10)
  set(manual_name "00${manual_page}")
 else()
  set(manual_name "0${manual_page}")
 endif()
 set(manual_path "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/manual/${manual_name}.png")
 if(NOT EXISTS "${manual_path}")
  message(FATAL_ERROR "Required native Vita manual page missing: ${manual_path}")
 endif()
 list(APPEND LAGI_MANUAL_VPK_FILES
      "${manual_path}" "sce_sys/manual/${manual_name}.png")
endforeach()

# Include license metadata in every packaged VPK.
set(LAGI_LICENSE_VPK_FILES
 "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" LICENSE
 "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md" THIRD_PARTY_NOTICES.md
)
foreach(license_file IN ITEMS
 Azel-MIT.txt
 AOSDK-license.txt
 Musashi-3.3-notice.txt
 AOSDK-sat_hw-BSD.txt
 libvita2d-MIT.txt
 minimp3-CC0-1.0.txt
 vita-headers-MIT.txt
 pds-tools-MIT.txt
 Yabause-GPL-2.0-reference.txt
)
 if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}")
  message(FATAL_ERROR "Missing required license notice: ${license_file}")
 endif()
 list(APPEND LAGI_LICENSE_VPK_FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}" "licenses/${license_file}")
endforeach()

vita_create_vpk(Lagi.vpk ${VITA_TITLEID} lagi.self
 VERSION ${VITA_VERSION}
 NAME ${VITA_APP_NAME}
 FILE
  "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/icon0.png" sce_sys/icon0.png
  "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/bg0.png" sce_sys/livearea/contents/bg0.png
  "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/startup.png" sce_sys/livearea/contents/startup.png
  "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/template.xml" sce_sys/livearea/contents/template.xml
  ${LAGI_FRONTEND_VPK_FILES}
  ${LAGI_MANUAL_VPK_FILES}
  ${LAGI_LICENSE_VPK_FILES}
)
