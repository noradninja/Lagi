#pragma once
#include "lagi/guest_memory.h"
#include <array>
#include <cstdint>

namespace lagi::guest::sh2 {
constexpr std::uint32_t return_sentinel = 0xffffffffu;

struct State {
    std::array<std::uint32_t,16> r{};
    std::uint32_t pc = 0;
    std::uint32_t pr = return_sentinel;
    std::uint32_t mach = 0, macl = 0;
    bool t = false;
};

enum class Stop {
    advanced, returned, budget_exhausted, access_fault,
    unsupported_instruction, unsupported_slot, illegal_slot
};

struct Result {
    Stop stop = Stop::advanced;
    std::uint32_t pc = 0;       // instruction location, not pipelined PC
    std::uint16_t opcode = 0;
    Access access = Access::ok;
    std::uint32_t address = 0;  // faulting guest memory address
    std::uint32_t instructions = 0; // retired instructions in this invocation
    bool delay_slot = false;
};

// Functional instruction subset. No MMIO, exception vector, interrupt,
// cycle-accurate scheduling, or execution of host callbacks.
class Cpu {
public:
    explicit Cpu(State initial) noexcept : state_(initial) {}
    const State& state() const noexcept { return state_; }
    bool pending_slot() const noexcept { return delay_; }
    Result step(Memory& memory) noexcept;
    Result run(Memory& memory, std::uint32_t budget) noexcept;

private:
    State state_;
    bool delay_ = false;
    bool returns_ = false;
    bool finished_ = false;
    std::uint32_t target_ = 0;
};
}
