#include "lagi/guest_sh2.h"
#include <cassert>
#include <initializer_list>
#include <vector>

using namespace lagi::guest;
using namespace lagi::guest::sh2;
constexpr std::uint32_t base=0x1000, stack=0x2000;
Memory fixture(std::initializer_list<std::uint16_t> code) {
    std::vector<std::uint8_t> bytes;
    for(auto word:code) {
        bytes.push_back(static_cast<std::uint8_t>(word>>8));
        bytes.push_back(static_cast<std::uint8_t>(word));
    }
    Memory mem;
    assert(mem.map(base,bytes.size(),Permission::read_execute,bytes.data()));
    assert(mem.map(stack,256,Permission::read_write));
    return mem;
}
State initial() {
    State s;
    s.pc=base; s.r[15]=stack+256;
    return s;
}
int main() {
    {
        // Nested call: save PR, BSR with argument in slot, restore PR, RTS.
        auto mem=fixture({0x4f22,0xb005,0xe405,0x4f26,0x000b,0x7001,
                          0x0009,0x0009,0x6043,0x000b,0x7002});
        Cpu cpu(initial());
        auto result=cpu.run(mem,32);
        assert(result.stop==Stop::returned && result.instructions==9);
        assert(cpu.state().r[0]==8 && cpu.state().r[15]==stack+256);
        assert(cpu.state().pc==return_sentinel && !cpu.pending_slot());
        auto after=cpu.run(mem,10);
        assert(after.stop==Stop::returned && after.instructions==0);
    }
    {
        // The register used by JMP is latched before the delay slot.
        auto mem=fixture({0x422b,0xe200,0x0000,0x0000,0x000b,0xe007});
        auto s=initial(); s.r[2]=base+8;
        Cpu cpu(s);
        auto result=cpu.run(mem,10);
        assert(result.stop==Stop::returned && cpu.state().r[2]==0 &&
               cpu.state().r[0]==7);
    }
    {
        auto mem=fixture({0x9107,0xd003,0x000b,0x0009,0,0,0,0,0x1234,0xff80});
        Cpu cpu(initial());
        auto result=cpu.run(mem,4);
        assert(result.stop==Stop::returned && cpu.state().r[0]==0x1234ff80u &&
               cpu.state().r[1]==0xffffff80u);
    }
    {
        // Width/sign extension, pre-decrement alias and post-increment alias.
        auto mem=fixture({0x2336,0x6336,0x6040,0x6141,0x6256,0x000b,0x0009});
        assert(mem.write(stack,4,0x80ff0180)==Access::ok);
        auto s=initial(); s.r[3]=stack+16; s.r[4]=stack; s.r[5]=stack;
        Cpu cpu(s); assert(cpu.run(mem,20).stop==Stop::returned);
        assert(cpu.state().r[3]==stack+16 && cpu.state().r[0]==0xffffff80u &&
               cpu.state().r[1]==0xffff80ffu && cpu.state().r[2]==0x80ff0180u &&
               cpu.state().r[5]==stack+4);
    }
    {
        // Carry and borrow are independent of host signed arithmetic.
        auto mem=fixture({0xe0ff,0xe101,0x0018,0x301e,0x301a,0x0229,0x000b,0x0009});
        Cpu cpu(initial());
        assert(cpu.run(mem,10).stop==Stop::returned);
        assert(cpu.state().r[0]==0xffffffffu && cpu.state().r[2]==1);
    }
    {
        // Signed compare, delayed conditional branch, T changed by slot.
        auto mem=fixture({0xe0ff,0xe101,0x3107,0x8d01,0x0008,0xe003,0x000b,0x0009});
        Cpu cpu(initial());
        assert(cpu.run(mem,12).stop==Stop::returned);
        assert(cpu.state().r[0]==0xffffffffu && !cpu.state().t);
    }
    {
        // Untaken conditional path executes the following instruction.
        auto mem=fixture({0x0008,0x8d01,0xe002,0xe103,0x000b,0x0009});
        Cpu cpu(initial());
        assert(cpu.run(mem,12).stop==Stop::returned);
        assert(cpu.state().r[0]==2 && cpu.state().r[1]==3);
    }
    {
        auto mem=fixture({0xaffe,0x0009}); // BRA back to itself
        Cpu cpu(initial());
        auto result=cpu.run(mem,5);
        assert(result.stop==Stop::budget_exhausted && result.instructions==5 &&
               cpu.pending_slot() && cpu.state().pc==base+2);
        result=cpu.run(mem,1);
        assert(result.stop==Stop::budget_exhausted && !cpu.pending_slot() &&
               cpu.state().pc==base);
    }
    {
        auto mem=fixture({0x000b,0xaffe});
        Cpu cpu(initial());
        auto result=cpu.run(mem,5);
        assert(result.stop==Stop::illegal_slot && result.pc==base+2 &&
               result.delay_slot && result.instructions==1);
    }
    {
        auto mem=fixture({0x000b,0xd000});
        Cpu cpu(initial());
        auto result=cpu.run(mem,5);
        assert(result.stop==Stop::unsupported_slot && result.delay_slot);
    }
    {
        auto mem=fixture({0x4f22,0xffff});
        Cpu cpu(initial());
        auto result=cpu.run(mem,10);
        assert(result.stop==Stop::unsupported_instruction &&
               result.opcode==0xffff && result.instructions==1);
        assert(cpu.state().pc==base+2 && cpu.state().r[15]==stack+252);
    }
    {
        auto mem=fixture({0x2336,0x0009});
        auto s=initial(); s.r[3]=base+4;
        Cpu cpu(s);
        auto result=cpu.run(mem,10);
        assert(result.stop==Stop::access_fault && result.access==Access::denied &&
               result.address==base && result.instructions==0);
        assert(cpu.state().r[3]==base+4 && cpu.state().pc==base);
    }
    {
        auto mem=fixture({0x422b,0x0009});
        auto s=initial(); s.r[2]=return_sentinel;
        Cpu cpu(s);
        auto result=cpu.run(mem,10);
        assert(result.stop==Stop::access_fault && result.access==Access::unaligned);
    }
    {
        auto mem=fixture({0x0009});
        auto s=initial(); s.pc=stack;
        Cpu cpu(s);
        auto result=cpu.run(mem,10);
        assert(result.stop==Stop::access_fault && result.access==Access::denied);
    }
}

