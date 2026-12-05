#pragma once
#include <cstdint>
#include "lagi/native_vdp1_publication.h"
#include "lagi/native_vdp1_retention.h"
struct s_workArea;
namespace lagi {
// Required table end verified by the read-only US Disc 1 constructor test.
// This is a missing/truncated-resource guard, not a malformed-game-data parser.
constexpr std::uint32_t battle_generic_minimum_bytes=0x060B08F8-0x06054000;
}
bool lagiPrepareNativeA3Battle();
bool lagiEnterNativeA3Battle(s_workArea* parent);
// Game-thread capture only; raw bytes are not consumed by observation.
lagi::NativeVdp1Control lagiCaptureNativeVdp1Control();
void lagiRetireNativeVdp1Overlay(const s_workArea* owner);

// Only an authored growth update may request +5 retention; observed raw
// graphics bytes never authorize a replay. Game-thread functions.
std::uint64_t lagiRequestNativeVdp1Retention();
void lagiCompleteNativeVdp1Retention(const lagi::NativeVdp1RetentionReceipt& receipt);
bool lagiTakeNativeVdp1Retention(std::uint64_t serial);
void lagiCancelNativeVdp1Retention(std::uint64_t serial);
