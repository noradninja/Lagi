#include "lagi/e022_borrowed_dragon.h"
#include <cassert>
#include <iostream>
int main(){
    using B=lagi::E022BorrowedDragon;
    int scene{},stream{},child{},model{},foreign{};
    const B::Identity id{&scene,&stream,&child,&model}, wrong{&scene,&stream,&foreign,&model};
    B b;
    assert(!b.bind(id,&foreign,32,32,true,true,true));
    assert(!b.bind(id,&model,0,32,true,true,true));
    assert(!b.bind(id,&model,33,33,true,true,true));
    assert(!b.bind(id,&model,32,31,true,true,true));
    assert(!b.bind(id,&model,32,32,false,true,true));
    assert(!b.bind(id,&model,32,32,true,false,true));
    assert(!b.bind(id,&model,32,32,true,true,false));
    assert(!b.canDecode(id,32,32,384));
    assert(b.bind(id,&model,32,32,true,true,true));
    assert(!b.bind(id,&model,32,32,true,true,true));
    assert(b.canDecode(id,32,32,384));
    assert(!b.canDecode(wrong,32,32,384));
    assert(!b.canDecode(id,32,32,372));
    assert(!b.canDecode(id,32,31,384));
    assert(!b.finishRequested(id,true));
    assert(!b.detached(id,false,true,true));
    assert(!b.detached(id,true,false,true));
    assert(!b.detached(id,true,true,false));
    assert(!b.detached(wrong,true,true,true));
    assert(b.detached(id,true,true,true));
    assert(!b.canDecode(id,32,32,384));
    assert(!b.retire(id,true,true,&model));
    assert(!b.finishRequested(id,false));
    assert(b.finishRequested(id,true));
    assert(!b.retire(id,false,true,&model));
    assert(!b.retire(id,true,false,&model));
    assert(!b.retire(id,true,true,&foreign));
    assert(b.retire(id,true,true,&model));
    assert(b.phase()==B::Phase::retired);
    assert(!b.retire(id,true,true,&model));
    assert(!b.bind(id,&model,32,32,true,true,true));
    B failed;
    assert(failed.bind(id,&model,32,32,true,true,true));
    assert(!failed.fail(wrong));
    assert(failed.fail(id));
    assert(!failed.canDecode(id,32,32,384));
    assert(!failed.detached(id,true,true,true));
    assert(failed.phase()==B::Phase::failed);
    std::cout<<"E022 borrowed dragon lifetime contract: PASS\n";
}
