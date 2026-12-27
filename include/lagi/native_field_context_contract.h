#pragma once
#include <cstddef>
#include <type_traits>

namespace lagi::field_callback {

// Compile against the real native declarations, not Saturn address offsets.
// The upstream model publisher exposes its model context through the common
// interaction target representation. Check storage compatibility before any
// new bindings can rely on that representation. This does NOT prove legal
// aliasing, object lifetime, field semantics, or callability of a void*.
template<class Model, class Target, class OwnerPointer>
consteval bool native_context_storage_contract() {
    static_assert(std::is_standard_layout_v<Model>);
    static_assert(std::is_standard_layout_v<Target>);
    static_assert(sizeof(Model) == sizeof(Target));
    static_assert(alignof(Model) == alignof(Target));
    using Callback = decltype(Target::m4_callback);
    static_assert(std::is_same_v<Callback, void(*)(OwnerPointer, Target*)>);
    static_assert(std::is_same_v<decltype(Model::m4_initCallback), void*>);

#define LAGI_MATCH_CONTEXT_STORAGE(modelMember, targetMember) \
    static_assert(offsetof(Model, modelMember) == offsetof(Target, targetMember)); \
    static_assert(sizeof(decltype(Model::modelMember)) == sizeof(decltype(Target::targetMember)))
    LAGI_MATCH_CONTEXT_STORAGE(m0_parentWorkArea, m0);
    LAGI_MATCH_CONTEXT_STORAGE(m4_initCallback, m4_callback);
    LAGI_MATCH_CONTEXT_STORAGE(m8_pPosition, m8_LCSWorldCoordinates);
    LAGI_MATCH_CONTEXT_STORAGE(mC_pNormal, mC_optionalRotation);
    LAGI_MATCH_CONTEXT_STORAGE(m10_flags, m10_flags);
    LAGI_MATCH_CONTEXT_STORAGE(m12_modelIndex, m12);
    LAGI_MATCH_CONTEXT_STORAGE(m14_poseIndex, m14_receivedItemId);
    LAGI_MATCH_CONTEXT_STORAGE(m16_param9, m16_receivedItemQuantity);
    LAGI_MATCH_CONTEXT_STORAGE(m17_param10, m17);
    LAGI_MATCH_CONTEXT_STORAGE(m18_visibilityFlags, m18_diableFlags);
    LAGI_MATCH_CONTEXT_STORAGE(m19_drawFlags, m19);
    LAGI_MATCH_CONTEXT_STORAGE(m1A, m1A);
    LAGI_MATCH_CONTEXT_STORAGE(m1B, m1B);
    LAGI_MATCH_CONTEXT_STORAGE(m1C, m1C);
    LAGI_MATCH_CONTEXT_STORAGE(m20, m20);
#undef LAGI_MATCH_CONTEXT_STORAGE

    static_assert(offsetof(Model, m24_pad) == offsetof(Target, m24_worldspaceCoordinates));
    static_assert(offsetof(Model, m24_pad) + sizeof(decltype(Model::m24_pad)) == sizeof(Model));
    static_assert(offsetof(Target, m30_screenspaceCoordinates) +
                  sizeof(decltype(Target::m30_screenspaceCoordinates)) == sizeof(Target));
    return true;
}

} // namespace lagi::field_callback
