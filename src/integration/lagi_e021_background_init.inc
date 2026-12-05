// Include in the E021 overlay TU with native VDP2/map6/town declarations.
// Preflight the complete authored background before changing live registers.
#include "lagi/e021_background_plan.h"
#include "lagi/disc_image.h"
#include "lagi/resident_video.h"
#include <cstring>

bool lagiInitializeE021Background(sTownOverlay& overlay,std::int32_t& scale){
    lagi::E021BackgroundPlan p;
    if(!lagi::decodeE021Background({overlay.m_data,overlay.m_dataSize,overlay.m_base},p))return false;
    // The shared native command switches accept only these decoded types.
    // Require the actual E021 descriptors, not any syntactically valid enum.
    const std::array<std::vector<lagi::E021BackgroundPlan::Setting>,4> authored{{
        {{2,1},{5,1},{6,1},{7,0},{27,2},{11,8},{34,1},{37,1}},
        {{31,1},{13,1}},{{31,1},{13,1}},{{44,1}}}};
    for(unsigned i=0;i<authored.size();++i){
        if(p.config[i].size()!=authored[i].size())return false;
        for(unsigned j=0;j<authored[i].size();++j)
            if(p.config[i][j].type!=authored[i][j].type||p.config[i][j].value!=authored[i][j].value)return false;
    }
    if(p.lineColor!=0x15200||p.backColor!=0x15300||p.scale!=0x8e14)return false;
    for(unsigned i=0;i<2;++i)for(unsigned j=0;j<16;++j)
        if(p.maps[i][j]!=(j?0x64000u:0x60000u+0x800u*i))return false;
    constexpr std::array<const char*,3> names{"EVT021.SCB","EVT021.PNB","SPACE.PNB"};
    constexpr std::array<std::size_t,3> sizes{116736,4096,2048};
    std::array<std::vector<std::uint8_t>,3> data;
    for(unsigned i=0;i<data.size();++i)
        if(p.files[i].name!=names[i]||!lagi::disc::read_file(p.files[i].name.c_str(),data[i])||data[i].size()!=sizes[i])return false;
    // Shared coefficient owners are permanent; setupVdp2Table installs data()
    // as DMA source before resetting entries, so require their existing size.
    if(coefficientA0.size()!=512||coefficientA1.size()!=512||coefficientB0.size()!=512||coefficientB1.size()!=512)return false;
    reinitVdp2();initNBG1Layer();
    for(const auto& copy:p.palettes)asyncDmaCopy(overlay.getSaturnPtr(copy.source),getVdp2Cram(copy.destination),copy.length,0);
    std::array<sLayerConfig,9> rgb{};
    for(unsigned i=0;i<p.config[0].size();++i)rgb[i]={static_cast<eVdp2LayerConfig>(p.config[0][i].type),p.config[0][i].value};
    setupRGB0(rgb.data());
    const sLayerConfig a[]={{m31_RxKTE,1},{m13,1},{m0_END,0}};
    const sLayerConfig b[]={{m31_RxKTE,1},{m0_END,0}};
    setupRotationParams(a);setupRotationParams2(b);
    // MAIN060343F0: rotation B plane size command13 uses bits14..15.
    // The supplied setupRotationParams2 lacks this case; keep it local.
    auto* regs=vdp2Controls.m4_pendingVdp2Regs;
    regs->m3A_PLSZ=(regs->m3A_PLSZ&0x3fffu)|0x4000u;
    for(unsigned i=0;i<data.size();++i){
        auto* destination=getVdp2Vram(p.files[i].destination);
        std::memcpy(destination,data[i].data(),data[i].size());
        lagi::resident_video::record_load(p.files[i].name.c_str(),destination,data[i].size());
    }
    regs->mE_RAMCTL=(regs->mE_RAMCTL&0xff00u)|p.ramctlLow;
    regs->m10_CYCA0=p.cycleA0;
    for(unsigned i=0;i<2;++i){
        std::array<u32,16> planes{};
        for(unsigned j=0;j<16;++j)planes[j]=0x25e00000u+p.maps[i][j];
        setupRotationMapPlanes(i,planes);
    }
    setupVdp2Table(6,coefficientA0,coefficientA1,getVdp2Vram(0x20000),0x80);
    setupVdp2Table(7,coefficientB0,coefficientB1,getVdp2Vram(0x24000),0x80);
    initRotationCoefficientTables(5,getVdp2Vram(0x2a000));
    setVdp2VramU16(0x2a400,0);setVdp2VramU16(0x2a600,0);
    regs->mA8_LCTA=(regs->mA8_LCTA&0xfff80000u)|p.lineColor;
    regs->mAC_BKTA=(regs->mAC_BKTA&0xfff80000u)|p.backColor;
    regs->mF0_PRISA=p.priorities[0];regs->mF2_PRISB=p.priorities[1];
    regs->mF4_PRISC=p.priorities[2];regs->mF6_PRISD=p.priorities[3];
    regs->mF8_PRINA=p.priorities[4];regs->mFA_PRINB=p.priorities[5];regs->mFC_PRIR=p.priorities[6];
    // MAIN060344C0 command44 is sprite CCEN bit6, not RBG0 bit4.
    regs->mEC_CCCTL=(regs->mEC_CCCTL&0xfeffu)|0x0100u;
    regs->mEC_CCCTL=(regs->mEC_CCCTL&0xffbfu)|0x0040u;
    regs->mE0_SPCTL=(regs->mE0_SPCTL&0xf8ffu)|0x0300u;
    regs->mE0_SPCTL=(regs->mE0_SPCTL&0xfff0u)|3u;
    regs->mE0_SPCTL=(regs->mE0_SPCTL&0xcfffu)|0x1000u;
    regs->mB8_OVPNRA=p.overPattern;
    vdp2Controls.m_isDirty=true;scale=static_cast<std::int32_t>(p.scale);
    return true;
}
