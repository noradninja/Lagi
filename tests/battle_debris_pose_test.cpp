#include <array>
#include <cassert>
#include <vector>
#include <cstdint>
using u16=std::uint16_t;using sVec3_FP=std::array<int,3>;
struct sMatrix4x3{int m[3][4]{};};
struct sProcessed3dModel{};
struct sModelHierarchy{sProcessed3dModel* m0_3dModel{};sModelHierarchy* m4_subNode{};sModelHierarchy* m8_nextNode{};};
// Deliberately unlike native B4: proves production traversal uses typed
// elements rather than accidentally passing on the same host/native stride.
struct Pose{sVec3_FP m0_translation{},mC_rotation{};char padding[271]{};};
struct s_3dModel{std::vector<Pose> m2C_poseData;};
struct sDebrisBone{sProcessed3dModel* m0_modelData{};sVec3_FP m4_position{},m1C_rotation{};};
static sMatrix4x3 matrix;static auto* pCurrentMatrix=&matrix;
static std::vector<sMatrix4x3> stack;
static unsigned rotations{},eulers{};
static void pushCurrentMatrix(){stack.push_back(matrix);}
static void popMatrix(){matrix=stack.back();stack.pop_back();}
static void translateCurrentMatrix(const sVec3_FP& v){for(unsigned a=0;a<3;++a)matrix.m[a][3]+=v[a];}
static void rotateCurrentMatrixYXZ(const sVec3_FP& v){assert(v[0]>=1 && v[0]<=3);++rotations;}
static void extractEulerRotationFromMatrix(sVec3_FP& out,const sMatrix4x3&){out={7,8,9};++eulers;}
static void extractRotationFromMatrix(sVec3_FP* out){*out={};}
#include "battle_debris_pose_reference.inc"
int main(){
 sProcessed3dModel draw;
 sModelHierarchy root{&draw},child{&draw},sibling{&draw};root.m4_subNode=&child;child.m8_nextNode=&sibling;
 s_3dModel model;model.m2C_poseData.resize(3);
 for(unsigned i=0;i<3;++i){model.m2C_poseData[i].m0_translation={int(i+1)*10,2,3};model.m2C_poseData[i].mC_rotation={int(i+1),0,0};}
 for(bool zero:{false,true}){
  std::array<sDebrisBone,3> bones{};u16 index=0;matrix={};
  if(zero)debrisInitBonesZeroRotation(bones.data(),&model,&root,&index);
  else debrisInitBones(bones.data(),&model,&root,&index);
  assert(index==3 && stack.empty());
  assert(bones[0].m4_position[0]==10 && bones[1].m4_position[0]==30 && bones[2].m4_position[0]==40);
  for(const auto& b:bones){assert(b.m0_modelData==&draw);assert((b.m1C_rotation==(zero?sVec3_FP{}:sVec3_FP{7,8,9})));}
 }
 assert(rotations==6 && eulers==3);
}
