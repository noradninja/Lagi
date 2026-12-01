// 06059CA8: retain stable target addresses across every authored form.
bool replaceFormHotpoints(unsigned form) {
    lagi::GigralyphFormTargets data;
    if(!lagi::readGigralyphFormTargets(form,[](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));},data))return false;
    std::array<std::unique_ptr<sHotpointBundle>,4> next;
    std::array<std::vector<s_hotpointDefinition>*,4> definitions{};
    for(unsigned g=0;g<4;++g) {
        const auto& group=groups[g];auto& model=models[g+1];
        if(group.retired || group.registered!=data.groups[g].count)return false;
        next[g]=std::make_unique<sHotpointBundle>(g_BTL_A5_2->getSaturnPtr(data.tables[g]));
        definitions[g]=next[g]->getData(model.m12_numBones);
        if(!definitions[g] || definitions[g]->size()!=model.m12_numBones)return false;
        for(unsigned p=0;p<group.registered;++p) {
            const auto& before=group.data.entries[p];const auto& after=data.groups[g].entries[p];
            if(before.bone!=after.bone || before.point!=after.point ||
               after.bone>=model.m44_hotpointData.size() || after.point>=model.m44_hotpointData[after.bone].size() ||
               after.point>=(*definitions[g])[after.bone].m4_count || after.point>=(*definitions[g])[after.bone].m0.size())return false;
        }
    }
    for(unsigned i=4;i>0;--i) {
        const auto g=i-1;models[i].m40=definitions[g];formHotpoints[g]=std::move(next[g]);
        // No delete/initTargetable, new RNG, radius write or position buffer swap.
        for(unsigned p=0;p<groups[g].registered;++p)
            groups[g].records[p].m50_flags=data.groups[g].entries[p].flags;
    }
    return true;
}
static u32 formAltitudeTable(unsigned form) {
    constexpr u32 tables[]={0,0x060AFDDC,0x060AFDFC,0x060AFE0C,0x060AFE1C};
    return form<5?tables[form]:0;
}
bool setFormDragonAltitudes(s_battleEngine& engine,unsigned form) {
    const auto table=formAltitudeTable(form);if(!table)return false;
    for(unsigned q=0;q<4;++q)engine.m364_perQuadrantDragonAltitude[q]=readSaturnS32(g_BTL_A5_2->getSaturnPtr(table+4*q));
    return true;
}
// 06059AAC: endpoint minus weight*(endpoint-start), one native multiply.
bool updateFormBattleMotion(s_battleEngine& engine) {
    if(modelForm<1 || modelForm>4 || modelVariant<1 || modelVariant>4 || unsigned(engine.m22C_dragonCurrentQuadrant)>=4)return false;
    auto blend=[&](u32 a,u32 b) {
        const auto start=readSaturnS32(g_BTL_A5_2->getSaturnPtr(a));
        const auto end=readSaturnS32(g_BTL_A5_2->getSaturnPtr(b));
        return lagi::formationSubtract(end,lagi::blendTwoModelLong(lagi::formationSubtract(end,start),0,morphWeight,0));
    };
    engine.m1A0_battleAutoScrollDelta[2]=blend(0x060B08F4+4*modelForm,0x060B08F4+4*modelVariant);
    const auto q=unsigned(engine.m22C_dragonCurrentQuadrant);
    engine.m104_dragonPosition[1]=blend(formAltitudeTable(modelForm)+4*q,formAltitudeTable(modelVariant)+4*q);
    for(unsigned quadrant=0;quadrant<4;++quadrant)
        engine.m45C_perQuadrantDragonSpeed[quadrant]=blend(0x060B08A4+16*modelForm+4*quadrant,0x060B08A4+16*modelVariant+4*quadrant);
    return true;
}
