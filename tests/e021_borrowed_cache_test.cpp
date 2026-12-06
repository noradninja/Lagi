#include "lagi/canonical_dragon_bundle.h"
#include <cassert>
#include <cstdlib>
struct Bundle { unsigned char* raw; explicit Bundle(unsigned char* p):raw(p){} unsigned char* getRawBuffer(){return raw;} void setPatchFilePointers(unsigned){} };
static unsigned models{},nodes{},poses{},animations{},retired{};
struct Model { bool done{}; Model(){++models;} ~Model(){assert(done);--models;} };
struct Node { Model* m0_3dModel{}; Node* m4_subNode{},*m8_nextNode{}; Node(){++nodes;} ~Node(){--nodes;} };
struct Pose {Pose(){++poses;} ~Pose(){--poses;} };
struct Animation {Animation(){++animations;} ~Animation(){--animations;} };
struct Retire { void operator()(Model* m){assert(!m->done);m->done=true;++retired;} };
using Owner=lagi::CanonicalDragonBundle<Bundle,Model,Node,Pose,Animation,Retire>;
static void populate(Bundle* b){
    auto* m=new Model;Owner::recordModel(b,m);Owner::recordModel(b,m);
    auto* n=new Node;n->m0_3dModel=new Model;n->m4_subNode=new Node;n->m4_subNode->m0_3dModel=new Model;
    Owner::recordHierarchy(b,n);Owner::recordHierarchy(b,n);
    auto* p=new Pose;Owner::recordPose(b,p);Owner::recordPose(b,p);
    auto* a=new Animation;Owner::recordAnimation(b,a);Owner::recordAnimation(b,a);
}
int main(){
    for(unsigned i=0;i<256;++i){
        auto* raw=static_cast<unsigned char*>(std::malloc(32));assert(raw);raw[0]=42;
        auto* b=new Bundle(raw);Owner actor,npc,other;
        assert(actor.borrowFresh(b)&&actor.get()==b&&!other.borrowFresh(b)&&!other.adoptFresh(b));
        assert(!actor.prepare({1},0)&&!actor.adoptFresh(b));
        auto* n=new Bundle(new unsigned char[32]);assert(npc.adoptFresh(n));
        populate(b);populate(n);assert(models==6&&nodes==4&&poses==2&&animations==2);
        actor.reset();actor.reset();assert(!actor.get()&&models==3&&nodes==2&&poses==1&&animations==1);
        assert(b->getRawBuffer()==raw&&raw[0]==42);std::free(raw);delete b;
        npc.reset();assert(!models&&!nodes&&!poses&&!animations&&retired==(i+1)*6);
        assert(other.prepare({1},0));other.reset();
    }
}
