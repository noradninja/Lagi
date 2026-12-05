// Isolated completed VDP1 color + coverage/priority storage. No VDP2,
// scanout or depth surfaces belong here. Only the render thread may allocate,
// select or retire these banks, after the previous GPU use has completed.
struct NeptuneVdp1ColorBank {
    void* pixels=nullptr;
    SceUID uid=-1;
    SceGxmColorSurface surface{};
    SceGxmTexture texture{};
};
static NeptuneVdp1ColorBank g_vdp1ColorBanks[2]{};

static void releaseVdp1ColorBank(NeptuneVdp1ColorBank& bank) {
    freeMovieMappedBlock(bank.uid,bank.pixels);
    bank=NeptuneVdp1ColorBank{};
}
static void releaseVdp1ColorBanks() {
    for(auto& bank:g_vdp1ColorBanks)releaseVdp1ColorBank(bank);
}
// Explicit logical bank number, never inferred from g_gxmDrawBuffer or the
// Saturn command-list selector. Bank 1 is not allocated by normal rendering.
// A failed allocation/descriptor setup must leave the other bank untouched.
static NeptuneVdp1ColorBank* ensureVdp1ColorStorage(NeptuneVdp1ColorBank& bank,unsigned index) {
    if(bank.pixels)return &bank;
    const auto attribs=static_cast<SceGxmMemoryAttribFlags>(
        SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE);
    constexpr unsigned bytes=kGxmPitch*kHeight*4u;
    bank.pixels=probeCdramAlloc(bytes,attribs,&bank.uid);
    const bool inCdram=bank.pixels!=nullptr;
    if(!bank.pixels)bank.pixels=probeGpuAlloc(bytes,attribs,&bank.uid);
    logging::writef("[VDP2SpriteMemory] cdram=%u payloadBytes=%u bank=%u\n",
        unsigned(inCdram),bytes,index);
    if(!bank.pixels) {
        releaseVdp1ColorBank(bank);return nullptr;
    }
    if(sceGxmColorSurfaceInit(&bank.surface,SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,kWidth,kHeight,kGxmPitch,bank.pixels)<0 ||
        sceGxmTextureInitLinear(&bank.texture,bank.pixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,kGxmPitch,kHeight,0)<0) {
        releaseVdp1ColorBank(bank);return nullptr;
    }
    sceGxmTextureSetMinFilter(&bank.texture,SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetMagFilter(&bank.texture,SCE_GXM_TEXTURE_FILTER_POINT);
    return &bank;
}

static NeptuneVdp1ColorBank* ensureVdp1ColorBank(unsigned index) {
    return index<2?ensureVdp1ColorStorage(g_vdp1ColorBanks[index],index):nullptr;
}
