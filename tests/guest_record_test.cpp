#include "lagi/guest_record.h"
#include <cassert>
#include <initializer_list>
#include <vector>
using namespace lagi::guest;
constexpr std::uint32_t code=0x1000, stack=0x2000, record=0x3000, data=0x4000;
Memory fixture(std::initializer_list<std::uint16_t> words) {
    std::vector<std::uint8_t> bytes;
    for(auto w:words) {
        bytes.push_back(static_cast<std::uint8_t>(w>>8));
        bytes.push_back(static_cast<std::uint8_t>(w));
    }
    Memory m;
    assert(m.map(code,bytes.size(),Permission::read_execute,bytes.data()));
    assert(m.map(stack,256,Permission::read_write));
    assert(m.map(record,32,Permission::read_write));
    assert(m.map(data,8,Permission::read_write));
    return m;
}
RecordLayout layout() {
    RecordLayout l;
    l.size=12;l.field_count=3;
    l.fields[0]={0,FieldKind::longword,FieldDirection::input};
    l.fields[1]={4,FieldKind::longword,FieldDirection::output};
    l.fields[2]={8,FieldKind::guest_pointer,FieldDirection::inout,8,true,false};
    return l;
}
RecordValues inputs() {
    RecordValues v;
    v.count=3;v.present[0]=v.present[2]=true;
    v.values[0]=41;v.values[2]=data;
    return v;
}
CallSpec spec() {
    CallSpec s;
    s.image={1,1};s.call_id=1;s.entry=code;
    s.stack_bottom=stack;s.stack_top=stack+256;
    s.output_address=record;s.output_size=12;
    s.args[0]=record;s.budget=32;
    return s;
}
int main() {
    {
        auto m=fixture({0x6042,0x7001,0x1401,0x000b,0x0009});
        auto l=layout();auto in=inputs();
        assert(validate_record_layout(l,record));
        assert(stage_record(m,record,l,in));
        std::uint32_t v=0;
        assert(m.read(record,4,v)==Access::ok && v==41);
        assert(m.read(record+4,4,v)==Access::ok && v==0);
        auto bad=in;bad.values[0]=99;bad.values[2]=0x81000000;
        assert(!stage_record(m,record,l,bad));
        assert(m.read(record,4,v)==Access::ok && v==41);
        bad=in;bad.present[1]=true;
        assert(!stage_record(m,record,l,bad));
        bad=in;bad.values[2]=code;
        assert(!stage_record(m,record,l,bad)); // executable ROM is not writable
        bad=in;bad.values[2]=data+4;
        assert(!stage_record(m,record,l,bad)); // full pointee does not fit
        bad=in;bad.values[2]=0;
        assert(!stage_record(m,record,l,bad));
        auto nullable=l;nullable.fields[2].nullable=true;
        assert(stage_record(m,record,nullable,bad));
        assert(stage_record(m,record,l,in));
        CallSession call(m,spec());
        RecordValues result;
        result.count=99;
        assert(!collect_record(call,0,l,result) && result.count==99);
        assert(call.run()==CallStatus::completed);
        assert(collect_record(call,0,l,result));
        assert(result.count==3 && !result.present[0] && result.present[1] &&
               result.values[1]==42 && result.present[2] && result.values[2]==data);
        assert(!collect_record(call,4,l,result)); // output window too small
        assert(m.read(record+4,4,v)==Access::ok && v==0);
    }
    {
        auto m=fixture({0xe005,0x1402,0x000b,0x0009});
        auto l=layout();
        assert(stage_record(m,record,l,inputs()));
        CallSession call(m,spec());
        assert(call.run()==CallStatus::completed);
        RecordValues out;out.count=77;out.values[0]=123;
        assert(!collect_record(call,0,l,out)); // invalid output guest pointer
        assert(out.count==77 && out.values[0]==123);
    }
    {
        auto m=fixture({0x000b,0x0009});
        auto l=layout();l.fields[1].offset=2;
        assert(!validate_record_layout(l,record));
        l=layout();l.fields[1].offset=0;
        assert(!validate_record_layout(l,record));
        l=layout();l.fields[2].pointee_size=0;
        assert(!validate_record_layout(l,record));
        l=layout();l.fields[0].kind=FieldKind::byte;
        auto in=inputs();in.values[0]=256;
        assert(!stage_record(m,record,l,in));
        l=layout();l.fields[0].kind=FieldKind::word;
        in.values[0]=65536;
        assert(!stage_record(m,record,l,in));
    }
}
