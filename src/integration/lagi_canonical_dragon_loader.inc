// Included after checked factory, in dragonData.cpp. Preserve original
// loadDragon's subsequent stat and cursor morph operations.
bool lagiLoadCanonicalDragonFiles(s_workArea* parent,e_dragonLevel level){
    if(unsigned(level)>=unsigned(DR_LEVEL_MAX))return false;
    const auto& names=dragonFilenameTable[level].m_base;
    if(unsigned(level)>5){
        // The floater includes embedded riders, and higher levels have not
        // been validated for canonical retirement. Preserve that path.
        loadFile(names.MCB,&gDragonModel,0x2400);
        loadFile(names.CGB,getVdp1Pointer(0x25C12000),0);
        invalidateVdp1TextureRange(0x12000,0x3D00);
        createDragon3DModel(parent,level);
        return true;
    }
    const auto bytes=getFileSize(names.CGB);
    if(!bytes || bytes>lagi::bossGrowthCanonicalTextureCapacity)return false;
    // Use existing synchronous file service (including prepared-disc files).
    s_fileBundle* fresh=nullptr;
    if(loadFile(names.MCB,&fresh,0x2400)!=0 || !fresh)return false;
    auto owner=std::make_shared<lagi::NativeCanonicalDragonBundle>();
    if(!owner->adoptFresh(fresh))return false;
    // File service copies only after a successful read. On a missing CGB,
    // the private owner retires without changing either published global.
    if(loadFile(names.CGB,getVdp1Pointer(0x25C12000),0)!=0)return false;
    invalidateVdp1TextureRange(0x12000,bytes);
    gDragonModel=fresh;
    createDragon3DModel(parent,level);
    registerCanonicalDragon(gDragonState,std::move(owner));
    return true;
}
