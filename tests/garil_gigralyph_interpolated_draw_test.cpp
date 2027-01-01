#include <array>
#include <cassert>
#include <vector>
using sVec3_FP=std::array<int,3>;
struct Pose{sVec3_FP m0_translation{},mC_rotation{},m18_scale{};};
struct Point{sVec3_FP m4;};struct Bone{unsigned m4_count{};std::vector<Point> m0;};
struct sModelHierarchy{sModelHierarchy* m4_subNode{};sModelHierarchy* m8_nextNode{};};
struct Bundle{sModelHierarchy* root{};sModelHierarchy* getModelHierarchy(unsigned k){assert(k==8);return root;}};
struct s_3dModel{Bundle* m4_pModelFile{};unsigned mC_modelIndexOffset=8,m8{};std::vector<Bone>* m40{};std::vector<Pose> m48_poseDataInterpolation;std::vector<std::vector<sVec3_FP>> m44_hotpointData;std::vector<Pose> m2C_poseData;unsigned mA_animationFlags{};void (*m18_drawFunction)(s_3dModel*){};};
static std::vector<sVec3_FP> stack{{10,20,30}};
static unsigned visible{},plain{},rotations{},scales{};
static void playAnimationGenericSub0(s_3dModel*){++visible;}
static void playAnimationGenericSub1(s_3dModel*){++plain;}
static void pushCurrentMatrix(){stack.push_back(stack.back());}
static void popMatrix(){stack.pop_back();}
static void translateCurrentMatrix(const sVec3_FP& v){for(unsigned i=0;i<3;++i)stack.back()[i]+=v[i];}
static void rotateCurrentMatrixZYX(const sVec3_FP& v){assert(v==sVec3_FP{});++rotations;}
static void scaleCurrentMatrixRow0(int v){assert(v==0x10000);++scales;}
static void scaleCurrentMatrixRow1(int v){assert(v==0x10000);++scales;}
static void scaleCurrentMatrixRow2(int v){assert(v==0x10000);++scales;}
static void transformAndAddVecByCurrentMatrix(const sVec3_FP* input,sVec3_FP* output){for(unsigned i=0;i<3;++i)(*output)[i]=(*input)[i]+stack.back()[i];}
#include "../src/integration/lagi_gigralyph_interpolated_draw.inc"
int main(){
 sModelHierarchy root,child,sibling;root.m4_subNode=&child;root.m8_nextNode=&sibling;Bundle bundle{&root};
 std::vector<Bone> bones(3);for(auto& b:bones){b.m4_count=1;b.m0.push_back({{1,2,3}});}
 s_3dModel model;model.m4_pModelFile=&bundle;model.m40=&bones;model.m48_poseDataInterpolation.resize(3);model.m44_hotpointData.resize(3,std::vector<sVec3_FP>(1));
 for(unsigned i=0;i<3;++i){model.m48_poseDataInterpolation[i].m0_translation={int(i+1),0,0};model.m48_poseDataInterpolation[i].m18_scale={0x10000,0x10000,0x10000};}
 lagiGigralyphInterpolatedDraw(&model);
 assert(!visible&&!plain&&rotations==3&&scales==9&&stack.size()==1);
 assert((model.m44_hotpointData[0][0]==sVec3_FP{12,22,33}));
 assert((model.m44_hotpointData[1][0]==sVec3_FP{14,22,33}));
 assert((model.m44_hotpointData[2][0]==sVec3_FP{14,22,33}));
 model.m8=1;lagiGigralyphInterpolatedDraw(&model);assert(visible==1&&rotations==3);
 model.m40=nullptr;lagiGigralyphInterpolatedDraw(&model);assert(plain==1);
}
