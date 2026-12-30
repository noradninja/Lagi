#pragma once
#include "lagi/guest_host_only.h"
#include "lagi/guest_sh2.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace lagi::guest {
// A process-local logical identity and generation, supplied by its image
// owner. Not a native pointer and not derived from guest address alone.
struct ImageIdentity {
    std::uint64_t id=0, generation=0;
    bool operator==(const ImageIdentity&) const = default;
};
struct ServicePoint {
    std::uint32_t address=0, id=0;
};
struct CallSpec {
    static constexpr std::size_t max_services=16;
    ImageIdentity image;
    std::uint64_t call_id=0; // unique per image generation, owner allocated
    std::uint32_t entry=0, stack_bottom=0, stack_top=0;
    std::uint32_t output_address=0, output_size=0;
    std::uint32_t budget=0;
    std::array<std::uint32_t,4> args{};
    std::array<ServicePoint,max_services> services{};
    std::size_t service_count=0;
};
struct ServiceRequest {
    ImageIdentity image;
    std::uint64_t call_id=0;
    std::uint32_t sequence=0, service_id=0, address=0, link=0;
    std::array<std::uint32_t,4> args{};
    bool operator==(const ServiceRequest&) const = default;
};
enum class CallStatus {
    ready, awaiting_service, completed, invalid_spec,
    cpu_fault, budget_exhausted, abi_violation, service_denied
};

// A deliberately restricted scalar-call ABI. The caller supplies only guest
// values, never raw native pointers. No external effects are performed here.
// Memory is an owned copy and results are accessible only on validated return.
// A service suspension carries R4-R7 values; only a matching reply can write R0
// and resume the latched link. No implicit host calls or side effect commit.
class CallSession {
public:
    static constexpr std::uint32_t max_budget=100000;
    static constexpr std::uint32_t max_service_requests=64;
    CallSession(const Memory& snapshot, const CallSpec& spec);
    CallSession(const CallSession&) = delete;
    CallSession& operator=(const CallSession&) = delete;
    CallStatus run() noexcept;
    CallStatus status() const noexcept { return status_; }
    std::uint32_t remaining() const noexcept { return remaining_; }
    std::uint32_t retired() const noexcept { return retired_; }
    std::uint32_t service_count() const noexcept { return requests_; }
    const sh2::Result& last_instruction() const noexcept { return last_; }
    bool request(ServiceRequest& out) const noexcept;
    bool reply(const ServiceRequest& request, std::uint32_t value) noexcept;
    bool reject(const ServiceRequest& request) noexcept;
    bool result(std::uint32_t& value) const noexcept;
    std::uint32_t output_address() const noexcept { return spec_.output_address; }
    std::uint32_t output_size() const noexcept { return spec_.output_size; }
    bool completed_guest_span(std::uint32_t address, std::size_t size, bool writable) const noexcept;
    bool read_output(std::uint32_t offset, std::uint8_t* data, std::size_t size) const noexcept;

private:
    bool stack_valid() const noexcept;
    bool return_valid() const noexcept;
    Memory memory_;
    CallSpec spec_;
    sh2::Cpu cpu_;
    CallStatus status_=CallStatus::invalid_spec;
    std::uint32_t remaining_=0, retired_=0, requests_=0;
    sh2::Result last_{};
    ServiceRequest request_{};
};
}
