// FLD_A5 0605E99C initialization; 0605E7E8 covered draw;
// 0605E6B8 cleared draw; 0605E528 initial/final near-mesh selection.
// The native entity name is historical: it owns the solid buried ruin.
struct sA5ParticleEntity : public s_workAreaTemplate<sA5ParticleEntity>
{
    s_memoryAreaOutput memory;
    sVec3_FP position;
    bool cleared;
    sProcessed3dModel* morphMeshes[4];
};

static bool lagiA5RuinSetEndpoint(sA5ParticleEntity* p, bool cleared)
{
    // The table's four target offsets are the children of hierarchy 0x80
    // in order 3,1,2,0 (raw offsets 1BA90,1BEA4,1C1F4,1C5F4).
    auto* bundle = p->memory.m0_mainMemoryBundle;
    auto* root = bundle->getModelHierarchy(0x80);
    auto* node = root ? root->m4_subNode : nullptr;
    const unsigned order[] = {3, 1, 2, 0};
    for (unsigned i : order) {
        if (!node || !node->m0_3dModel || node->m4_subNode)
            return false;
        p->morphMeshes[i] = node->m0_3dModel;
        node = node->m8_nextNode;
    }
    if (node)
        return false;

    // Validate every source before changing any target. The native source
    // vertices are packed s16 XYZ; they are not renderable model resources.
    const u8* raw = bundle->getRawBuffer();
    const u8* sources[4]{};
    for (unsigned i = 0; i < 4; ++i) {
        const auto row = gFLD_A5->getSaturnPtr(0x0609C4E4 + i * 10);
        const auto sourceKey = readSaturnU16(row + (cleared ? 6 : 0));
        const auto* source = raw + bundle->getRawFileOffset(sourceKey);
        const auto count = READ_BE_U32(source + 4);
        if (count != p->morphMeshes[i]->m8_vertices.size())
            return false;
        sources[i] = raw + READ_BE_U32(source + 8);
    }
    for (unsigned i = 0; i < 4; ++i) {
        auto* model = p->morphMeshes[i];
        bool changed = false;
        for (unsigned v = 0; v < model->m8_vertices.size(); ++v)
            for (unsigned axis = 0; axis < 3; ++axis)
                changed |= model->m8_vertices[v][axis] != READ_BE_S16(sources[i] + v * 6 + axis * 2);
        if (!changed)
            continue;
        // Immutable render snapshots may still be in flight; retire only
        // this native identity before publishing its changed vertices.
        lagi::azel_bridge::retire_native_model(model);
        for (unsigned v = 0; v < model->m8_vertices.size(); ++v)
            for (unsigned axis = 0; axis < 3; ++axis)
                model->m8_vertices[v][axis] = READ_BE_S16(sources[i] + v * 6 + axis * 2);
        model->m_vertexBuffersDirty = true;
    }
    return true;
}

static void a5ParticleEntity_Init(sA5ParticleEntity* p)
{
    getMemoryArea(&p->memory, 4);
    p->position = {0x480000, 0x5000, -0xA00000};
    p->cleared = (mainGameState.bitField[0xA3] & 0x40) != 0;
    if (!lagiA5RuinSetEndpoint(p, p->cleared)) {
        lagi::platform::logging::writef("[GarilSub4Ruin] native mesh endpoint mismatch\n");
        p->getTask()->markFinished();
        return;
    }
    lagi::platform::logging::writef("[GarilSub4Ruin] ready area=4 pos=00480000,00005000,FF600000 cleared=%u\n",
        unsigned(p->cleared));
}

static void a5ParticleEntity_Update(sA5ParticleEntity* p)
{
    // Preserve existing saved story state; the native trigger and timed
    // transition are added separately. Never synthesize the completion bit.
    const bool cleared = (mainGameState.bitField[0xA3] & 0x40) != 0;
    if (cleared != p->cleared && lagiA5RuinSetEndpoint(p, cleared))
        p->cleared = cleared;
}

static void a5ParticleEntity_Draw(sA5ParticleEntity* p)
{
    auto* bundle = p->memory.m0_mainMemoryBundle;
    pushCurrentMatrix();
    translateCurrentMatrix(&p->position);
    rotateCurrentMatrixShiftedY(fixedPoint(0x08000000));
    const auto lod = gridCellDraw_GetDepthRange(pCurrentMatrix->m[2][3]);
    // 0605E7E8/0605E6B8: near mesh is the same five-node hierarchy,
    // with its four authored vertices sets selected by the native state.
    if (lod == 0)
        LCSItemBox_DrawType0Sub0(bundle, 0x80, 0xB64);
    else if (p->cleared)
        LCSItemBox_DrawType0Sub0(bundle, 0x88, 0xB6C);
    else
        LCSItemBox_DrawType0Sub0(bundle, 0x84, 0xB68);
    if (p->cleared)
        LCSItemBox_DrawType0Sub0(bundle, lod == 0 ? 0x60 : 0x64,
            lod == 0 ? 0xB44 : 0xB48);
    else
        LCSItemBox_DrawType0Sub0(bundle, 0x68, 0xB4C);

    callGridCellDraw_normalSub2(bundle, 0x598);
    LCSItemBox_UpdateType0Sub0(bundle, p->cleared ? 0x90 : 0x8C,
        p->cleared ? 0xB74 : 0xB70, fixedPoint(0x10000));
    popMatrix();
}
