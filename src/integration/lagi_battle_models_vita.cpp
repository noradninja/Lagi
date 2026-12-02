#include "lagi/lagi_azel_upstream_prelude.h"
#include "lagi/native_battle_models.h"
#include "lagi/native_formation_motion.h"
#include "lagi/native_tutorial_laser_enemy.h"
#include "battle/battleTargetable.h"
#include "battle/battleDebris.h"
#include "battle/battleEnemyLifeMeter.h"
#include "battle/battleManager.h"
#include "battle/battleOverlay.h"
#include "battle/battleEngine.h"
#include "battle/battleEngineSub0.h"
#include "battle/battleTextDisplay.h"
#include "battle/battleDamageDisplay.h"
#include "kernel/graphicalObject.h"
#include "kernel/animation.h"
#include "kernel/fileBundle.h"
#include "lagi_battle_models.inc"
#include "lagi_battle_model_damage.inc"
void setupConditionalLightColor(int);
void clearLightColor();
#include "lagi_battle_model_draw.inc"
#include "lagi_tutorial_model_motion.inc"
#include "lagi_tutorial_laser_enemy.inc"
#include "lagi_tutorial_laser_enemy_init.inc"
#include "lagi_tutorial_laser_enemy_task.inc"
void decreaseNPCRefCount(s32);
void battleEngine_UpdateSub1Sub0(s32);
#include "lagi_tutorial_laser_formation.inc"
void createExplosionAtPosition(sVec3_FP*,sVec3_FP*,int,u8);
#include "lagi_tutorial_model_hit.inc"

// A5 Pludger-specific model and damage services; other actors remain unchanged.
#include "battle/BTL_A5/BTL_A5_data.h"
#include "battle/particleEffect.h"
#include "lagi/native_battle_projectiles.h"
#include "lagi_garil_multi_native_models.inc"
#include "lagi_garil_multi_member_task.inc"
#include "lagi_garil_multi_projectile.inc"
#include "lagi_garil_multi_lead_task.inc"
#include "lagi_garil_multi_palette.inc"
#include "lagi_garil_multi_formation.inc"
#include "lagi_pgoraias_actor_task.inc"
#include "lagi_pgoraias_formation.inc"
#include "lagi_gigralyph_initial_models.inc"
#include "lagi_gigralyph_initial_tasks.inc"
#include "lagi_boss_growth_resources.inc"


