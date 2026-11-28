#include "neptune/resident_geometry_cache.h"
#include <array>
#include <cassert>
#include <cstdio>

int main() {
    neptune::GeometryArena<8> arena(512);
    neptune::ResidentGeometryCache<8,4> cache;
    std::array<unsigned char,512> storage{};
    auto renderer=arena.allocate(64,64);
    assert(renderer);
    auto owner=std::make_shared<const int>(1);
    neptune::GeometryRepresentationKey key{};
    key.source={1,2,1};
    key.layout=2;
    key.coordinateConvention=1;
    std::array<unsigned char,64> first{},changed{};
    first.fill(0x41); changed.fill(0x52);
    auto a=cache.acquire(arena,storage.data(),key,owner,first.data(),first.size(),1);
    assert(a && a.offset==64);
    auto again=cache.acquire(arena,storage.data(),key,owner,first.data(),first.size(),1);
    assert(again.id==a.id && cache.stats().hits==1);
    auto b=cache.acquire(arena,storage.data(),key,owner,changed.data(),changed.size(),1);
    assert(b && b.offset!=a.offset && cache.stats().mismatches==1);
    assert(storage[a.offset]==0x41 && storage[b.offset]==0x52);
    assert(arena.used()==192 && arena.completeThrough(1) && arena.used()==128);
    auto replacement=std::make_shared<const int>(2);
    auto c=cache.acquire(arena,storage.data(),key,replacement,changed.data(),changed.size(),2);
    assert(c && c.id!=b.id && storage[c.offset]==0x52);
    assert(arena.completeThrough(2));
    replacement.reset();
    cache.sweep(arena,3);
    assert(cache.size()==0 && arena.used()==renderer.bytes);
    auto invalid=key; invalid.source={};
    assert(!cache.acquire(arena,storage.data(),invalid,owner,first.data(),first.size(),3));
    assert(!cache.acquire(arena,storage.data(),key,owner,first.data(),first.size(),0));
    auto pressure=arena.allocate(448,64);
    assert(pressure && !cache.acquire(arena,storage.data(),key,owner,first.data(),first.size(),3));
    assert(arena.retire(pressure));
    auto d=cache.acquire(arena,storage.data(),key,owner,first.data(),first.size(),3);
    assert(d);
    cache.sweep(arena,3,0);
    assert(cache.size()==1); // Current transaction pinned.
    cache.sweep(arena,4,0);
    assert(cache.size()==0 && arena.used()==128); // Still in flight.
    assert(arena.completeThrough(3) && arena.used()==64);
    {
        neptune::GeometryArena<8> proofArena(512);
        neptune::ResidentGeometryCache<8,4> proofCache;
        neptune::GeometryPayloadRevisions<8> revisions;
        revisions.wrote(0);
        auto stamp=revisions.proof(0,1);
        auto p=proofCache.acquire(proofArena,storage.data(),key,owner,first.data(),first.size(),1,stamp);
        assert(p);
        auto hit=proofCache.acquire(proofArena,storage.data(),key,owner,first.data(),first.size(),1,stamp);
        assert(hit.id==p.id && proofCache.stats().proofHits==1);
        assert(proofCache.stats().comparedBytes==0);
        assert(proofCache.stats().avoidedCompareBytes==first.size());
        revisions.wrote(0);
        stamp=revisions.proof(0,1);
        assert(proofCache.acquire(proofArena,storage.data(),key,owner,first.data(),first.size(),1,stamp).id==p.id);
        assert(proofCache.stats().comparedBytes==first.size());
        // Deliberately violate the stamp contract during an audit: fault,
        // replace (do not overwrite), and disable proof shortcuts.
        auto q=proofCache.acquire(proofArena,storage.data(),key,owner,changed.data(),changed.size(),1,stamp,true);
        assert(q && q.id!=p.id && proofCache.proofFailed());
        assert(proofCache.stats().proofFaults==1 && proofCache.stats().audits==1);
        assert(storage[p.offset]==0x41 && storage[q.offset]==0x52);
        assert(proofCache.acquire(proofArena,storage.data(),key,owner,changed.data(),changed.size(),1,stamp).id==q.id);
        assert(proofCache.stats().proofHits==1);
    }
    {
        neptune::GeometryArena<8> a(1024);
        neptune::ResidentGeometryCache<8,4> c;
        alignas(neptune::SubdivisionGeometryVertex) unsigned char data[1024]{};
        neptune::ResidentGeometryDependencies deps(1);
        deps[0].width=deps[0].height=2;
        auto fill=[](float a,float b,float c,float d,float* out) {
            out[0]=a;out[2]=b;out[8]=c;out[6]=d;
            out[1]=(a+b)*0.5f;out[3]=(a+d)*0.5f;
            out[5]=(b+c)*0.5f;out[7]=(d+c)*0.5f;
            out[4]=(out[1]+out[7])*0.5f;
        };
        neptune::SubdivisionGeometryVertex v[9]{};
        for(unsigned i=0;i<9;++i) v[i]={0,0,0,0.25f+0.25f*(i%3),0.25f+0.25f*(i/3)};
        auto r=c.acquire(a,data,key,owner,v,sizeof(v),1);
        assert(r && !c.findCertified(a,key,owner,deps,sizeof(v),1));
        assert(c.certify(key,r,data,deps,fill));
        assert(c.findCertified(a,key,owner,deps,sizeof(v),1).id==r.id);
        auto changed=deps; changed[0].flip=1;
        assert(!c.findCertified(a,key,owner,changed,sizeof(v),1));
        assert(!c.certify(key,r,data,changed,fill));
        assert(c.findCertified(a,key,owner,deps,sizeof(v),1).id==r.id);
        v[0].x=1;
        auto replacement=c.acquire(a,data,key,owner,v,sizeof(v),1);
        assert(replacement && replacement.id!=r.id);
        assert(!c.certify(key,r,data,deps,fill));
        assert(!c.findCertified(a,key,owner,deps,sizeof(v),1));
        assert(c.stats().certifiedHits==2 && c.stats().certificates==1);
        c.disableCertificates();
        assert(c.certificateFailed());
    }
    std::puts("PASS Neptune immutable resident geometry cache");
}
