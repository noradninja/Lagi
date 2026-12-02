#include "lagi/garil_boss_growth_bundle.h"
#include <cassert>
#include <array>
#include <type_traits>
#include <utility>
static unsigned meshes{},nodes{},poses{},bundles{},retired{};
struct Mesh {bool wasRetired{};Mesh(){++meshes;}~Mesh(){assert(wasRetired);--meshes;}};
struct Node {Mesh* m0_3dModel=new Mesh;Node *m4_subNode{},*m8_nextNode{};Node(){++nodes;}~Node(){--nodes;}};
struct Pose {Pose(){++poses;}~Pose(){--poses;}};
struct Retire {void operator()(Mesh* m){assert(!m->wasRetired);m->wasRetired=true;++retired;}};
struct Bundle {
    std::uint8_t* raw;unsigned units{};std::array<Node*,2> cache{};Pose* pose{};
    explicit Bundle(std::uint8_t* p):raw(p){++bundles;}
    ~Bundle(){assert(raw[0]==42 && !meshes && !nodes && !poses);--bundles;}
    void setPatchFilePointers(unsigned v){units=v;}
    Node* getModelHierarchy(unsigned key){
        if(key==99)return nullptr;
        if(key==98)return cache[0]; // malformed decoder result; avoid double destroy
        auto& entry=cache.at(key/4-1);if(!entry){entry=new Node;entry->m4_subNode=new Node;entry->m8_nextNode=new Node;}return entry;
    }
    Pose* getStaticPose(unsigned key,unsigned bones){assert(bones==32);if(key==99)return nullptr;assert(key==12);if(!pose)pose=new Pose;return pose;}
};
using Owner=lagi::BossGrowthOwnedBundle<Bundle,Node,Pose,Retire>;
int main(){
    static_assert(!std::is_copy_constructible<Owner>::value && !std::is_move_constructible<Owner>::value);
    std::vector<std::uint8_t> bytes{42,7,8};
    {Owner o;assert(!o.prepare(bytes,0,4,4));assert(!o.prepare(bytes,0,4,8,12,0));assert(!o.get());
     assert(o.prepare(bytes,0x4000,4,8,12,32));assert(o.get()->raw!=bytes.data() && o.get()->units==0x4000);
     assert(meshes==6 && nodes==6 && poses==1 && bundles==1 && retired==0);
     assert(!o.prepare(bytes,0,4,8));o.reset();assert(!o.get() && retired==6 && !bundles);o.reset();assert(retired==6);
     assert(!o.prepare(bytes,0,99,8));assert(!bundles && retired==6);
     assert(!o.prepare(bytes,0,4,99));assert(!bundles && retired==9);
     assert(!o.prepare(bytes,0,4,98));assert(!bundles && retired==12);
     assert(!o.prepare(bytes,0,4,8,99,32));assert(!bundles && retired==18);
     assert(o.prepare(bytes,0,4,8));assert(meshes==6 && !poses && bundles==1);
    }
    assert(!meshes && !nodes && !poses && !bundles && retired==24);
}
