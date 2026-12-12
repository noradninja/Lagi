#pragma once
#include "lagi/native_vdp1_publication.h"
#include "lagi/native_vdp1_retention.h"
// Game-thread only. Register the native scene owner early enough to seed
// both VDP1 banks with accepted ordinary frames, and retire before disposal.
// Readiness must check live task identity; no pointer crosses to Neptune.
// Passing null clears the active owner. No raw graphics flag grants retention.
void lagiRegisterNativeVdp1Owner(const void* owner,lagi::NativeVdp1OwnerRegistration::Ready ready);
void lagiRetireNativeVdp1Owner(const void* owner);
lagi::NativeVdp1Control lagiCaptureNativeVdp1Control();
std::uint64_t lagiRequestNativeVdp1Retention();
std::uint64_t lagiRequestNativeVdp1RetentionFor(const void* owner);
void lagiCompleteNativeVdp1Retention(const lagi::NativeVdp1RetentionReceipt& receipt);
bool lagiTakeNativeVdp1Retention(std::uint64_t serial);
void lagiCancelNativeVdp1Retention(std::uint64_t serial);
