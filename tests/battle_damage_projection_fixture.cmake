# Use the same source adaptation as the Vita build, then extract the actual
# generated callback. No independent replacement projection in the fixture.
include("${REPO}/cmake/LagiBattleDamageProjection.cmake")
file(READ "${SOURCE}" original)
lagi_adapt_battle_damage_projection("${original}" adapted)
string(FIND "${adapted}" "static void damageDisplay_projectToScreen(" begin)
string(FIND "${adapted}" "// BTL_A3::0605bf08" end)
if(begin LESS 0 OR end LESS begin)
 message(FATAL_ERROR "Damage projection fixture boundary changed")
endif()
math(EXPR length "${end}-${begin}")
string(SUBSTRING "${adapted}" ${begin} ${length} callback)
file(WRITE "${SCRATCH}/projection.inc" "${callback}")
