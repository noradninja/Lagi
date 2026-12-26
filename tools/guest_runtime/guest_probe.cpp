#include "lagi/guest_call.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace lagi::guest;

static std::uint32_t parse(const char* text) {
    std::size_t used=0;
    const std::string s(text);
    const auto value=std::stoull(s,&used,0);
    if(s.empty() || s.front()=='-' || used!=s.size() ||
       value>std::numeric_limits<std::uint32_t>::max())
        throw std::invalid_argument("invalid 32-bit value");
    return static_cast<std::uint32_t>(value);
}
static const char* name(CallStatus s) {
    switch(s) {
    case CallStatus::ready:return "ready";
    case CallStatus::awaiting_service:return "awaiting-service";
    case CallStatus::completed:return "completed";
    case CallStatus::invalid_spec:return "invalid-spec";
    case CallStatus::cpu_fault:return "cpu-fault";
    case CallStatus::budget_exhausted:return "budget-exhausted";
    case CallStatus::abi_violation:return "abi-violation";
    case CallStatus::service_denied:return "service-denied";
    }
    return "unknown";
}
static const char* name(sh2::Stop s) {
    switch(s) {
    case sh2::Stop::advanced:return "advanced";
    case sh2::Stop::returned:return "returned";
    case sh2::Stop::budget_exhausted:return "budget-exhausted";
    case sh2::Stop::access_fault:return "access-fault";
    case sh2::Stop::unsupported_instruction:return "unsupported-instruction";
    case sh2::Stop::unsupported_slot:return "unsupported-slot";
    case sh2::Stop::illegal_slot:return "illegal-slot";
    }
    return "unknown";
}
static const char* name(Access a) {
    switch(a) {
    case Access::ok:return "ok";
    case Access::unmapped:return "unmapped";
    case Access::denied:return "denied";
    case Access::unaligned:return "unaligned";
    case Access::invalid_width:return "invalid-width";
    }
    return "unknown";
}

static void map_image(Memory& memory,const char* path,std::uint32_t base) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file) throw std::runtime_error("cannot open image");
    const auto size=file.tellg();
    if(size<=0 || size>static_cast<std::streamoff>(Memory::max_bytes))
        throw std::runtime_error("image size outside memory cap");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),size))
        throw std::runtime_error("cannot read image");
    if(!memory.map(base,bytes.size(),Permission::read_execute,bytes.data()))
        throw std::invalid_argument("invalid or overlapping image region");
}

int main(int argc,char** argv) {
    if(argc<7 || (argc-7)%2) {
        std::cerr<<"usage: guest_probe image base entry stack-base stack-size budget [image base ...]\n";
        return 1;
    }
    try {
        const auto base=parse(argv[2]),entry=parse(argv[3]),stack=parse(argv[4]),
                   stack_size=parse(argv[5]),budget=parse(argv[6]);
        if(std::uint64_t(stack)+stack_size>std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("invalid stack end");
        Memory memory;
        map_image(memory,argv[1],base);
        for(int i=7;i<argc;i+=2) map_image(memory,argv[i],parse(argv[i+1]));
        if(!memory.map(stack,stack_size,Permission::read_write))
            throw std::invalid_argument("invalid or overlapping stack region");
        CallSpec spec;
        spec.image={1,1};
        spec.call_id=1;
        spec.entry=entry;
        spec.stack_bottom=stack;
        spec.stack_top=stack+stack_size;
        spec.budget=budget;
        CallSession session(memory,spec);
        const auto status=session.run();
        const auto& last=session.last_instruction();
        std::cout<<"status="<<name(status)<<" stop="<<name(last.stop)
                 <<" retired="<<session.retired()<<" remaining="<<session.remaining()
                 <<" access="<<name(last.access)
                 <<" pc=0x"<<std::hex<<std::setw(8)<<std::setfill('0')<<last.pc
                 <<" opcode=0x"<<std::setw(4)<<last.opcode
                 <<" address=0x"<<std::setw(8)<<last.address
                 <<" delay-slot="<<std::dec<<last.delay_slot<<"\n";
        std::cout<<"Diagnostic only: no guest arguments, host services, or external effects.\n";
        return status==CallStatus::completed ? 0 :
            status==CallStatus::invalid_spec ? 1 : 2;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n";
        return 1;
    }
}
