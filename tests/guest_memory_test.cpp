#include "lagi/guest_memory.h"
#include <array>
#include <cassert>
#include <utility>
using namespace lagi::guest;

int main() {
    Memory m;
    std::array<std::uint8_t,8> code{0x12,0x34,0x56,0x78,0x9a,0xbc,0xde,0xf0};
    assert(m.map(0x1000,code.size(),Permission::read_execute,code.data()));
    assert(m.map(0x1008,8,Permission::read_write));
    assert(!m.map(0x1004,8,Permission::read_only));
    assert(!m.map(0x1000,0,Permission::read_only));
    assert(!m.map(0xfffffffcu,8,Permission::read_write));
    assert(!m.map(0x8000,Memory::max_bytes,Permission::read_write));
    assert(m.mapped_bytes()==16 && m.region_count()==2);
    assert(m.writable_span(0x1008,8));
    assert(!m.writable_span(0x1000,4));
    assert(!m.writable_span(0x1008,9));
    Memory moved=std::move(m);
    assert(m.mapped_bytes()==0 && m.region_count()==0);
    m=std::move(moved);
    assert(moved.mapped_bytes()==0 && moved.region_count()==0);
    assert(m.mapped_bytes()==16 && m.region_count()==2);
    code[0]=0;
    std::uint16_t op=0;
    assert(m.fetch16(0x1000,op)==Access::ok && op==0x1234);
    assert(m.fetch16(0x1001,op)==Access::unaligned);
    assert(m.fetch16(0x1008,op)==Access::denied);
    assert(m.fetch16(0x2000,op)==Access::unmapped);
    std::uint32_t value=0;
    assert(m.read(0x1000,4,value)==Access::ok && value==0x12345678);
    assert(m.read(0x1002,2,value)==Access::ok && value==0x5678);
    assert(m.read(0x1007,1,value)==Access::ok && value==0xf0);
    assert(m.read(0x1001,4,value)==Access::unaligned && value==0xf0);
    assert(m.read(0x1000,3,value)==Access::invalid_width);
    assert(m.write(0x1000,4,0)==Access::denied);
    assert(m.write(0x1008,4,0xa1b2c3d4)==Access::ok);
    assert(m.write(0x1009,2,0xffff)==Access::unaligned);
    assert(m.read(0x1008,4,value)==Access::ok && value==0xa1b2c3d4);
    assert(m.read(0x1009,1,value)==Access::ok && value==0xb2);
    std::array<std::uint8_t,4> copy{0xff,0xff,0xff,0xff};
    assert(m.read_bytes(0x1006,copy.data(),4)==Access::unmapped && copy[0]==0xff);
    assert(m.read_bytes(0x1008,copy.data(),4)==Access::ok && copy[3]==0xd4);
    Memory isolated=m;
    assert(isolated.write(0x1008,4,0)==Access::ok);
    assert(m.read(0x1008,4,value)==Access::ok && value==0xa1b2c3d4);
    assert(m.map(0xfffffffcu,4,Permission::read_write));
    assert(m.write(0xfffffffcu,4,0x12345678)==Access::ok);
    assert(m.read(0xffffffffu,1,value)==Access::ok && value==0x78);
    assert(m.read_bytes(0xfffffffeu,copy.data(),4)==Access::unmapped);
    for (std::size_t i=m.region_count();i<Memory::max_regions;++i)
        assert(m.map(static_cast<std::uint32_t>(0x2000+i*16),4,Permission::read_only));
    assert(!m.map(0x4000,4,Permission::read_only));
}
