#include "neptune/geometry_payload_revision.h"
#include <cassert>

int main() {
    neptune::GeometryPayloadRevisions<8> r;
    assert(!r.proof(0,2));
    r.wrote(0); r.wrote(1); r.wrote(2);
    const auto a=r.proof(0,2);
    assert(a && !(a==r.proof(1,2)));
    r.wrote(3);
    assert(a==r.proof(0,2));
    r.wrote(0); // Even if another slot formerly had the newest stamp.
    const auto b=r.proof(0,2);
    assert(b && !(a==b));
    r.invalidate();
    assert(!r.proof(0,2));
    r.wrote(0); r.wrote(1);
    assert(!(b==r.proof(0,2)));
    assert(!r.proof(7,2) && !r.proof(0,0));
    r.wrote(8);
    assert(!r.proof(0,2));
}
