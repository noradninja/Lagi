#include "lagi/native_town_npc_draw.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
struct sNPC {struct {std::uint16_t m8=0x82;} m34_3dModel;int drawn=0,updated=0;};
void lagiDrawTownNpcNormal(sNPC* npc){npc->drawn=10;}
void lagiDrawTownNpcRootMotion(sNPC* npc){npc->drawn=20;}
void lagiDrawTownNpcTransformed(sNPC* npc){npc->drawn=30;}
struct Edge:sNPC {static void Draw(Edge* p){lagiDrawTownNpcNormal(p);}void(*m_DrawMethod)(Edge*)=&Draw;};
struct Cara:sNPC {static void Draw(Cara* p){lagiDrawTownNpcNormal(p);}void(*m_DrawMethod)(Cara*)=&Draw;};
template<class T> void test(){
 T actor;
 assert(lagiSetTownNpcDrawMode(&actor,1));assert(actor.m34_3dModel.m8==0x86);actor.m_DrawMethod(&actor);assert(actor.drawn==20);
 assert(lagiSetTownNpcDrawMode(&actor,3));assert(!actor.m_DrawMethod&&actor.m34_3dModel.m8==0x86);++actor.updated;
 assert(!lagiSetTownNpcDrawMode(&actor,4));assert(!actor.m_DrawMethod&&actor.m34_3dModel.m8==0x86);
 assert(lagiSetTownNpcDrawMode(&actor,2));actor.m_DrawMethod(&actor);assert(actor.drawn==30&&actor.m34_3dModel.m8==0x86);
 assert(lagiSetTownNpcDrawMode(&actor,0));actor.m_DrawMethod(&actor);assert(actor.drawn==10&&actor.m34_3dModel.m8==0x82&&actor.updated==1);
 assert(!lagiSetTownNpcDrawMode(static_cast<T*>(nullptr),0));
}
int main(){test<Edge>();test<Cara>();std::puts("PASS typed Edge/NPC draw callbacks and root-motion flags");}
