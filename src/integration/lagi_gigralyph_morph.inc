// BTL_A5_2 0605B7A8 normal path, using MAIN0601507A's two-source morph.
bool updateFormMorph() {
    if(models.size()!=5 || modelForm>4 || modelVariant>4)return false;
    if(flags&0x10) {
        struct Sources {sModelHierarchy *d,*a,*b;sStaticPoseData *pa,*pb;u32 positions;};
        std::array<Sources,4> sources{};
        // Original destination hierarchies remain row 0 for every form.
        // Validate all four before retiring any immutable render snapshot.
        for(unsigned i=0;i<4;++i) {
            auto& model=models[i+1];auto& s=sources[i];
            const auto ht=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AF8B8+4*i));
            const auto pt=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AFA44+4*i));
            s.d=m0_fileBundle->getModelHierarchy(model.mC_modelIndexOffset);
            s.a=m0_fileBundle->getModelHierarchy(readSaturnU16(g_BTL_A5_2->getSaturnPtr(ht+2*modelForm)));
            s.b=m0_fileBundle->getModelHierarchy(readSaturnU16(g_BTL_A5_2->getSaturnPtr(ht+2*modelVariant)));
            s.pa=m0_fileBundle->getStaticPose(readSaturnU32(g_BTL_A5_2->getSaturnPtr(pt+4*modelForm)),model.m12_numBones);
            s.pb=m0_fileBundle->getStaticPose(readSaturnU32(g_BTL_A5_2->getSaturnPtr(pt+4*modelVariant)),model.m12_numBones);
            s.positions=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AFBAC+4*i));
            if(!lagi::validateTwoModelHierarchy(s.d,s.a,s.b) || !s.pa || !s.pb ||
               s.pa->m0_bones.size()!=model.m12_numBones || s.pb->m0_bones.size()!=model.m12_numBones ||
               model.m2C_poseData.size()!=model.m12_numBones)return false;
        }
        const auto complement=lagi::formationSubtract(0x10000,morphWeight);
        auto retire=[](sProcessed3dModel* m){lagi::azel_bridge::retire_native_model(m);};
        for(unsigned i=4;i>0;--i) {
            auto& model=models[i];const auto& s=sources[i-1];
            lagi::blendTwoModelHierarchy(s.d,s.a,s.b,morphWeight,complement,retire);
            // MAIN0601503C deliberately leaves the animated root untouched.
            for(unsigned bone=1;bone<model.m12_numBones;++bone)
                for(unsigned axis=0;axis<3;++axis)
                    model.m2C_poseData[bone].m0_translation[axis]=lagi::blendTwoModelLong(
                        s.pa->m0_bones[bone].m0_translation[axis].asS32(),
                        s.pb->m0_bones[bone].m0_translation[axis].asS32(),morphWeight,complement);
            for(unsigned axis=0;axis<3;++axis) {
                const auto a=readSaturnS32(g_BTL_A5_2->getSaturnPtr(s.positions+12*modelForm+4*axis));
                const auto b=readSaturnS32(g_BTL_A5_2->getSaturnPtr(s.positions+12*modelVariant+4*axis));
                groupLocal[i-1][axis]=lagi::formationAdd(a,lagi::blendTwoModelLong(
                    lagi::formationSubtract(b,a),0,complement,0));
            }
        }
    }
    // This tail also runs on frames with no morph request.
    for(unsigned i=4;i>0;--i) {
        if(flags&0x80)models[i].m8&=static_cast<u16>(~1u);
        else models[i].m8|=1;
    }
    if((flags&0x80) && modelForm==2) {
        formTimers[2]=lagi::gigralyphSignedWord(formTimers[2]-1);
        if(formTimers[2]<=0){formTimers[2]=60;playSystemSoundEffect(0x69);}
    }
    flags&=~0x10u;return true;
}
