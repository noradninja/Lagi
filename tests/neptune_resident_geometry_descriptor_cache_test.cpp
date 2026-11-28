#include "neptune/resident_geometry_descriptor_cache.h"
#include <cassert>
#include <cstdio>
#include <memory>

static neptune::GeometryRepresentationKey key(unsigned resource)
{
    neptune::GeometryRepresentationKey value{};
    value.source={1u,resource,1u};
    value.layout=2u;
    value.coordinateConvention=1u;
    value.space=neptune::GeometrySpace::Transformed;
    return value;
}

static neptune::ResidentGeometryDependencies dependencies(float x)
{
    neptune::ResidentQuadDependency quad{};
    quad.xyz[0]=x;
    quad.width=64u;
    quad.height=32u;
    quad.flip=1u;
    return {quad};
}

int main()
{
    neptune::ResidentGeometryDescriptorCache<2> cache;
    auto ownerA=std::make_shared<int>(1);
    auto ownerB=std::make_shared<int>(2);
    std::weak_ptr<const void> weakA=ownerA;
    std::weak_ptr<const void> weakB=ownerB;

    const auto first=cache.store(key(1),weakA,dependencies(1.0f),1u);
    assert(first && first->front().xyz[0]==1.0f);
    const auto hit=cache.find(key(1),weakA,2u);
    assert(hit==first);
    assert(!cache.find(key(1),weakB,2u));
    assert(cache.stats().ownerRejects==1u);

    assert(cache.discard(key(1),weakA));
    assert(!cache.find(key(1),weakA,3u));
    const auto replacement=cache.store(key(1),weakA,dependencies(2.0f),3u);
    assert(replacement && replacement->front().xyz[0]==2.0f);

    cache.store(key(2),weakB,dependencies(3.0f),3u);
    const auto uncached=cache.store(key(3),weakB,dependencies(4.0f),3u);
    assert(uncached && cache.size()==2u && cache.stats().skipped==1u);

    ownerA.reset();
    cache.sweep(700u,600u,2u);
    assert(cache.size()==0u);
    assert(cache.stats().retired==2u);

    std::puts("Resident geometry descriptor retention and ownership PASS");
}
