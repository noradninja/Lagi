#pragma once
#include "kernel/fileBundle.h"
#include "kernel/animation.h"
#include "processModel.h"
#include "lagi/native_canonical_dragon_bundle.h"
#include <map>
namespace lagi {
// Only fresh E021 bundles are registered. Actor raw data is malloc-owned;
// NPC loadFile raw data is new[]-owned. Never exchange their deallocators.
struct E021DecodedBundle {
    std::unique_ptr<NativeCanonicalDragonBundle> owner;
    bool adopted{};
};
inline std::map<s_fileBundle*,E021DecodedBundle> e021DecodedBundles;
inline bool registerE021DecodedBundle(s_fileBundle* bundle,bool adopt){
    if(!bundle||e021DecodedBundles.count(bundle))return false;
    auto owner=std::make_unique<NativeCanonicalDragonBundle>();
    if(!(adopt?owner->adoptFresh(bundle):owner->borrowFresh(bundle)))return false;
    e021DecodedBundles.emplace(bundle,E021DecodedBundle{std::move(owner),adopt});
    return true;
}
inline bool retireE021DecodedBundle(s_fileBundle* bundle,bool adopted){
    auto found=e021DecodedBundles.find(bundle);
    if(found==e021DecodedBundles.end()||found->second.adopted!=adopted)return false;
    found->second.owner->reset();e021DecodedBundles.erase(found);return true;
}
}
