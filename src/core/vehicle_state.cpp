// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/vehicle_state.h"

#include "core/link_quality.h"

namespace groundseen {

VehicleState stateAt(const VehicleData &vehicle, std::int64_t timestampUs)
{
    VehicleState state;
    state.position = vehicle.positions.latestAt(timestampUs);
    state.motion = vehicle.motion.latestAt(timestampUs);
    state.attitude = vehicle.attitudes.latestAt(timestampUs);
    state.battery = vehicle.batteries.latestAt(timestampUs);
    state.gps = vehicle.gps.latestAt(timestampUs);
    state.heartbeat = vehicle.heartbeats.latestAt(timestampUs);
    state.linkQualityPercent = linkQualityPercent(vehicle, timestampUs);
    const PacketSample *packet = vehicle.packets.latestAt(timestampUs);
    state.linkLost = packet && timestampUs - packet->timestampUs > kLinkTimeoutUs;
    return state;
}

} // namespace groundseen
