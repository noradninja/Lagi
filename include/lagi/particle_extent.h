#pragma once
namespace lagi {
// A nonempty VDP1 dot still covers its endpoint. Triangles with two
// coincident sides instead rasterize no fragments on GXM.
constexpr int particleExtent(int pixels, int scaled) {
    return pixels || !scaled ? pixels : (scaled < 0 ? -1 : 1);
}
}
