// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/vehicle_state.h"

#include "core/link_quality.h"

namespace groundseen {

namespace {

// Different messages of one second arrive one after another. Without looking a little
// ahead most values would be unknown at the very start of a flight.
template <typename Sample>
const Sample *knownAt(const TimeSeries<Sample> &series, std::int64_t timestampUs)
{
    constexpr std::int64_t startPeriodUs = 1'000'000;
    if (const Sample *latest = series.latestAt(timestampUs))
        return latest;
    const auto &samples = series.samples();
    const bool startsSoon =
        !samples.empty() && samples.front().timestampUs - timestampUs <= startPeriodUs;
    return startsSoon ? &samples.front() : nullptr;
}

} // namespace

VehicleState stateAt(const VehicleData &vehicle, std::int64_t timestampUs)
{
    VehicleState state;
    state.position = knownAt(vehicle.positions, timestampUs);
    state.motion = knownAt(vehicle.motion, timestampUs);
    state.attitude = knownAt(vehicle.attitudes, timestampUs);
    state.battery = knownAt(vehicle.batteries, timestampUs);
    state.gps = knownAt(vehicle.gps, timestampUs);
    state.heartbeat = knownAt(vehicle.heartbeats, timestampUs);
    state.linkQualityPercent = linkQualityPercent(vehicle, timestampUs);
    const PacketSample *packet = vehicle.packets.latestAt(timestampUs);
    state.linkLost = packet && timestampUs - packet->timestampUs > kLinkTimeoutUs;
    return state;
}

} // namespace groundseen
