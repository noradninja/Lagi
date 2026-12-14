// Staged shared native shop presentation. Included in generated townScript.cpp.
// The eventual sibling task owns this object; no global second menu/renderer.
#include "lagi/native_shop_art.h"
#include "lagi/disc_image.h"

extern sVdp2StringControl vdp2StringControlBuffer;
namespace lagi::shop {
struct FontIdentity {
    sVdp2StringControl* node=nullptr;
    u32 index=0;
    static FontIdentity capture() {
        return pVdp2StringControl?FontIdentity{pVdp2StringControl,pVdp2StringControl->m0_index}:FontIdentity{};
    }
    bool linked() const {
        if(!node)return false;
        for(auto* p=&vdp2StringControlBuffer;p;p=p->pNext)
            if(p==node)return p->m0_index==index;
        return false;
    }
    void unload() {
        if(linked()&&node!=&vdp2StringControlBuffer)lagiAzelUnloadFontByIndex(index);
        node=nullptr;
    }
};

class Presentation {
    Art art;
    std::vector<u8> characters;
    std::array<u8,mapBytes> oldMap{};
    std::array<u8,characterBytes> oldCharacters{};
    std::array<u8,paletteBytes> oldPalette{};
    s_VDP2Regs oldRegisters{};
    sVdp2StringContext oldText{};
    std::array<s_graphicEngineStatus_40BC,4> oldScroll{};
    FontIdentity previousFont,shopFont,itemFont;
    u16 oldBack=0;
    bool prepared=false,active=false;
public:
    Presentation()=default;
    Presentation(const Presentation&)=delete;
    Presentation& operator=(const Presentation&)=delete;
    bool isActive()const{return active;}
    const Art& descriptor()const{return art;}
    bool prepare(const OverlayView& overlay,u32 entry) {
        if(active)return false;
        prepared=false;
        Art next;
        std::vector<u8> scb,font;
        if(!read_art(overlay,entry,next)||!disc::read_file("SHOP.SCB",scb)||scb.size()!=characterBytes)
            return false;
        // Both original font files are type 4. Preflight before changing any
        // VDP2 or font state; the ordinary loadFnt owns their actual allocations.
        for(auto name:{"SHOP.FNT","ITEM.FNT"}){
            const auto size=std::strcmp(name,"SHOP.FNT")==0?626u:9586u;
            if(!disc::read_file(name,font)||font.size()!=size||font[2]!=0||font[3]!=4||!findFileOnDisc(name))return false;
        }
        art=std::move(next);characters=std::move(scb);prepared=true;return true;
    }
    // Call only after validating the town/script owner and the absence of a
    // competing menu or text owner. No per-frame copies of this backup.
    bool acquire() {
        if(active||!prepared||!vdp2Controls.m4_pendingVdp2Regs||!pVdp2StringControl)return false;
        auto* regs=vdp2Controls.m4_pendingVdp2Regs;
        previousFont=FontIdentity::capture();
        if(!previousFont.linked())return false;
        oldRegisters=*regs;oldText=vdp2StringContext;
        std::copy_n(graphicEngineStatus.m40BC_layersConfig,4,oldScroll.begin());
        std::memcpy(oldMap.data(),getVdp2Vram(mapOffset),oldMap.size());
        std::memcpy(oldCharacters.data(),getVdp2Vram(characterOffset),oldCharacters.size());
        std::memcpy(oldPalette.data(),getVdp2Cram(paletteOffset),oldPalette.size());
        oldBack=getVdp2VramU16(0x7fffe);
        active=true;
        // Decode the original map with Azel, then publish through the same
        // DMA/dirty-page service as other native town graphics.
        std::array<u8,mapBytes> map{};
        unpackGraphicsToVDP2(art.map.data(),map.data());
        asyncDmaCopy(map.data(),getVdp2Vram(mapOffset),mapBytes,0);
        asyncDmaCopy(characters.data(),getVdp2Vram(characterOffset),characterBytes,0);
        asyncDmaCopy(art.palette.data(),getVdp2Cram(paletteOffset),paletteBytes,0);
        // Native CARA060764FE..6592 configures NBG1, its four maps, priorities
        // and the black back-screen word. The descriptor is shared by 12 towns.
        std::array<sLayerConfig,7> layer{};
        for(unsigned i=0;i<art.layer.size();++i)
            layer[i]={static_cast<eVdp2LayerConfig>(art.layer[i].first),art.layer[i].second};
        regs->m10_CYCA0=0x3fff7fff;regs->m1C_CYCB1=0x012f456f;
        setupNBG1(layer.data());initLayerMap(1,mapOffset,mapOffset,mapOffset,mapOffset);
        // CARA06077A98..77B12: TVSTAT bit 0 clear selects a 16-pixel
        // NTSC vertical origin for NBG0 and NBG3; PAL selects zero.
        // NBG1 has the reset origin. Keep the shared layer-scroll state
        // in agreement with the pending registers and restore both on exit.
        const u16 scrollY=(VDP2Regs_.m4_TVSTAT&1u)?0u:16u;
        for(unsigned layer:{0u,1u,3u}){
            auto& scroll=graphicEngineStatus.m40BC_layersConfig[layer];
            scroll.scrollX=0;scroll.scrollY=layer==1u?0u:scrollY;
            scroll.m8_scrollFrameCount=0;
        }
        regs->m70_SCXN0=0;regs->m74_SCYN0=u32(scrollY)<<16;
        regs->m80_SCXN1=regs->m84_SCYN1=0;
        regs->m94_SCXN3=0;regs->m96_SCYN3=scrollY;
        regs->mF8_PRINA=0x0500;regs->mFA_PRINB=0x0700;regs->mFC_PRIR=0;
        regs->mF0_PRISA=regs->mF2_PRISB=regs->mF4_PRISC=regs->mF6_PRISD=0x0606;
        setVdp2VramU16(0x7fffe,0x8000);
        regs->mAC_BKTA=(regs->mAC_BKTA&0xfff80000u)|0x3ffffu;
        vdp2Controls.m_isDirty=1;
        const auto shopIndex=loadFnt("SHOP.FNT");shopFont=FontIdentity::capture();
        if(!shopFont.linked()||shopFont.index!=shopIndex||shopFont.node==previousFont.node){
            shopFont={};retire(true);return false;
        }
        const auto itemIndex=loadFnt("ITEM.FNT");itemFont=FontIdentity::capture();
        if(!itemFont.linked()||itemFont.index!=itemIndex||itemFont.node==shopFont.node||itemFont.node==previousFont.node){
            itemFont={};retire(true);return false;
        }
        return true;
    }
    bool selectFont(bool item) const {
        const auto& font=item?itemFont:shopFont;
        return active&&font.linked()&&setActiveFont(static_cast<u16>(font.index))>=0;
    }
    // Always release owned font allocations. Only restore video into the
    // same live town; never overwrite a successor overlay's video state.
    void retire(bool restoreVideo) {
        if(!active)return;
        itemFont.unload();shopFont.unload();
        if(restoreVideo&&vdp2Controls.m4_pendingVdp2Regs){
            if(previousFont.linked())setActiveFont(static_cast<u16>(previousFont.index));
            clearVdp2TextMemory();vdp2StringContext=oldText;
            asyncDmaCopy(oldMap.data(),getVdp2Vram(mapOffset),mapBytes,0);
            asyncDmaCopy(oldCharacters.data(),getVdp2Vram(characterOffset),characterBytes,0);
            asyncDmaCopy(oldPalette.data(),getVdp2Cram(paletteOffset),paletteBytes,0);
            setVdp2VramU16(0x7fffe,oldBack);
            *vdp2Controls.m4_pendingVdp2Regs=oldRegisters;
            std::copy(oldScroll.begin(),oldScroll.end(),graphicEngineStatus.m40BC_layersConfig);
            vdp2Controls.m_isDirty=1;
        }
        previousFont={};active=false;prepared=false;characters.clear();
    }
};
} // namespace lagi::shop
