#pragma once
struct sNPC;
void lagiDrawTownNpcNormal(sNPC* npc);
void lagiDrawTownNpcRootMotion(sNPC* npc);
void lagiDrawTownNpcTransformed(sNPC* npc);

// Draw callbacks have concrete host receiver types; never reinterpret an
// sEdgeTask as an overlay NPC. Keep the native animation-root flag semantics.
template<class Actor> bool lagiSetTownNpcDrawMode(Actor* actor,int mode)
{
    if(!actor)return false;
    switch(mode){
    case 0:
        actor->m34_3dModel.m8 &= ~4u;
        actor->m_DrawMethod=&Actor::Draw;
        return true;
    case 1:
        actor->m34_3dModel.m8 |= 4u;
        actor->m_DrawMethod=+[](Actor* p){lagiDrawTownNpcRootMotion(p);};
        return true;
    case 2:
        actor->m34_3dModel.m8 |= 4u;
        actor->m_DrawMethod=+[](Actor* p){lagiDrawTownNpcTransformed(p);};
        return true;
    case 3:
        actor->m_DrawMethod=nullptr;
        return true;
    default:
        return false;
    }
}
