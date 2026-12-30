#include "lagi/field_callback_boundary.h"
#include <cassert>
#include <cstdint>

static void callable() {}
static void add(int* value, int amount) { *value += amount; }
static void second(int* value, int amount) { *value -= amount; }

int main() {
    using namespace lagi::field_callback;
    // Generic owner-chain fixture: any missing stage must yield no list.
    struct List { int writes=0; } list;
    struct Subfield { List* m340_pLCS=nullptr; } sub;
    struct Field { Subfield* m8_pSubFieldData=nullptr; } field;
    assert(publication_list(static_cast<Field*>(nullptr))==nullptr);
    assert(publication_list(&field)==nullptr);
    field.m8_pSubFieldData=&sub;
    assert(publication_list(&field)==nullptr);
    sub.m340_pLCS=&list;
    assert(publication_list(&field)==&list);
    assert(list.writes==0);
    sub.m340_pLCS=nullptr;
    assert(publication_list(&field)==nullptr);
    static_assert(!unresolved_guest_address(0));
    static_assert(!unresolved_guest_address(0x05ffffff));
    static_assert(unresolved_guest_address(0x06000000));
    static_assert(unresolved_guest_address(0x06055b74));
    static_assert(unresolved_guest_address(0x060fffff));
    static_assert(!unresolved_guest_address(0x06100000));
    static_assert(!unresolved_guest_address(0x81000001));
    assert(!unresolved_guest_callback(&callable));
    assert(unresolved_guest_callback(reinterpret_cast<void*>(std::uintptr_t(0x06055b74))));

    using Fn = void(*)(int*, int);
    auto raw = reinterpret_cast<Fn>(std::uintptr_t(0x06012340));
    auto other = reinterpret_cast<Fn>(std::uintptr_t(0x06012342));
    int imageA{}, imageB{}, value=0;
    GuestIdentity guestA{&imageA,0x06012340}, guestB{&imageB,0x06012340};
    NativeBinding<Fn> bindingA{guestA,&add};
    NativeBinding<Fn> bindingB{guestB,&second};
    auto rejected = [raw](Registration<Fn> r) {
        assert(r.result == BindingResult::unavailable);
        assert(r.callback == raw);
    };
    rejected(prepare_registration(raw));
    rejected(prepare_registration(raw,guestA,bindingB));
    rejected(prepare_registration(raw,guestB,bindingA));
    rejected(prepare_registration(raw,GuestIdentity{},bindingA));
    rejected(prepare_registration(raw,{&imageA,0x06012342},bindingA));
    rejected(prepare_registration(raw,guestA,{guestA,nullptr}));
    rejected(prepare_registration(raw,guestA,{guestA,other}));

    auto a=prepare_registration(raw,guestA,bindingA);
    assert(a.result == BindingResult::bound && a.callback==&add);
    a.callback(&value,5);
    auto b=prepare_registration(raw,guestB,bindingB);
    assert(b.result == BindingResult::bound && b.callback==&second);
    b.callback(&value,2);
    assert(value==3);
    auto absent=prepare_registration(Fn{},guestA,bindingA);
    assert(absent.result==BindingResult::unchanged && !absent.callback);
    auto native=prepare_registration(&second,guestA,bindingA);
    assert(native.result==BindingResult::unchanged && native.callback==&second);
    auto model=prepare_registration(reinterpret_cast<void*>(std::uintptr_t(0x06012340)));
    assert(model.result==BindingResult::unavailable);
    assert(reinterpret_cast<std::uintptr_t>(model.callback)==0x06012340);
    assert(classify(Fn{})==CallbackKind::none);
    assert(classify(&add)==CallbackKind::native_candidate);
    assert(classify(raw)==CallbackKind::unresolved_guest);
}
