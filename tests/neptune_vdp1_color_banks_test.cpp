#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <unordered_map>
using SceUID=int;
using SceGxmMemoryAttribFlags=unsigned;
constexpr unsigned kWidth=960,kHeight=544,kGxmPitch=1024;
constexpr unsigned SCE_GXM_MEMORY_ATTRIB_READ=1,SCE_GXM_MEMORY_ATTRIB_WRITE=2;
constexpr unsigned SCE_GXM_COLOR_FORMAT_A8B8G8R8=1,SCE_GXM_COLOR_SURFACE_LINEAR=2,
    SCE_GXM_COLOR_SURFACE_SCALE_NONE=3,SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT=4,
    SCE_GXM_TEXTURE_FORMAT_A8B8G8R8=5,SCE_GXM_TEXTURE_FILTER_POINT=6;
struct SceGxmColorSurface {void* data=nullptr;};
struct SceGxmTexture {void* data=nullptr;unsigned min=0,mag=0;};
static bool failCdram=false,failSystem=false,failSurface=false,failTexture=false;
static unsigned allocations=0,freed=0;
static std::unordered_map<SceUID,void*> live;
static void* allocate(unsigned bytes,unsigned attrs,SceUID* uid,bool fail) {
    assert(bytes==kGxmPitch*kHeight*4 && attrs==3);
    if(fail){*uid=-2;return nullptr;}
    void* p=std::calloc(1,bytes);assert(p);
    *uid=int(++allocations);live[*uid]=p;return p;
}
static void* probeCdramAlloc(unsigned n,unsigned a,SceUID* u){return allocate(n,a,u,failCdram);}
static void* probeGpuAlloc(unsigned n,unsigned a,SceUID* u){return allocate(n,a,u,failSystem);}
static void freeMovieMappedBlock(SceUID& uid,void*& p){
    if(uid>=0){assert(live.at(uid)==p);live.erase(uid);std::free(p);++freed;}
    uid=-1;p=nullptr;
}
static int sceGxmColorSurfaceInit(SceGxmColorSurface* s,unsigned f,unsigned t,unsigned sc,
    unsigned o,unsigned w,unsigned h,unsigned pitch,void* p){
    assert(f==1&&t==2&&sc==3&&o==4&&w==kWidth&&h==kHeight&&pitch==kGxmPitch);
    s->data=p;return failSurface?-1:0;
}
static int sceGxmTextureInitLinear(SceGxmTexture* t,void* p,unsigned f,unsigned w,unsigned h,unsigned m){
    assert(f==5&&w==kGxmPitch&&h==kHeight&&m==0);t->data=p;return failTexture?-1:0;
}
static void sceGxmTextureSetMinFilter(SceGxmTexture* t,unsigned f){t->min=f;}
static void sceGxmTextureSetMagFilter(SceGxmTexture* t,unsigned f){t->mag=f;}
namespace logging {template<class... Args>void writef(const char*,Args...) {}}
#include "../src/platform/vita/neptune_vdp1_color_banks.inc"
static void empty(const NeptuneVdp1ColorBank& b){
    assert(!b.pixels&&b.uid==-1&&!b.surface.data&&!b.texture.data);
}
int main(){
    assert(!ensureVdp1ColorBank(2));assert(allocations==0);
    auto* a=ensureVdp1ColorBank(0);assert(a&&allocations==1&&live.size()==1);
    assert(a->surface.data==a->pixels&&a->texture.data==a->pixels);
    assert(a->texture.min==6&&a->texture.mag==6);
    empty(g_vdp1ColorBanks[1]);
    auto* p=static_cast<std::uint32_t*>(a->pixels);p[0]=0xE0123456u;p[kGxmPitch*kHeight-1]=0x80ABCDEFu;
    assert(ensureVdp1ColorBank(0)==a&&allocations==1);
    failCdram=failSystem=true;assert(!ensureVdp1ColorBank(1));empty(g_vdp1ColorBanks[1]);
    failSystem=false;failSurface=true;assert(!ensureVdp1ColorBank(1));empty(g_vdp1ColorBanks[1]);
    failSurface=false;failTexture=true;assert(!ensureVdp1ColorBank(1));empty(g_vdp1ColorBanks[1]);
    failTexture=false;auto* b=ensureVdp1ColorBank(1);assert(b&&b!=a&&b->pixels!=a->pixels&&live.size()==2);
    assert(b->surface.data==b->pixels&&b->texture.data==b->pixels&&b->texture.min==6&&b->texture.mag==6);
    assert(p[0]==0xE0123456u&&p[kGxmPitch*kHeight-1]==0x80ABCDEFu);
    auto* q=static_cast<std::uint32_t*>(b->pixels);q[0]=0xFF010203u;assert(p[0]==0xE0123456u);
    assert(ensureVdp1ColorBank(1)==b&&q[0]==0xFF010203u);
    releaseVdp1ColorBank(*b);empty(*b);assert(live.size()==1&&p[0]==0xE0123456u);
    assert(ensureVdp1ColorBank(1)==b&&live.size()==2);
    releaseVdp1ColorBanks();empty(*a);empty(*b);assert(live.empty()&&freed==allocations);
    releaseVdp1ColorBanks();assert(freed==allocations);
    std::puts("PASS lazy independent banks, CDRAM fallback, descriptor failure, metadata isolation, release/retry");
}
