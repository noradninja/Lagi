#include "lagi/guest_selftest.h"
#include "lagi/guest_record.h"
#include <initializer_list>
#include <vector>

namespace lagi::guest {
namespace {
constexpr std::uint32_t code=0x1000, stack=0x2000, record=0x3000, endpoint=0x4000;
bool fixture(Memory& m,std::initializer_list<std::uint16_t> program) {
    std::vector<std::uint8_t> bytes;
    for(auto word:program) {
        bytes.push_back(static_cast<std::uint8_t>(word>>8));
        bytes.push_back(static_cast<std::uint8_t>(word));
    }
    return m.map(code,bytes.size(),Permission::read_execute,bytes.data()) &&
           m.map(stack,256,Permission::read_write) &&
           m.map(record,32,Permission::read_write);
}
CallSpec spec() {
    CallSpec s;
    s.image={1,1};s.call_id=1;s.entry=code;
    s.stack_bottom=stack;s.stack_top=stack+256;
    s.output_address=record;s.output_size=4;
    s.args[1]=record;s.budget=40;
    return s;
}
}

SelfTestReport selftest() {
    SelfTestReport report;
    {
        Memory mem;
        if(fixture(mem,{0x000b,0x0009}) &&
           mem.write(record,4,0x12345678)==Access::ok) {
            std::uint32_t value=0;
            std::uint16_t op=0;
            if(mem.read(record+2,2,value)==Access::ok && value==0x5678 &&
               mem.write(code,2,0)==Access::denied &&
               mem.fetch16(record,op)==Access::denied &&
               mem.read(record+1,2,value)==Access::unaligned)
                report.passed|=1u;
        }
    }
    {
        Memory mem;
        if(fixture(mem,{0x4f22,0xd205,0x420b,0xe407,0x4f26,0x2502,0x000b,0x7001,
                       0,0,0,0,0,0x4000})) {
            auto s=spec();
            s.services[0]={endpoint,1};s.service_count=1;
            CallSession call(mem,s);
            ServiceRequest request{};
            if(call.run()==CallStatus::awaiting_service && call.request(request) &&
               request.args[0]==7 && request.link==code+8) {
                auto invalid=request;invalid.image.generation++;
                std::uint32_t before=0,value=0;
                if(!call.reply(invalid,41) && call.reply(request,41) &&
                   !call.reply(request,41) && call.run()==CallStatus::completed &&
                   call.result(value) && value==42 &&
                   mem.read(record,4,before)==Access::ok && before==0) {
                    report.passed|=2u;
                    report.service_instructions=call.retired();
                    RecordLayout layout;
                    layout.size=4;layout.field_count=1;
                    layout.fields[0]={0,FieldKind::longword,FieldDirection::output};
                    RecordValues out;
                    if(collect_record(call,0,layout,out) && out.present[0] &&
                       out.values[0]==41) report.passed|=4u;
                }
            }
        }
    }
    {
        Memory mem;
        if(fixture(mem,{0xe02a,0x2502,0xffff})) {
            CallSession call(mem,spec());
            std::uint32_t value=0;
            std::uint8_t bytes[4]{};
            if(call.run()==CallStatus::cpu_fault &&
               call.last_instruction().stop==sh2::Stop::unsupported_instruction &&
               !call.read_output(0,bytes,4) &&
               mem.read(record,4,value)==Access::ok && value==0)
                report.passed|=8u;
        }
    }
    {
        Memory mem;
        if(fixture(mem,{0xaffe,0x0009})) {
            auto s=spec();s.budget=16384;
            CallSession call(mem,s);
            if(call.run()==CallStatus::budget_exhausted &&
               call.retired()==16384 && !call.remaining()) {
                report.passed|=16u;
                report.loop_instructions=call.retired();
            }
        }
    }
    return report;
}
}
