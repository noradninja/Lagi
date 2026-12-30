#include "lagi/native_model_callback.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>
#include <type_traits>

namespace {
// Independent generic fixture. Multiple inheritance intentionally exercises
// a base-subobject pointer different from the concrete owner pointer.
struct Prefix { virtual ~Prefix() = default; int pad = 42; };
struct Base { virtual ~Base() = default; int calls = 0; };
struct Owner : Prefix, Base { int value = 0; };
struct Model { int value = 0; };
struct Target { int unused = 0; };
void base_and_context(Base* owner, Model* model) {
    ++owner->calls;
    model->value += 3;
}
void owner_only(Owner* owner) {
    ++owner->calls;
    owner->value += 7;
}
void owner_and_context(Owner* owner, Model* model) {
    ++owner->calls;
    owner->value += model->value;
}
std::vector<std::string> trace;
void observe(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    trace.emplace_back(buffer);
}
struct FixtureSite { static constexpr const char* name = "fixture"; };
}

int main() {
    using namespace lagi::field_callback;
#if defined(LAGI_TEST_WRONG_NATIVE_HANDLER)
    // The handler's Owner is incompatible with the requested Base signature.
    using Invalid = NativeModelThunk<Base,Target,Base,Model,&owner_only>;
    (void)Invalid::callback();
#elif defined(LAGI_TEST_NULL_NATIVE_HANDLER)
    using Invalid = NativeModelThunk<Base,Target,Owner,Model,
        static_cast<void(*)(Owner*)>(nullptr)>;
    (void)Invalid::callback();
#endif
    using Both = NativeModelThunk<Base,Target,Base,Model,&base_and_context>;
    using One = NativeModelThunk<Base,Target,Owner,Model,&owner_only>;
    using Derived = NativeModelThunk<Base,Target,Owner,Model,&owner_and_context>;
    static_assert(std::is_same_v<decltype(Both::callback()),void(*)(Base*,Target*)>);
    static_assert(Both::two_arguments && !Both::one_argument);
    static_assert(One::one_argument && !One::two_arguments);
    static_assert(Derived::two_arguments);
    Owner owner;
    Model model;
    auto* base=static_cast<Base*>(&owner);
    assert(static_cast<void*>(base) != static_cast<void*>(&owner));
    auto* published=reinterpret_cast<Target*>(&model);
    Both::callback()(base,published);
    assert(owner.calls==1 && model.value==3 && owner.value==0);
    One::callback()(base,published);
    assert(owner.calls==2 && model.value==3 && owner.value==7);
    Derived::callback()(base,published);
    assert(owner.calls==3 && model.value==3 && owner.value==10);
    using Observer = BoundedNativeModelTrace<FixtureSite, &observe, 2>;
    using Traced = NativeModelThunk<Base,Target,Owner,Model,&owner_and_context,Observer>;
    for (int i=0; i<3; ++i) Traced::callback()(base,published);
    assert(owner.calls==6 && owner.value==19 && model.value==3);
    assert(trace.size()==4 && Observer::recorded==2);
    assert(trace[0].find("site=fixture serial=1 stage=begin")!=std::string::npos);
    assert(trace[1].find("site=fixture serial=1 stage=return")!=std::string::npos);
    assert(trace[2].find("site=fixture serial=2 stage=begin")!=std::string::npos);
    assert(trace[3].find("site=fixture serial=2 stage=return")!=std::string::npos);

}
