#include "field/fieldDebrisScatter.h"
#include "field/field_a5/a5_gridDeferredDraw.h"

// Original 06058182/0605811C/06057EEE: two independent LCS switches.
struct LagiA5RuinSwitch : public s_workAreaTemplateWithArg<LagiA5RuinSwitch, sSaturnPtr>
{
    s_memoryAreaOutput memory;
    sVec3_FP position, rotation;
    sFieldModelRenderContext context;
    s32 goalYaw;
    unsigned index, rateIndex;
    bool opened, pending, visible;
};

static void lagiA5RuinSwitchDebris(LagiA5RuinSwitch* p, bool reverse)
{
    auto* bundle = p->memory.m0_mainMemoryBundle;
    const auto modelKey = readSaturnU16(gFLD_A5->getSaturnPtr(0x06098F6C + 2*p->index));
    const auto poseKey = readSaturnU16(gFLD_A5->getSaturnPtr(0x06098F70 + 2*p->index));
    sDebrisScatterParams params{};
    initDebrisScatterConfig(&params, modelKey, poseKey);
    params.m8_spread = MTH_Mul(fixedPoint(readMaxScalarFromBundleTree(bundle->getRawBuffer(), bundle->getRawFileOffset(modelKey))), fixedPoint(0x20000));
    params.m10_pPosition = &p->position;
    params.m14_pRotation = &p->rotation;
    params.m38 = fixedPoint(0xA000);
    params.m44_soundEffect = 0x73;
    params.m_pBundle = bundle;
    createDebrisScatterTask(p, &params, reverse);
}

static void lagiA5RuinSwitchSelect(p_workArea parent)
{
    auto* p = static_cast<LagiA5RuinSwitch*>(parent);
    if (p->opened || p->pending)
        return;
    playSystemSoundEffect(0x72);
    lagiA5RuinSwitchDebris(p, false);
    p->pending = true;
    p->context.m18_visibilityFlags |= 1;
    lagi::platform::logging::writef("[GarilSub4Ruin] switch selected index=%u\n", p->index);
}

static void lagiA5RuinSwitchInit(LagiA5RuinSwitch* p, sSaturnPtr arg)
{
    getMemoryArea(&p->memory, 4);
    p->index = readSaturnU32(arg);
    p->position = readSaturnVec3(arg + 4);
    p->rotation = readSaturnVec3(arg + 0x10);
    p->goalYaw = readSaturnS32(arg + 0x1C);
    p->rateIndex = 0;
    p->pending = false;
    p->visible = false;
    p->opened = mainGameState.getBit566(0x6EA + p->index);
    initFieldModelRenderContext(&p->context, p, reinterpret_cast<void*>(&lagiA5RuinSwitchSelect), &p->position, nullptr, 1, 0, -1, 0, 0);
    if (p->opened) {
        p->rotation[1] = fixedPoint(p->goalYaw);
        p->context.m18_visibilityFlags |= 1;
        lagiA5RuinSwitchDebris(p, true);
    }
}

static void lagiA5RuinSwitchUpdate(LagiA5RuinSwitch* p)
{
    updateFieldModelRenderContext(&p->context);
    p->visible = !checkPositionVisibilityAgainstFarPlane(&p->position);
    if (p->pending) {
        const s32 delta = p->goalYaw - p->rotation[1].asS32();
        if (delta > -0xB60B6 && delta < 0xB60B6) {
            mainGameState.setBit566(0x6EA + p->index);
            p->pending = false;
            p->opened = true;
            lagi::platform::logging::writef("[GarilSub4Ruin] switch settled index=%u bit=%X\n", p->index, 0x6EA+p->index);
        } else {
            if ((randomNumber() & 15) == 0)
                p->rateIndex = (p->rateIndex + 1) & 3;
            const auto rate = readSaturnS32(gFLD_A5->getSaturnPtr(0x06098FB4 + 4*p->rateIndex));
            p->rotation[1] += fixedPoint(delta > 0 ? rate : -rate);
        }
    }
    const auto table = (p->opened || p->pending) ? 0x06098F68 : 0x06098F64;
    const auto collision = readSaturnU16(gFLD_A5->getSaturnPtr(table + 2*p->index));
    a5GridDraw_cullAndEnqueueWithTransform_06077074(p->memory.m0_mainMemoryBundle,
        collision, &p->position, &p->rotation);
}

static void lagiA5RuinSwitchDraw(LagiA5RuinSwitch* p)
{
    if (!p->visible)
        return;
    pushCurrentMatrix();
    translateCurrentMatrix(&p->position);
    const auto lod = gridCellDraw_GetDepthRange(pCurrentMatrix->m[2][3]);
    rotateCurrentMatrixZYX(&p->rotation);
    const bool openMesh = p->opened || p->pending;
    const auto offset = 8*p->index + 2*lod;
    const auto model = readSaturnU16(gFLD_A5->getSaturnPtr((openMesh ? 0x06098F94 : 0x06098F74) + offset));
    const auto pose = readSaturnU16(gFLD_A5->getSaturnPtr((openMesh ? 0x06098FA4 : 0x06098F84) + offset));
    LCSItemBox_DrawType0Sub0(p->memory.m0_mainMemoryBundle, model, pose);
    popMatrix();
}

static LagiA5RuinSwitch* lagiA5CreateRuinSwitch(p_workArea parent, unsigned i)
{
    static const LagiA5RuinSwitch::TypedTaskDefinition definition = {
        &lagiA5RuinSwitchInit, &lagiA5RuinSwitchUpdate, &lagiA5RuinSwitchDraw, nullptr
    };
    return createSubTaskWithArg<LagiA5RuinSwitch>(parent,
        gFLD_A5->getSaturnPtr(0x06098F24 + 0x20*i), &definition);
}

static void lagiA5RuinInspect(p_workArea)
{
    const auto flags = mainGameState.bitField[0x70];
    if (flags & 1) startFieldScriptSkippable(9, 0x5BE);
    else if (flags & 2) startFieldScriptSkippable(8, 0x5BD);
    else if (flags & 4) startFieldScriptSkippable(7, 0x5BC);
    else startFieldScriptSkippable(6, 0x5BB);
}

// FLD_A5 0605E99C initialization; 0605E7E8 covered draw;
// 0605E6B8 cleared draw; 0605E528 initial/final near-mesh selection.
// The native entity name is historical: it owns the solid buried ruin.
struct sA5ParticleEntity : public s_workAreaTemplate<sA5ParticleEntity>
{
    s_memoryAreaOutput memory;
    sVec3_FP position;
    bool cleared;
    bool morphing;
    unsigned morphFrame;
    sFieldModelRenderContext context;
    LagiA5RuinSwitch* switches[2];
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
    p->morphing = false;
    p->morphFrame = 0;
    p->cleared = (mainGameState.bitField[0xA3] & 0x40) != 0;
    if (!lagiA5RuinSetEndpoint(p, p->cleared)) {
        lagi::platform::logging::writef("[GarilSub4Ruin] native mesh endpoint mismatch\n");
        p->getTask()->markFinished();
        return;
    }
    initFieldModelRenderContext(&p->context, p, reinterpret_cast<void*>(&lagiA5RuinInspect), &p->position, nullptr, 1, 0, -1, 0, 0);
    p->switches[0] = lagiA5CreateRuinSwitch(p, 0);
    p->switches[1] = lagiA5CreateRuinSwitch(p, 1);
    lagi::platform::logging::writef("[GarilSub4Ruin] ready area=4 pos=00480000,00005000,FF600000 cleared=%u\n",
        unsigned(p->cleared));
}

// 0605E442/0605E5A8: three 60-frame stages, signed short deltas.
static bool lagiA5AdvanceRuinMorph(sA5ParticleEntity* p)
{
    if (++p->morphFrame >= 180)
        return false;
    const auto stage = p->morphFrame / 60;
    auto* bundle = p->memory.m0_mainMemoryBundle;
    const auto* raw = bundle->getRawBuffer();
    for (unsigned i=0; i<4; ++i) {
        const auto row = gFLD_A5->getSaturnPtr(0x0609C4E4 + i*10);
        const auto* a = raw + bundle->getRawFileOffset(readSaturnU16(row+stage*2));
        const auto* b = raw + bundle->getRawFileOffset(readSaturnU16(row+(stage+1)*2));
        auto* model = p->morphMeshes[i];
        if (READ_BE_U32(a+4) != model->m8_vertices.size() ||
            READ_BE_U32(b+4) != model->m8_vertices.size()) {
            lagi::platform::logging::writef("[GarilSub4Ruin] invalid morph count stage=%u mesh=%u\n", stage, i);
            return false;
        }
        const auto* va = raw + READ_BE_U32(a+8);
        const auto* vb = raw + READ_BE_U32(b+8);
        lagi::azel_bridge::retire_native_model(model);
        for (unsigned v=0; v<model->m8_vertices.size(); ++v)
            for (unsigned axis=0; axis<3; ++axis) {
                const auto offset = v*6 + axis*2;
                const s32 delta = (s32(READ_BE_S16(vb+offset)) - s32(READ_BE_S16(va+offset))) / 60;
                model->m8_vertices[v][axis] = s16(model->m8_vertices[v][axis] + delta);
            }
        model->m_vertexBuffersDirty = true;
    }
    return true;
}

static void a5ParticleEntity_Update(sA5ParticleEntity* p)
{
    if (p->morphing) {
        if (!lagiA5AdvanceRuinMorph(p)) {
            if (p->morphFrame != 180) {
                // Keep the story gate closed on an invalid resource.
                p->morphing = false;
                lagiA5RuinSetEndpoint(p, false);
                return;
            }
            enqueuePlaySoundEffect(104, 2, 0, 0);
            mainGameState.bitField[0xA3] |= 0x40;
            p->cleared = true;
            p->morphing = false;
            playSystemSoundEffect(105);
            lagi::platform::logging::writef("[GarilSub4Ruin] native morph completed frames=180\n");
        }
        return;
    }
    if (!p->cleared && (mainGameState.bitField[0x96] & 2)) {
        playPCM(p, 104);
        p->morphFrame = 0;
        p->morphing = true;
        p->context.m18_visibilityFlags |= 1;
        lagi::platform::logging::writef("[GarilSub4Ruin] native morph start\n");
        return;
    }
    const bool busy = (p->switches[0] && p->switches[0]->pending) ||
        (p->switches[1] && p->switches[1]->pending);
    if (busy) p->context.m18_visibilityFlags |= 1;
    else p->context.m18_visibilityFlags &= ~1;
    updateFieldModelRenderContext(&p->context);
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
    if (lod == 0 || p->morphing)
        LCSItemBox_DrawType0Sub0(bundle, 0x80, 0xB64);
    else if (p->cleared)
        LCSItemBox_DrawType0Sub0(bundle, 0x88, 0xB6C);
    else
        LCSItemBox_DrawType0Sub0(bundle, 0x84, 0xB68);
    if (p->cleared || p->morphing)
        LCSItemBox_DrawType0Sub0(bundle, lod == 0 ? 0x60 : 0x64,
            lod == 0 ? 0xB44 : 0xB48);
    else
        LCSItemBox_DrawType0Sub0(bundle, 0x68, 0xB4C);

    callGridCellDraw_normalSub2(bundle, 0x598);
    if (!p->morphing)
        LCSItemBox_UpdateType0Sub0(bundle, p->cleared ? 0x90 : 0x8C,
        p->cleared ? 0xB74 : 0xB70, fixedPoint(0x10000));
    popMatrix();
}
