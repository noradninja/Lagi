#include "lagi/guest_record.h"
namespace lagi::guest {
namespace {
unsigned width(FieldKind kind) noexcept {
    switch(kind) {
    case FieldKind::byte:return 1;
    case FieldKind::word:return 2;
    case FieldKind::longword:
    case FieldKind::guest_pointer:return 4;
    }
    return 0;
}
bool input(FieldDirection d) noexcept {
    return d==FieldDirection::input || d==FieldDirection::inout;
}
bool output(FieldDirection d) noexcept {
    return d==FieldDirection::output || d==FieldDirection::inout;
}
template<class Check>
bool valid_value(const RecordField& f,std::uint32_t value,Check check) noexcept {
    if(f.kind==FieldKind::guest_pointer)
        return value==0 ? f.nullable : check(value,f.pointee_size,f.pointee_writable);
    const auto w=width(f.kind);
    return w==4 || (w!=0 && value<(1u<<(8*w)));
}
}
bool validate_record_layout(const RecordLayout& layout,std::uint32_t address) noexcept {
    if(!layout.size || layout.size>RecordLayout::max_record_size ||
       !layout.field_count || layout.field_count>RecordLayout::max_fields ||
       std::uint64_t(address)+layout.size>0x1'0000'0000ull)
        return false;
    for(std::size_t i=0;i<layout.field_count;++i) {
        const auto& f=layout.fields[i];
        const auto w=width(f.kind);
        if(!w || (!input(f.direction)&&!output(f.direction)) ||
           f.offset>layout.size || w>layout.size-f.offset ||
           (address+f.offset)%w)
            return false;
        if(f.kind==FieldKind::guest_pointer) {
            if(!f.pointee_size || f.pointee_size>Memory::max_bytes) return false;
        } else if(f.pointee_size || f.pointee_writable || f.nullable) return false;
        for(std::size_t j=0;j<i;++j) {
            const auto& g=layout.fields[j];
            if(f.offset<g.offset+width(g.kind) && g.offset<f.offset+w) return false;
        }
    }
    return true;
}

bool stage_record(Memory& memory,std::uint32_t address,
                  const RecordLayout& layout,const RecordValues& inputs) noexcept {
    if(!validate_record_layout(layout,address) || inputs.count!=layout.field_count ||
       !memory.writable_span(address,layout.size)) return false;
    for(std::size_t i=0;i<layout.field_count;++i) {
        const auto& f=layout.fields[i];
        if(!input(f.direction)) {
            if(inputs.present[i]) return false;
            continue;
        }
        if(!inputs.present[i] || !valid_value(f,inputs.values[i],
            [&](auto ptr,auto size,auto writable) {
                return writable ? memory.writable_span(ptr,size) : memory.readable_span(ptr,size);
            })) return false;
    }
    for(std::size_t i=0;i<layout.field_count;++i) {
        const auto& f=layout.fields[i];
        if(input(f.direction) &&
           memory.write(address+f.offset,width(f.kind),inputs.values[i])!=Access::ok)
            return false; // cannot fail after validation on the private map
    }
    return true;
}
bool collect_record(const CallSession& session,std::uint32_t offset,
                    const RecordLayout& layout,RecordValues& outputs) noexcept {
    if(session.status()!=CallStatus::completed || offset>session.output_size() ||
       layout.size>session.output_size()-offset ||
       !validate_record_layout(layout,session.output_address()+offset)) return false;
    RecordValues pending;
    pending.count=layout.field_count;
    for(std::size_t i=0;i<layout.field_count;++i) {
        const auto& f=layout.fields[i];
        if(!output(f.direction)) continue;
        std::uint8_t bytes[4]{};
        const auto w=width(f.kind);
        if(!session.read_output(offset+f.offset,bytes,w)) return false;
        std::uint32_t value=0;
        for(unsigned b=0;b<w;++b) value=(value<<8)|bytes[b];
        if(!valid_value(f,value,[&](auto ptr,auto size,auto writable) {
            return session.completed_guest_span(ptr,size,writable);
        })) return false;
        pending.present[i]=true;
        pending.values[i]=value;
    }
    outputs=pending;
    return true;
}
}
