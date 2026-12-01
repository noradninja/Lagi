// BTL_A5_2 0605C076, 0605C0B6, 06062096 and 060620B8.
// model[0] is the core; model[1..4] are native groups 0..3.
bool animationComplete(unsigned index) const {
    if(index>=models.size())return false;
    const auto& model=models[index];
    const int frames=model.m30_pCurrentAnimation?model.m30_pCurrentAnimation->m4_numFrames:0;
    return static_cast<s16>(model.m16_previousAnimationFrame)>=frames-1;
}
bool resetGroupAnimation(unsigned group) {
    if(group>=4 || modelForm>4)return false;
    const auto table=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AF9E4+4*group));
    return playDamageAnimationTable(group+1,table+4*modelForm,false);
}
void stepAllFormAnimations() {
    for(unsigned i=4;i>0;--i)stepAnimation(&models[i]);
    stepAnimation(&models[0]);
}
bool updateFormAnimations() {
    if(models.size()!=5)return false;
    if(flags&0x10)return true; // Native hierarchy morph owns this pass.
    switch(modelForm) {
    case 1:flags&=~0x40000000u;return true;
    case 2:
        if(flags&0x40000000u) {
            if(animationComplete(1)) {
                for(unsigned i=4;i>0;--i)if(!resetGroupAnimation(i-1))return false;
                flags&=~0x40000000u;
                if(!playDamageAnimationTable(0,0x060AFE38,false))return false;
            }
        }
        // Both native form-2 branches advance exactly once.
        stepAllFormAnimations();return true;
    case 3:
        if(groupFlags[0]&0x800) {
            flags&=~0x40000000u;
            stepAnimation(&models[0]);stepAnimation(&models[4]);return true;
        }
        if(animationComplete(4)) {
            if(!(groupFlags[2]&0x400) || !shared->fb) {
                if(!resetGroupAnimation(2))return false;
                groupFlags[2]&=~0x400u;
            }
            if(!(groupFlags[1]&0x400) || !shared->fc) {
                if(!resetGroupAnimation(1))return false;
                groupFlags[1]&=~0x400u;
            }
            if(!playDamageAnimationTable(0,0x060AFE40,false))return false;
        }
        flags&=~0x40000000u;
        if(!(groupFlags[0]&0x100)) {
            if(animationComplete(1)) {
                groupFlags[0]|=0x100;
                if(!resetGroupAnimation(0))return false;
            }
        } else if(animationComplete(4) && !resetGroupAnimation(0))return false;
        stepAllFormAnimations();return true;
    case 4:
        if(flags&0x80000000u) {
            if(flags&0x40000000u) {
                for(unsigned i=4;i>0;--i)
                    if(!playDamageAnimationTable(i,0x060AF960+4*(i-1),false))return false;
                if(!playDamageAnimationTable(0,0x060AFE5C,false))return false;
                flags&=~0x40000000u;
            }
        } else {
            flags&=~0x40000000u;
            if(animationComplete(4))
                for(unsigned i=4;i>1;--i)if(!resetGroupAnimation(i-1))return false;
            if(!(groupFlags[0]&0x100)) {
                if(animationComplete(1)) {
                    groupFlags[0]|=0x100;
                    if(!resetGroupAnimation(0))return false;
                }
            } else if(animationComplete(1) && !resetGroupAnimation(0))return false;
        }
        stepAllFormAnimations();return true;
    default:return true;
    }
}
