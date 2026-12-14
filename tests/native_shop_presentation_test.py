"""Host exercise of staged shop presentation; real assets/decoder, mock Vita services."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

repo=Path(__file__).resolve().parents[1]
source=(Path(sys.argv[2])/'VDP2.cpp').read_text()
start=source.index('void unpackGraphicsToVDP2(u8* compressedData, u8* destination)')
end=source.index('\nvoid loadFont()',start)
with tempfile.TemporaryDirectory() as tmp,zipfile.ZipFile(sys.argv[1]) as disc:
    root=Path(tmp)
    for name in ('TWN_CARA.PRG','SHOP.SCB','SHOP.FNT','ITEM.FNT'):
        (root/name).write_bytes(disc.read(name))
    pre=r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using s16=int16_t;
struct sVdp2StringControl {u32 m0_index=0;sVdp2StringControl *pPrevious=nullptr,*pNext=nullptr;};
sVdp2StringControl vdp2StringControlBuffer, townFont{1},shopFont{2},itemFont{3};
sVdp2StringControl* pVdp2StringControl=&townFont;
struct s_VDP2Regs {
 u32 m10_CYCA0=0x12345678,m1C_CYCB1=0x23456789,mAC_BKTA=0x80040000;
 u16 mF8_PRINA=3,mFA_PRINB=2,mFC_PRIR=1,mF0_PRISA=4,mF2_PRISB=4,mF4_PRISC=4,mF6_PRISD=4;
 u16 m20_BGON=0x19,m4_TVSTAT=0,m94_SCXN3=9,m96_SCYN3=7;
 u32 m70_SCXN0=1,m74_SCYN0=2,m80_SCXN1=3,m84_SCYN1=4;
} regs,VDP2Regs_;
struct {s_VDP2Regs* m4_pendingVdp2Regs=&regs;unsigned m_isDirty=0;}vdp2Controls;
struct sVdp2StringContext {int marker=17;}vdp2StringContext;
struct s_graphicEngineStatus_40BC {s16 scrollX=11,scrollY=12;u16 m8_scrollFrameCount=5;};
struct {s_graphicEngineStatus_40BC m40BC_layersConfig[4];}graphicEngineStatus;
enum eVdp2LayerConfig {m0_END,m2_CHCN=2,m5_CHSZ=5,m6_PNB=6,m7_CNSM=7,m12_PLSZ=12,m40_CAOS=40};
struct sLayerConfig{eVdp2LayerConfig m_configType;u32 m_value;};
std::array<u8,0x80000> vram{};std::array<u8,0x1000> cram{};
unsigned dmaCalls=0,clears=0,loads=0,unloads=0;
bool failItem=false,missing=false;
u8* getVdp2Vram(u32 a){return vram.data()+a;}u8* getVdp2Cram(u32 a){return cram.data()+a;}
u16 getVdp2VramU16(u32 a){return u16(vram[a]*256u+vram[a+1]);}
void setVdp2VramU16(u32 a,u16 v){vram[a]=v>>8;vram[a+1]=v;}
void asyncDmaCopy(void* from,void* to,u32 n,u32){++dmaCalls;std::memcpy(to,from,n);}
void setupNBG1(const sLayerConfig* layer){assert(layer[0].m_configType==2&&layer[5].m_value==6&&layer[6].m_configType==0);regs.m20_BGON|=2;}
void initLayerMap(u32 l,u32 a,u32 b,u32 c,u32 d){assert(l==1&&a==0x6e000&&a==b&&a==c&&a==d);}
std::string directory;
namespace lagi::disc {bool read_file(const char* name,std::vector<u8>& out){
 if(missing&&std::strcmp(name,"ITEM.FNT")==0)return false;
 std::ifstream f(directory+"/"+name,std::ios::binary);if(!f)return false;
 out.assign(std::istreambuf_iterator<char>(f),{});return true;
}}
bool findFileOnDisc(const char*){return true;}
u16 loadFnt(const char* name){
 ++loads;auto* node=std::strcmp(name,"SHOP.FNT")==0?&shopFont:&itemFont;
 if(node==&itemFont&&failItem)return 0xffff;
 auto* tail=&vdp2StringControlBuffer;while(tail->pNext)tail=tail->pNext;
 tail->pNext=node;node->pPrevious=tail;node->pNext=nullptr;pVdp2StringControl=node;return node->m0_index;
}
void lagiAzelUnloadFontByIndex(u32 index){
 for(auto* node=vdp2StringControlBuffer.pNext;node;node=node->pNext)if(node->m0_index==index){
  ++unloads;assert(node->pPrevious);node->pPrevious->pNext=node->pNext;
  if(node->pNext)node->pNext->pPrevious=node->pPrevious;
  if(pVdp2StringControl==node)pVdp2StringControl=node->pPrevious;
  node->pNext=node->pPrevious=nullptr;return;
 }
}
int setActiveFont(u16 index){for(auto* node=&vdp2StringControlBuffer;node;node=node->pNext)if(node->m0_index==index){pVdp2StringControl=node;return 0;}return -1;}
void clearVdp2TextMemory(){++clears;}
'''
    post=r'''
using namespace lagi::shop;
int main(int argc,char** argv){
 assert(argc==2);directory=argv[1];std::vector<u8> overlay,characters;
 assert(lagi::disc::read_file("TWN_CARA.PRG",overlay));assert(lagi::disc::read_file("SHOP.SCB",characters));
 OverlayView view{0x6054000,overlay.data(),overlay.size()};
 vdp2StringControlBuffer.pNext=&townFont;townFont.pPrevious=&vdp2StringControlBuffer;
 vram.fill(0x5a);cram.fill(0x6b);const auto originalVram=vram;const auto originalCram=cram;
 Presentation p;assert(!p.acquire());missing=true;assert(!p.prepare(view,0x6077c80));assert(!p.acquire()&&dmaCalls==0);missing=false;
 assert(p.prepare(view,0x6077c80));assert(p.acquire()&&p.isActive());assert(!p.acquire()&&!p.prepare(view,0x6077c80));
 assert(dmaCalls==3&&loads==2&&unloads==0&&regs.mF8_PRINA==0x500&&regs.mFA_PRINB==0x700);
 assert(regs.m10_CYCA0==0x3fff7fff&&regs.m1C_CYCB1==0x012f456f);
 assert(regs.mAC_BKTA==0x8003ffff&&getVdp2VramU16(0x7fffe)==0x8000);
 assert(regs.m94_SCXN3==0&&regs.m96_SCYN3==16&&regs.m74_SCYN0==0x100000&&regs.m84_SCYN1==0);
 assert(graphicEngineStatus.m40BC_layersConfig[0].scrollY==16&&graphicEngineStatus.m40BC_layersConfig[1].scrollY==0);
 assert(graphicEngineStatus.m40BC_layersConfig[3].scrollY==16&&graphicEngineStatus.m40BC_layersConfig[3].m8_scrollFrameCount==0);
 assert(std::equal(characters.begin(),characters.end(),vram.begin()+characterOffset));
 assert(vram[mapOffset]==0x0e&&vram[mapOffset+1]==1&&cram[paletteOffset]==0xff);
 assert(p.selectFont(false)&&pVdp2StringControl==&shopFont);assert(p.selectFont(true)&&pVdp2StringControl==&itemFont);
 vdp2StringContext.marker=42;graphicEngineStatus.m40BC_layersConfig[0].scrollX=50;
 p.retire(true);p.retire(true);assert(!p.isActive()&&vram==originalVram&&cram==originalCram&&unloads==2&&clears==1);
 assert(pVdp2StringControl==&townFont&&regs.mF8_PRINA==3&&regs.mAC_BKTA==0x80040000);
 assert(vdp2StringContext.marker==17&&graphicEngineStatus.m40BC_layersConfig[0].scrollX==11);
 assert(regs.m94_SCXN3==9&&regs.m96_SCYN3==7&&regs.m74_SCYN0==2);
 assert(graphicEngineStatus.m40BC_layersConfig[3].scrollY==12&&graphicEngineStatus.m40BC_layersConfig[3].m8_scrollFrameCount==5);
 // Partial font acquisition must roll back the acquired font and video.
 failItem=true;assert(p.prepare(view,0x6077c80)&&!p.acquire()&&!p.isActive());failItem=false;
 assert(unloads==3&&vram==originalVram&&cram==originalCram&&pVdp2StringControl==&townFont);
 VDP2Regs_.m4_TVSTAT=1;
 assert(p.prepare(view,0x6077c80)&&p.acquire());
 assert(regs.m96_SCYN3==0&&regs.m74_SCYN0==0&&graphicEngineStatus.m40BC_layersConfig[3].scrollY==0);
 // Successor state must not be replaced by old backup.
 vram[mapOffset]=123;cram[paletteOffset]=45;regs.mF8_PRINA=7;
 p.retire(false);assert(vram[mapOffset]==123&&cram[paletteOffset]==45&&regs.mF8_PRINA==7&&unloads==5);
 assert(!p.selectFont(true)&&!p.isActive());
 puts("PASS actual map/SCB/palette, font acquisition, native video setup, rollback and retirement");
}
'''
    (root/'test.cpp').write_text(pre+source[start:end]+'\n'+(repo/'src/integration/lagi_town_shop_presentation.inc').read_text()+post)
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-I'+str(repo/'include'),str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test'),str(root)],check=True)
