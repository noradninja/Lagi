#include <array>
#include <cassert>
#include <vector>
struct Vec{int x{};};struct Pose{Vec m0_translation,mC_rotation;int m18_scale[3]{1,1,1};};
struct sModelHierarchy{int m0_3dModel{};sModelHierarchy* m4_subNode{};sModelHierarchy* m8_nextNode{};};
struct Point{Vec m4;};struct Points{std::vector<Point> m0;unsigned m4_count{};};
struct Bundle{sModelHierarchy* root;auto* getModelHierarchy(int){return root;}};
struct s_3dModel{int m8{},mA_animationFlags{},mC_modelIndexOffset{};Bundle* m4_pModelFile{};std::vector<Pose> m48_poseDataInterpolation,m2C_poseData;std::vector<Points>* m40{};std::vector<std::vector<Vec>> m44_hotpointData;void(*m18_drawFunction)(s_3dModel*){};};
static std::vector<int> stack;static int current{},scales{},draws{};
static void pushCurrentMatrix(){stack.push_back(current);}static void popMatrix(){current=stack.back();stack.pop_back();}
static void translateCurrentMatrix(Vec v){current+=v.x;}static void rotateCurrentMatrixZYX(Vec){}
static void scaleCurrentMatrixRow0(int){++scales;}static void scaleCurrentMatrixRow1(int){++scales;}static void scaleCurrentMatrixRow2(int){++scales;}
static void transformAndAddVecByCurrentMatrix(const Vec* p,Vec* out){out->x=current+p->x;}
static void playAnimationGenericSub0(s_3dModel*){++draws;}static void playAnimationGenericSub1(s_3dModel*){++draws;}
#include "../src/integration/lagi_gigralyph_interpolated_draw.inc"
int main(){
 sModelHierarchy sibling,child,root;root.m4_subNode=&child;root.m8_nextNode=&sibling;Bundle bundle{&root};
 std::vector<Points> points(3);for(auto& p:points){p.m0.push_back({{7}});p.m4_count=1;}
 s_3dModel model;model.m4_pModelFile=&bundle;model.m40=&points;model.m44_hotpointData.resize(3,std::vector<Vec>(1));
 model.m2C_poseData.resize(3);model.m48_poseDataInterpolation.resize(3);
 for(int i=0;i<3;++i){model.m2C_poseData[i].m0_translation.x=(i+1)*10;model.m48_poseDataInterpolation[i].m0_translation.x=(i+1)*100;}
 model.m18_drawFunction=&playAnimationGenericSub0;
 for(int flags:{0,0x20}){model.mA_animationFlags=flags;scales=0;lagiGigralyphDrawBodyModel(model);assert(scales==(flags?9:0));assert(!draws&&stack.empty()&&!current);assert(model.m44_hotpointData[0][0].x==17&&model.m44_hotpointData[1][0].x==37&&model.m44_hotpointData[2][0].x==37);}
 model.m18_drawFunction=&lagiGigralyphInterpolatedDraw;scales=0;lagiGigralyphDrawBodyModel(model);assert(scales==9&&!draws);assert(model.m44_hotpointData[0][0].x==107&&model.m44_hotpointData[1][0].x==307&&model.m44_hotpointData[2][0].x==307);
 model.m8=1;lagiGigralyphDrawBodyModel(model);assert(draws==1);
}
