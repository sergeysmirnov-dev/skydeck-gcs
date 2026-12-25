// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <cstdint>
#include <optional>

namespace groundseen {

// Latest known values at one moment. A null pointer means there was no data yet.
// Data that starts within a second counts as already known.
struct VehicleState {
    const PositionSample *position = nullptr;
    const MotionSample *motion = nullptr;
    const AttitudeSample *attitude = nullptr;
    const BatterySample *battery = nullptr;
    const GpsSample *gps = nullptr;
    const HeartbeatSample *heartbeat = nullptr;
    std::optional<double> linkQualityPercent;
    bool linkLost = false;
};

// The pointers stay valid until the vehicle data changes.
[[nodiscard]] VehicleState stateAt(const VehicleData &vehicle, std::int64_t timestampUs);

} // namespace groundseen
