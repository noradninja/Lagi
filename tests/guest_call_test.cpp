#include "lagi/guest_call.h"
#include <cassert>
#include <initializer_list>
#include <vector>

using namespace lagi::guest;
constexpr std::uint32_t code=0x1000, stack=0x2000, output=0x3000, endpoint=0x4000;
Memory fixture(std::initializer_list<std::uint16_t> words) {
    std::vector<std::uint8_t> bytes;
    for(auto w:words) {
        bytes.push_back(static_cast<std::uint8_t>(w>>8));
        bytes.push_back(static_cast<std::uint8_t>(w));
    }
    Memory m;
    assert(m.map(code,bytes.size(),Permission::read_execute,bytes.data()));
    assert(m.map(stack,256,Permission::read_write));
    assert(m.map(output,32,Permission::read_write));
    return m;
}
CallSpec spec() {
    CallSpec s;
    s.image={12,7}; s.call_id=99; s.entry=code;
    s.stack_bottom=stack; s.stack_top=stack+256;
    s.output_address=output; s.output_size=4;
    s.args={6,output,0,0}; s.budget=40;
    s.services[0]={endpoint,1}; s.service_count=1;
    return s;
}
Memory service_fixture() {
    // Save caller PR; load service address from literal; call and set R4 in
    // delay slot; restore PR; store returned R0 to R5; final RTS.
    return fixture({0x4f22,0xd205,0x420b,0xe407,0x4f26,0x2502,0x000b,0x7001,
                    0,0,0,0,0x0000,0x4000});
}
int main() {
    {
        auto mem=service_fixture();
        auto s=spec();
        CallSession session(mem,s);
        assert(session.run()==CallStatus::awaiting_service);
        assert(session.retired()==4 && session.remaining()==36);
        ServiceRequest request{};
        assert(session.request(request));
        assert(request.image==s.image && request.call_id==99 && request.sequence==1 &&
               request.service_id==1 && request.address==endpoint && request.link==code+8 &&
               request.args[0]==7 && request.args[1]==output);
        std::uint32_t value=999;
        std::uint8_t bytes[4]{};
        assert(!session.result(value) && value==999 && !session.read_output(0,bytes,4));
        auto forged=request; forged.image.generation++;
        assert(!session.reply(forged,41));
        forged=request; forged.call_id++;
        assert(!session.reply(forged,41));
        forged=request; forged.sequence++;
        assert(!session.reply(forged,41));
        forged=request; forged.args[0]++;
        assert(!session.reply(forged,41));

        auto second_spec=s; second_spec.call_id++;
        CallSession second(mem,second_spec);
        assert(second.run()==CallStatus::awaiting_service && !second.reply(request,41));
        assert(session.reply(request,41) && !session.reply(request,41));
        assert(session.run()==CallStatus::completed && session.retired()==8 &&
               session.service_count()==1 && session.remaining()==31);
        assert(session.result(value) && value==42);
        assert(session.read_output(0,bytes,4) && bytes[0]==0 && bytes[3]==41);
        assert(!session.read_output(1,bytes,4));
        assert(!session.read_output(0,bytes,0));
        assert(mem.read(output,4,value)==Access::ok && value==0);
        assert(session.run()==CallStatus::completed);
    }
    {
        auto mem=service_fixture();
        auto s=spec();
        CallSession session(mem,s);
        assert(session.run()==CallStatus::awaiting_service);
        ServiceRequest r{};
        assert(session.request(r) && session.reject(r));
        assert(session.run()==CallStatus::service_denied && !session.reply(r,7));
        std::uint32_t value=7;
        assert(!session.result(value));
    }
    {
        auto mem=service_fixture();
        auto s=spec();s.budget=4;
        CallSession session(mem,s);
        assert(session.run()==CallStatus::budget_exhausted);
        ServiceRequest r{};
        assert(!session.request(r) && session.remaining()==0);
        s.budget=5; s.call_id++;
        CallSession next(mem,s);
        assert(next.run()==CallStatus::awaiting_service && next.request(r));
        assert(next.reply(r,123) && next.remaining()==0);
        assert(next.run()==CallStatus::budget_exhausted);
    }
    {
        // Unauthorized jump, not a call, to an otherwise declared endpoint.
        auto mem=fixture({0xd201,0x422b,0x0009,0,0,0x4000});
        CallSession session(mem,spec());
        assert(session.run()==CallStatus::abi_violation);
    }
    {
        // Mutating PR in the call delay slot cannot authorize a service reply.
        auto mem=fixture({0xd201,0x420b,0x432a,0,0,0x4000});
        CallSession session(mem,spec());
        assert(session.run()==CallStatus::abi_violation);
    }
    {
        // Unapproved service target: ordinary fetch fault, never native call.
        auto mem=service_fixture();
        auto s=spec(); s.service_count=0;
        CallSession session(mem,s);
        assert(session.run()==CallStatus::cpu_fault);
        assert(session.last_instruction().access==Access::unmapped);
    }
    {
        // A guest write preceding a fault is confined to its private snapshot.
        auto mem=fixture({0xe02a,0x2502,0xffff});
        CallSession session(mem,spec());
        assert(session.run()==CallStatus::cpu_fault);
        std::uint8_t bytes[4]{};
        std::uint32_t value;
        assert(!session.read_output(0,bytes,4) && !session.result(value));
        assert(mem.read(output,4,value)==Access::ok && value==0);
    }
    {
        auto mem=fixture({0xe801,0x000b,0x0009});
        CallSession session(mem,spec());
        assert(session.run()==CallStatus::abi_violation);
    }
    {
        auto mem=fixture({0x7ffc,0x000b,0x0009});
        CallSession session(mem,spec());
        assert(session.run()==CallStatus::abi_violation);
    }
    {
        auto mem=service_fixture();
        auto s=spec();s.image.generation=0;
        assert(CallSession(mem,s).status()==CallStatus::invalid_spec);
        s=spec();s.entry=output;
        assert(CallSession(mem,s).status()==CallStatus::invalid_spec);
        s=spec();s.output_address=stack;
        assert(CallSession(mem,s).status()==CallStatus::invalid_spec);
        s=spec();s.service_count=2;s.services[1]=s.services[0];
        assert(CallSession(mem,s).status()==CallStatus::invalid_spec);
        s=spec();s.budget=CallSession::max_budget+1;
        assert(CallSession(mem,s).status()==CallStatus::invalid_spec);
    }
}
