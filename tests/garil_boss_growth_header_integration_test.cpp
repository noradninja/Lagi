// Compile with -Iinclude -I<AZEL_LIB>. Supply only the primitive native
// declarations needed by the real upstream texture-cache header.
#include <cstdint>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;
namespace bgfx {struct TextureHandle;}
#if LAGI_REVERSE_GROWTH_HEADERS
#include "lagi/garil_boss_growth_texture.h"
#include "lagi/garil_boss_growth_replacement.h"
#else
#include "lagi/garil_boss_growth_replacement.h"
#include "lagi/garil_boss_growth_texture.h"
#endif
#include "lagi/native_texture_cache_compat.h"
#include "lagi/native_texture_cache_compat.h"
static_assert(lagi::bossGrowthCanonicalTextureOffset==0x12000);
static_assert(lagi::bossGrowthCanonicalTextureCapacity==0x4000);
static_assert(lagi::bossGrowthTextureCapacity==lagi::bossGrowthCanonicalTextureCapacity);
static_assert(sizeof(s_quad)>sizeof(s_vertice));
int main(){}
