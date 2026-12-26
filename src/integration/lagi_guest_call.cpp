#include "lagi/guest_call.h"

namespace lagi::guest {
namespace {
sh2::State make_state(const CallSpec& spec) noexcept {
    sh2::State s;
    s.pc=spec.entry;
    s.r[15]=spec.stack_top;
    for(unsigned i=0;i<4;++i) s.r[4+i]=spec.args[i];
    return s;
}
bool valid_spec(const Memory& memory,const CallSpec& s) noexcept {
    std::uint16_t op=0;
    if(!s.image.id || !s.image.generation || !s.call_id ||
       !s.budget || s.budget>CallSession::max_budget ||
       s.service_count>CallSpec::max_services ||
       memory.fetch16(s.entry,op)!=Access::ok ||
       s.stack_bottom>=s.stack_top || (s.stack_bottom&3u) || (s.stack_top&3u) ||
       !memory.writable_span(s.stack_bottom,s.stack_top-s.stack_bottom))
        return false;
    if(s.output_size) {
        if(!memory.writable_span(s.output_address,s.output_size)) return false;
        const auto end=std::uint64_t(s.output_address)+s.output_size;
        if(s.output_address<s.stack_top && s.stack_bottom<end) return false;
    }
    for(std::size_t i=0;i<s.service_count;++i) {
        const auto& p=s.services[i];
        if(!p.id || !p.address || (p.address&1u) || p.address==s.entry)
            return false;
        for(std::size_t j=0;j<i;++j)
            if(p.id==s.services[j].id || p.address==s.services[j].address) return false;
    }
    return true;
}
}

CallSession::CallSession(const Memory& snapshot,const CallSpec& spec)
    : memory_(snapshot),spec_(spec),cpu_(make_state(spec)) {
    if(valid_spec(memory_,spec_)) {
        remaining_=spec_.budget;
        status_=CallStatus::ready;
    }
}
bool CallSession::stack_valid() const noexcept {
    const auto sp=cpu_.state().r[15];
    return !(sp&3u) && sp>=spec_.stack_bottom && sp<=spec_.stack_top;
}
bool CallSession::return_valid() const noexcept {
    const auto& s=cpu_.state();
    if(s.pc!=sh2::return_sentinel || s.pr!=sh2::return_sentinel ||
       s.r[15]!=spec_.stack_top || cpu_.pending_slot()) return false;
    // This restricted scalar contract initializes callee-saved registers to
    // zero and requires that they be restored. No arbitrary host state.
    for(unsigned i=8;i<=14;++i) if(s.r[i]!=0) return false;
    return true;
}
CallStatus CallSession::run() noexcept {
    if(status_!=CallStatus::ready) return status_;
    while(remaining_) {
        if(!stack_valid()) return status_=CallStatus::abi_violation;
        for(std::size_t i=0;i<spec_.service_count;++i) {
            const auto& p=spec_.services[i];
            if(cpu_.state().pc!=p.address) continue;
            std::uint16_t continuation=0;
            const auto link=cpu_.call_link();
            if(!cpu_.arrived_by_call() || cpu_.pending_slot() ||
               cpu_.state().pr!=link ||
               memory_.fetch16(link,continuation)!=Access::ok ||
               requests_>=max_service_requests)
                return status_=CallStatus::abi_violation;
            request_={spec_.image,spec_.call_id,++requests_,p.id,p.address,link,{}};
            for(unsigned r=0;r<4;++r) request_.args[r]=cpu_.state().r[4+r];
            return status_=CallStatus::awaiting_service;
        }
        last_=cpu_.step(memory_);
        remaining_-=last_.instructions;
        retired_+=last_.instructions;
        if(!stack_valid()) return status_=CallStatus::abi_violation;
        if(last_.stop==sh2::Stop::returned)
            return status_=return_valid() ? CallStatus::completed : CallStatus::abi_violation;
        if(last_.stop!=sh2::Stop::advanced) return status_=CallStatus::cpu_fault;
    }
    return status_=CallStatus::budget_exhausted;
}
bool CallSession::request(ServiceRequest& out) const noexcept {
    if(status_!=CallStatus::awaiting_service) return false;
    out=request_;
    return true;
}
bool CallSession::reply(const ServiceRequest& request,std::uint32_t value) noexcept {
    if(status_!=CallStatus::awaiting_service || !(request==request_) || !remaining_)
        return false;
    if(!cpu_.resume_scalar_service(request_.address,request_.link,value)) {
        status_=CallStatus::abi_violation;
        return false;
    }
    --remaining_; // charge service completion against cumulative work budget
    status_=CallStatus::ready;
    return true;
}
bool CallSession::reject(const ServiceRequest& request) noexcept {
    if(status_!=CallStatus::awaiting_service || !(request==request_)) return false;
    status_=CallStatus::service_denied; return true;
}
bool CallSession::result(std::uint32_t& value) const noexcept {
    if(status_!=CallStatus::completed) return false;
    value=cpu_.state().r[0];
    return true;
}
bool CallSession::completed_guest_span(std::uint32_t address,std::size_t size,bool writable) const noexcept {
    return status_==CallStatus::completed && (writable ? memory_.writable_span(address,size) : memory_.readable_span(address,size));
}
bool CallSession::read_output(std::uint32_t offset,std::uint8_t* data,std::size_t size) const noexcept {
    if(status_!=CallStatus::completed || !size || offset>spec_.output_size ||
       size>spec_.output_size-offset) return false;
    return memory_.read_bytes(spec_.output_address+offset,data,size)==Access::ok;
}
}
