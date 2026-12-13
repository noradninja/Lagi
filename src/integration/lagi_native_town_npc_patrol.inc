// Shared native town patrol, CAMP06070ABC / CARA06074B74.
// The original Camp reconstruction retains the authored bounds and timing.
#include "lagi/camp_npc_patrol.h"
#include "lagi/native_town_npc_patrol.h"

static sAnimationData* lagiTownNpcPatrolAnimation(sNPC* npc,s32 index)
{
    const auto entry=npc->m30_animationTable+index*4;
    auto* bundle=readSaturnU16(entry)?dramAllocatorEnd[0].mC_fileBundle->m0_fileBundle:npc->m0_fileBundle;
    return bundle->getAnimation(readSaturnU16(entry+2));
}
void lagiUpdateTownNpcPatrol(sNPC* npc)
{
    namespace p=lagi::camp::patrol;
    if(npc->m84.m2C_collisionSetupIndex==1)
        npc->mE8.m0_position+=npc->m84.m58_collisionSolveTranslation;
    p::State state{static_cast<s8>(u16(npc->m14C_inputFlags)>>8),npc->m150_inputX};
    p::Frame frame{npc->mE8.m0_position[0].asS32(),npc->mE8.m0_position[2].asS32(),
        npc->mE8.mC_rotation[1].asS32(),npc->mE8.m24_stepRotation[1].asS32(),
        npc->mE8.m30_stepTranslation[2].asS32(),npc->m20_lookAtAngle[1].asS32(),
        npc->m1C,npc->m2C_currentAnimation.asS32(),npc->mE_controlState};
    const auto table=npc->m18;
    const p::Bounds bounds{readSaturnS32(table),readSaturnS32(table+4),readSaturnS32(table+8),readSaturnS32(table+12)};
    p::advance(state,frame,bounds,[](){return randomNumber();},
        [&](s32 animation){playAnimationGeneric(&npc->m34_3dModel,lagiTownNpcPatrolAnimation(npc,animation),5);},
        [&](s32 animation){return static_cast<s16>(lagiTownNpcPatrolAnimation(npc,animation)->m4_numFrames);},
        [](s32 n,s32 d){return FP_Div(n,d).asS32();},
        [&](const p::Frame& current){
            npc->mE8.mC_rotation[1]=current.yaw;
            npc->mE8.m30_stepTranslation[2]=current.speed;
            stepNPCForward(&npc->mE8);
        });
    npc->m14C_inputFlags=std::bit_cast<s16>(u16((u16(u8(state.action))<<8)|(u16(npc->m14C_inputFlags)&255u)));
    npc->m150_inputX=state.timer;
    npc->mE8.mC_rotation[1]=frame.yaw;npc->mE8.m24_stepRotation[1]=frame.stepYaw;
    npc->mE8.m30_stepTranslation[2]=frame.speed;npc->m20_lookAtAngle[1]=frame.lookYaw;
    npc->m2C_currentAnimation=frame.animation;npc->mE_controlState=frame.control;
}

