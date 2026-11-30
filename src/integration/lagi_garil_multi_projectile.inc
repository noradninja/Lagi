// BTL_A5 06056144 factory, 06056218 Update, 060563A8 Draw.
// Owner stores the liveness mailbox, not a pointer to a freed projectile.
namespace {
struct LagiGarilMultiProjectile : s_workAreaTemplateWithCopy<LagiGarilMultiProjectile> {
    sVec3_FP position,velocity;
    s_3dModel model{};
    u32 roll{};
    bool* active{};
    static void Finish(LagiGarilMultiProjectile* self) {
        if(self->active){*self->active=false;self->active=nullptr;}
        self->getTask()->markFinished();
    }
    static void Update(LagiGarilMultiProjectile* self) {
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        auto* dragon=overlay->m18_dragon;
        engine->m3E8=dragon->m8_position;
        engine->m3F4_cameraPositionWhileShooting=self->position;
        stepAnimation(&self->model);
        self->velocity[1]=lagi::formationAdd(self->velocity[1].asS32(),-0x160);
        for(unsigned i=0;i<3;++i)self->position[i]=lagi::formationAdd(self->position[i].asS32(),self->velocity[i].asS32());
        sVec3_FP contact;
        if(lagiBattleContactPoint(self->position,0,dragon->m8_position,0x5000,contact)){
            sVec3_FP delta;
            for(unsigned i=0;i<3;++i)delta[i]=lagi::formationSignedBits(u32(dragon->m8_position[i].asS32())-u32(self->position[i].asS32()));
            applyDamageToDragon(dragon->m8C,0xA0,self->position,3,delta,0);
            Finish(self);return;
        }
        if(self->position[1].asS32()<0)Finish(self);
    }
    static void Draw(LagiGarilMultiProjectile* self) {
        sVec2_FP angles;computeLookAt(self->velocity,angles);
        self->roll+=0x71C71Cu;
        sVec3_FP rotation;
        rotation[0]=lagi::formationSignedBits(0u-u32(angles[0].asS32()));
        rotation[1]=lagi::formationAdd(angles[1].asS32(),0x08000000);
        rotation[2]=lagi::formationSignedBits(self->roll);
        pushCurrentMatrix();translateCurrentMatrix(self->position);
        rotateCurrentMatrixYXZ(rotation);self->model.m18_drawFunction(&self->model);popMatrix();
    }
    static void Delete(LagiGarilMultiProjectile* self){if(self->active)*self->active=false;}
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};return &definition;
    }
};
}
bool lagiCreateGarilMultiProjectile(s_workAreaCopy* owner,const sVec3_FP& source,
    const sVec3_FP& target,bool& active) {
    if(active||!owner||dramAllocatorEnd.size()<=10)return false;
    auto* resource=dramAllocatorEnd[10].mC_fileBundle;
    if(!resource||!resource->m0_fileBundle)return false;
    auto* bundle=resource->m0_fileBundle;
    auto* hierarchy=bundle->getModelHierarchy(0x90);
    if(!hierarchy)return false;
    auto* shot=createSubTaskWithCopy<LagiGarilMultiProjectile>(owner);
    if(!shot)return false;
    lagi::tasks::register_work_area_disposer(shot,[](void* p){delete static_cast<LagiGarilMultiProjectile*>(p);});
    shot->m0_fileBundle=bundle;shot->m4_vd1Allocation=resource->m4_vd1Allocation;
    if(!init3DModelRawData(shot,&shot->model,0,bundle,0x90,bundle->getAnimation(0x204),
        bundle->getStaticPose(0x230,hierarchy->countNumberOfBones()),nullptr,nullptr)){
        shot->m_UpdateMethod=nullptr;shot->m_DrawMethod=nullptr;shot->getTask()->markFinished();return false;
    }
    shot->position=source;
    for(unsigned i=0;i<3;++i){
        const auto delta=lagi::formationSignedBits(u32(target[i].asS32())-u32(source[i].asS32()));
        shot->velocity[i]=FP_Div(delta,0x180000);
    }
    shot->velocity[1]=lagi::formationSignedBits(u32(shot->velocity[1].asS32())-u32(MTH_Mul(-0xB0,0x180000).asS32()));
    shot->active=&active;active=true;
    return true;
}
