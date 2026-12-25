// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/vehicle_state.h"

namespace groundseen {

namespace {

// Heartbeats come once a second. One or two may get lost on a working link.
constexpr std::int64_t kLinkTimeoutUs = 3'000'000;

} // namespace

VehicleState stateAt(const VehicleData &vehicle, std::int64_t timestampUs)
{
    VehicleState state;
    state.position = vehicle.positions.latestAt(timestampUs);
    state.motion = vehicle.motion.latestAt(timestampUs);
    state.attitude = vehicle.attitudes.latestAt(timestampUs);
    state.battery = vehicle.batteries.latestAt(timestampUs);
    state.gps = vehicle.gps.latestAt(timestampUs);
    state.heartbeat = vehicle.heartbeats.latestAt(timestampUs);
    state.linkLost =
        state.heartbeat && timestampUs - state.heartbeat->timestampUs > kLinkTimeoutUs;
    return state;
}

} // namespace groundseen
