#include "lagi/guest_sh2.h"

namespace lagi::guest::sh2 {
namespace {
constexpr std::uint32_t sx(std::uint32_t v, unsigned bits) noexcept {
    const auto sign = std::uint32_t(1) << (bits-1);
    return (v ^ sign) - sign;
}
constexpr bool slt(std::uint32_t a, std::uint32_t b) noexcept {
    return (a ^ 0x80000000u) < (b ^ 0x80000000u);
}
constexpr bool is_branch(std::uint16_t op) noexcept {
    const auto high=op>>12;
    const auto high8=op>>8;
    const auto nm=op&0xf0ff;
    return high==0xa || high==0xb || high8==0x89 || high8==0x8b ||
        high8==0x8d || high8==0x8f || op==0x000b || op==0x002b ||
        nm==0x400b || nm==0x402b || nm==0x0003 || nm==0x0023 ||
        high8==0xc3;
}
constexpr bool pc_relative(std::uint16_t op) noexcept {
    return (op>>12)==9 || (op>>12)==0xd || (op>>8)==0xc7;
}
}

Result Cpu::step(Memory& memory) noexcept {
    Result out{};
    out.pc=state_.pc;
    out.delay_slot=delay_;
    if (finished_) { out.stop=Stop::returned; return out; }
    auto fault=[&](Access access, std::uint32_t address) {
        out.stop=Stop::access_fault; out.access=access; out.address=address;
        return out;
    };
    std::uint16_t op=0;
    const auto fetch=memory.fetch16(state_.pc,op);
    if (fetch!=Access::ok) return fault(fetch,state_.pc);
    out.opcode=op;
    if (delay_ && is_branch(op)) { out.stop=Stop::illegal_slot; return out; }
    // PC-relative data operations in branch slots require additional precise
    // pipeline rules. Fail closed until that case is independently validated.
    if (delay_ && pc_relative(op)) { out.stop=Stop::unsupported_slot; return out; }

    State next=state_;
    const auto pc=state_.pc;
    next.pc=pc+2u;
    auto& r=next.r;
    const unsigned n=(op>>8)&15, m=(op>>4)&15, low=op&15;
    const unsigned high=op>>12, hi8=op>>8, masked=op&0xf00f, unary=op&0xf0ff;
    const unsigned imm=op&255;
    bool branch=false, return_branch=false, call_branch=false;
    std::uint32_t destination=0;
    auto delayed=[&](std::uint32_t target, bool is_return=false) {
        branch=true; destination=target; return_branch=is_return;
    };
    auto load=[&](std::uint32_t addr, unsigned width, std::uint32_t& value) {
        const auto a=memory.read(addr,width,value);
        if(a!=Access::ok) { fault(a,addr); return false; }
        if(width!=4) value=sx(value,width*8);
        return true;
    };
    auto store=[&](std::uint32_t addr, unsigned width, std::uint32_t value) {
        const auto a=memory.write(addr,width,value);
        if(a!=Access::ok) { fault(a,addr); return false; }
        return true;
    };

    if (op==0x0009) {} // NOP
    else if (op==0x0008) next.t=false;
    else if (op==0x0018) next.t=true;
    else if (op==0x0028) next.mach=next.macl=0;
    else if (op==0x000b) delayed(next.pr,true);
    else if (unary==0x400b || unary==0x0003) {
        const auto dest=unary==0x400b ? r[n] : pc+4u+r[n];
        next.pr=pc+4u;
        call_branch=true;
        delayed(dest);
    } else if (unary==0x402b || unary==0x0023) {
        delayed(unary==0x402b ? r[n] : pc+4u+r[n]);
    } else if (high==0xa || high==0xb) {
        if(high==0xb) { next.pr=pc+4u; call_branch=true; }
        delayed(pc+4u+2u*sx(op&0xfffu,12));
    } else if (hi8==0x89 || hi8==0x8b || hi8==0x8d || hi8==0x8f) {
        const bool taken=(hi8==0x89 || hi8==0x8d) ? next.t : !next.t;
        const auto dest=pc+4u+2u*sx(imm,8);
        if(hi8==0x8d || hi8==0x8f) delayed(taken ? dest : pc+4u);
        else if(taken) next.pc=dest;
    } else if (high==0xe) r[n]=sx(imm,8);
    else if (high==7) r[n]+=sx(imm,8);
    else if (high==9 || high==0xd) {
        const auto addr=high==9 ? pc+4u+2u*imm : ((pc+4u)&~3u)+4u*imm;
        if(!load(addr,high==9 ? 2u : 4u,r[n])) return out;
    } else if (hi8==0xc7) r[0]=((pc+4u)&~3u)+4u*imm;
    else if (high==1) {
        if(!store(r[n]+4u*low,4,r[m])) return out;
    } else if (high==5) {
        if(!load(r[m]+4u*low,4,r[n])) return out;
    } else if (hi8==0x80 || hi8==0x81) {
        const unsigned width=1u<<(hi8-0x80);
        if(!store(r[m]+width*low,width,r[0])) return out;
    } else if (hi8==0x84 || hi8==0x85) {
        const unsigned width=1u<<(hi8-0x84);
        if(!load(r[m]+width*low,width,r[0])) return out;
    } else if (high==2 && (low<=2 || (low>=4 && low<=6))) {
        const bool predec=low>=4;
        const unsigned width=1u<<(low&3);
        const auto value=r[m]; // capture source before pre-decrement (n==m)
        const auto addr=r[n]-(predec ? width : 0);
        if(!store(addr,width,value)) return out;
        if(predec) r[n]=addr;
    } else if (high==6 && (low<=2 || (low>=4 && low<=6))) {
        const bool postinc=low>=4;
        const unsigned width=1u<<(low&3);
        const auto addr=r[m];
        if(!load(addr,width,r[n])) return out;
        if(postinc && n!=m) r[m]=addr+width;
    } else if (high==0 && low>=4 && low<=6) {
        if(!store(r[0]+r[n],1u<<(low-4),r[m])) return out;
    } else if (high==0 && low>=0xc && low<=0xe) {
        if(!load(r[0]+r[m],1u<<(low-0xc),r[n])) return out;
    } else if (masked==0x6003) r[n]=r[m];
    else if (masked==0x300c) r[n]+=r[m];
    else if (masked==0x3008) r[n]-=r[m];
    else if (masked==0x300e) {
        const auto sum=std::uint64_t(r[n])+r[m]+unsigned(next.t);
        r[n]=std::uint32_t(sum); next.t=(sum>>32)!=0;
    } else if (masked==0x300a) {
        const auto sub=std::uint64_t(r[m])+unsigned(next.t);
        next.t=std::uint64_t(r[n])<sub; r[n]-=std::uint32_t(sub);
    } else if (masked==0x2009) r[n]&=r[m];
    else if (masked==0x200a) r[n]^=r[m];
    else if (masked==0x200b) r[n]|=r[m];
    else if (masked==0x2008) next.t=(r[n]&r[m])==0;
    else if (masked==0x6007) r[n]=~r[m];
    else if (masked==0x600b) r[n]=0u-r[m];
    else if (masked==0x600c) r[n]=r[m]&255u;
    else if (masked==0x600d) r[n]=r[m]&65535u;
    else if (masked==0x600e) r[n]=sx(r[m]&255u,8);
    else if (masked==0x600f) r[n]=sx(r[m]&65535u,16);
    else if (masked==0x3000) next.t=r[n]==r[m];
    else if (masked==0x3002) next.t=r[n]>=r[m];
    else if (masked==0x3003) next.t=!slt(r[n],r[m]);
    else if (masked==0x3006) next.t=r[n]>r[m];
    else if (masked==0x3007) next.t=slt(r[m],r[n]);
    else if (hi8==0x88) next.t=r[0]==sx(imm,8);
    else if (unary==0x4010) { --r[n]; next.t=r[n]==0; }
    else if (unary==0x4011) next.t=!slt(r[n],0);
    else if (unary==0x4015) next.t=slt(0,r[n]);
    else if (hi8==0xc8) next.t=(r[0]&imm)==0;
    else if (hi8==0xc9) r[0]&=imm;
    else if (hi8==0xca) r[0]^=imm;
    else if (hi8==0xcb) r[0]|=imm;
    else if (unary==0x0029) r[n]=unsigned(next.t);
    else if (unary==0x4000 || unary==0x4020) { next.t=(r[n]>>31)!=0; r[n]<<=1; }
    else if (unary==0x4001) { next.t=(r[n]&1)!=0; r[n]>>=1; }
    else if (unary==0x4021) { next.t=(r[n]&1)!=0; r[n]=(r[n]>>1)|(r[n]&0x80000000u); }
    else if (unary==0x4008) r[n]<<=2;
    else if (unary==0x4009) r[n]>>=2;
    else if (unary==0x4018) r[n]<<=8;
    else if (unary==0x4019) r[n]>>=8;
    else if (unary==0x4028) r[n]<<=16;
    else if (unary==0x4029) r[n]>>=16;
    else if (masked==0x0007) next.macl=r[n]*r[m];
    else if (masked==0x200e) next.macl=(r[n]&65535u)*(r[m]&65535u);
    else if (masked==0x200f) next.macl=sx(r[n]&65535u,16)*sx(r[m]&65535u,16);
    else if (unary==0x000a) r[n]=next.mach;
    else if (unary==0x001a) r[n]=next.macl;
    else if (unary==0x002a) r[n]=next.pr;
    else if (unary==0x400a) next.mach=r[n];
    else if (unary==0x401a) next.macl=r[n];
    else if (unary==0x402a) next.pr=r[n];
    else if (unary==0x4022 || unary==0x4002 || unary==0x4012) {
        const auto addr=r[n]-4u;
        const auto val=unary==0x4022 ? next.pr : unary==0x4002 ? next.mach : next.macl;
        if(!store(addr,4,val)) return out;
        r[n]=addr;
    } else if (unary==0x4026 || unary==0x4006 || unary==0x4016) {
        auto& val=unary==0x4026 ? next.pr : unary==0x4006 ? next.mach : next.macl;
        if(!load(r[n],4,val)) return out;
        r[n]+=4u;
    } else {
        out.stop=Stop::unsupported_instruction;
        return out;
    }

    arrived_call_=false;
    if(delay_) {
        next.pc=target_;
        arrived_call_=pending_call_;
        pending_call_=false;
        const bool finished=returns_ && target_==return_sentinel;
        delay_=returns_=false;
        if(finished) { finished_=true; out.stop=Stop::returned; }
    } else if(branch) {
        delay_=true;
        returns_=return_branch;
        target_=destination;
        pending_call_=call_branch;
        if(call_branch) link_=pc+4u;
    }
    state_=next;
    out.instructions=1;
    return out;
}

bool Cpu::resume_scalar_service(std::uint32_t address,std::uint32_t link,
                                std::uint32_t value) noexcept {
    if(finished_ || delay_ || !arrived_call_ || state_.pc!=address ||
       state_.pr!=link || link_!=link || (link&1u))
        return false;
    state_.r[0]=value;
    state_.pc=link;
    arrived_call_=false;
    return true;
}

Result Cpu::run(Memory& memory, std::uint32_t budget) noexcept {
    std::uint32_t retired=0;
    while(retired<budget) {
        auto result=step(memory);
        retired+=result.instructions;
        if(result.stop!=Stop::advanced) {
            result.instructions=retired;
            return result;
        }
    }
    Result result{};
    result.stop=finished_ ? Stop::returned : Stop::budget_exhausted;
    result.pc=state_.pc;
    result.instructions=retired;
    result.delay_slot=delay_;
    return result;
}
}
