// Exercise the production update with recording endpoints, including the blind quadrant.
#include <cassert>
#include <array>
#include <cstdint>
using u16=uint16_t;
using u32=uint32_t;
using s32=int;
using s8=int8_t;
using fixedPoint=int;
using sVec3_FP=std::array<int,3>;
int MTH_Mul(int a,int b){return (int64_t(a)*b)>>16;}
struct Engine {
    sVec3_FP mC_battleCenter{10,20,30},m1A0_battleAutoScrollDelta{};
    int m45C_perQuadrantDragonSpeed[4]{1,2,3,4},m364_perQuadrantDragonAltitude[4]{5,6,7,8};
} engine0;
struct Dragon {sVec3_FP m8_position{};int m1C0_statusModifiers;} dragon0;
struct Grid { int m1C8_flags; sVec3_FP m1E4_lightFalloff0,m1F0; } grid0;
struct Overlay {Engine* m4_battleEngine; Dragon* m18_dragon; Grid* m8_gridTask;} overlay0{&engine0,&dragon0,&grid0};
struct Manager {Overlay* m10_battleOverlay;} manager{&overlay0};
auto gBattleManager=&manager;
struct Model {int m8=3;};
struct Task {
    int m5A_quadrant,m48_cameraActive,m50_rotVelocity,m4C_targetRotation,m54_currentRotation;
    int m5E_frameCounter,m5B_phase,m6C_cameraFlag,m58_state0,m59_variantIndex,m60_recovery;
    int m5C_fireRate=10;
    sVec3_FP mC_targetPosition,m18_cameraPosition,m3C_dragonPos,m30_pad1;
    void *m0_hotpoint0,*m4_hotpoint1,*m8_hotpoint2;
    Model *m64_pModel0,*m68_pModel2;
    bool done;
    Task* getTask(){return this;}
    void markFinished(){done=true;}
};
struct Data { int getSaturnPtr(int p){return p;} } data0;
auto g_BTL_X0=&data0;
sVec3_FP readSaturnVec3(int){return {};}
void battleEngineSub1_UpdateSub2(sVec3_FP*,sVec3_FP,sVec3_FP,sVec3_FP){}
void battleEngine_resetCameraInterpolation(){}
struct {int m_4C,m_4D,m0_fade0;} g_fadeControls;
struct {struct {int m112_CLOFSL;} m20_registers[2];} vdp2Controls;
int shots,hits,fades,lights;
void fadePalette(int*,int,int,int n){assert((n==std::array<int,3>{90,30,12}.at(fades)));++fades;}
void battleResultScreen_updateSub0(int,int,int,sVec3_FP*){}
void battleGrid_setupLightInterpolation2(int n,sVec3_FP,sVec3_FP){assert(n==10);++lights;}
u32 randomNumber(){return shots%2 ? UINT32_MAX : 0;}
void berserkerRage_createBolt(Task* t,sVec3_FP* src,sVec3_FP* dest,int damage,int index,bool follow,int laser,bool miss,int type){
    assert(src==(shots%2?t->m8_hotpoint2:t->m0_hotpoint0));
    assert(dest==&t->mC_targetPosition && !index && !laser && type==1);
    assert(miss==bool(t->m6C_cameraFlag) && follow==(damage>0));
    if(damage){assert(!miss && damage==7+3*t->m59_variantIndex-(t->m59_variantIndex==3?3:0));++hits;}
    ++shots;
}
void update(Task* pThis){
#include "../src/integration/lagi_x0_rage.inc"
}
int main(){
    for(int variant:{0,1,3}) for(int q:{0,1,3}) for(int mode:{0,1,2}){
        shots=hits=fades=lights=0;
        dragon0.m1C0_statusModifiers=mode==1?0x400:0;
        Task t{}; Model body,rider; sVec3_FP points[3]{};
        t.m0_hotpoint0=points;t.m4_hotpoint1=points+1;t.m8_hotpoint2=points+2;
        t.m64_pModel0=&body;t.m68_pModel2=&rider;t.m59_variantIndex=variant;
        t.m5A_quadrant=q;t.m6C_cameraFlag=t.m48_cameraActive=mode==2;
        for(int f=1;f<=252;++f){
            assert(!t.done);update(&t);
            assert(t.mC_targetPosition[1]==5+q);
            assert(t.mC_targetPosition[q?0:2]==(q==0?31:q==1?12:6));
            assert(body.m8==(f>=70&&f<226?2:3)&&body.m8==rider.m8);
            if(f==19)assert(!shots);
            if(f==20)assert(shots==1);
            if(f==184)assert(t.m58_state0==100);
        }
        assert(t.done&&fades==3&&lights==1&&shots==(mode==0?149:100)&&hits==(mode==2?0:50));
    }
}
