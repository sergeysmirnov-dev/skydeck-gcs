// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace groundseen {

// A vehicle sends at least one heartbeat a second. A couple may get lost on a working link.
inline constexpr std::int64_t kLinkTimeoutUs = 3'000'000;

// Share of packets that arrived during the last five seconds. The lost ones are known
// from gaps in packet numbers. Empty when nothing arrived.
[[nodiscard]] std::optional<double> linkQualityPercent(const VehicleData &vehicle,
                                                       std::int64_t timestampUs);

// Periods longer than the timeout without a single packet, from the last packet
// before the gap to the first one after it.
[[nodiscard]] std::vector<TimeRange> linkGaps(const VehicleData &vehicle);

} // namespace groundseen
