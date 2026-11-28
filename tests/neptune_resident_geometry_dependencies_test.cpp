#include "neptune/resident_geometry_dependencies.h"
#include <cassert>

static void midpoint(float a,float b,float c,float d,float* out) {
    out[0]=a; out[2]=b; out[8]=c; out[6]=d;
    out[1]=(a+b)*0.5f; out[3]=(a+d)*0.5f;
    out[5]=(b+c)*0.5f; out[7]=(d+c)*0.5f;
    out[4]=(out[1]+out[7])*0.5f;
}
int main() {
    neptune::ResidentQuadDependency d{};
    d.width=2; d.height=2;
    d.xyz={0,0,0,2,0,0,2,2,0,0,2,0};
    neptune::ResidentGeometryDependencies deps{d};
    neptune::SubdivisionGeometryVertex verts[9]{};
    for(unsigned i=0;i<9;++i)
        verts[i]={float(i%3),float(i/3),0.f,0.25f+0.25f*(i%3),0.25f+0.25f*(i/3)};
    assert(neptune::verifyResidentDependencies(deps,verts,sizeof(verts),midpoint));
    auto changed=deps;
    changed[0].flip=1;
    assert(!(changed==deps));
    assert(!neptune::verifyResidentDependencies(changed,verts,sizeof(verts),midpoint));
    changed=deps; changed[0].xyz[0]=-0.f;
    assert(!(changed==deps));
    verts[4].x=3;
    assert(!neptune::verifyResidentDependencies(deps,verts,sizeof(verts),midpoint));
    assert(!neptune::verifyResidentDependencies(deps,verts,sizeof(verts)-1,midpoint));
    neptune::restoreSubdivisionXYZ(verts,d.xyz,midpoint);
    assert(neptune::verifyResidentDependencies(deps,verts,sizeof(verts),midpoint));
    auto translated=d;
    for(unsigned i=0;i<4;++i)translated.xyz[i*3]+=7.f;
    neptune::restoreSubdivisionXYZ(verts,translated.xyz,midpoint);
    assert(verts[0].x==7.f && verts[8].x==9.f);
    assert(verts[0].u==0.25f && verts[8].u==0.75f);
    assert(neptune::verifyResidentDependencies({translated},verts,sizeof(verts),midpoint));
}
