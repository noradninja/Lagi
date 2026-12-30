#pragma once
#include "lagi/guest_host_only.h"
#include "lagi/guest_call.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace lagi::guest {
enum class FieldKind { byte, word, longword, guest_pointer };
enum class FieldDirection { input, output, inout };
struct RecordField {
    std::uint32_t offset=0;
    FieldKind kind=FieldKind::longword;
    FieldDirection direction=FieldDirection::input;
    std::uint32_t pointee_size=0; // required for pointer fields only
    bool pointee_writable=false, nullable=false;
};
struct RecordLayout {
    static constexpr std::size_t max_fields=32;
    static constexpr std::uint32_t max_record_size=65536;
    std::uint32_t size=0;
    std::size_t field_count=0;
    std::array<RecordField,max_fields> fields{};
};
struct RecordValues {
    // Indexed by the schema field, not by host object layout.
    std::size_t count=0;
    std::array<std::uint32_t,RecordLayout::max_fields> values{};
    std::array<bool,RecordLayout::max_fields> present{};
};
bool validate_record_layout(const RecordLayout& layout,std::uint32_t guest_address) noexcept;

// Explicit wire fields only; never memcpy a host struct into guest memory.
// All input/inout values are validated before the first write.
bool stage_record(Memory& memory,std::uint32_t guest_address,
                  const RecordLayout& layout,const RecordValues& inputs) noexcept;

// Collect output/inout values only after successful call completion. Caller
// receives scalar guest values, not host pointers. A failed field leaves the
// entire output set unchanged; no native state is committed here.
bool collect_record(const CallSession& session,std::uint32_t output_offset,
                    const RecordLayout& layout,RecordValues& outputs) noexcept;
}
