// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/flight_store.h"

namespace groundseen {

std::optional<TimeRange> VehicleData::timeRange() const
{
    std::optional<TimeRange> range;
    const auto include = [&range](const auto &series) {
        const auto &samples = series.samples();
        if (samples.empty())
            return;
        const TimeRange extent{samples.front().timestampUs, samples.back().timestampUs};
        range = range ? united(*range, extent) : extent;
    };
    include(positions);
    include(motion);
    include(attitudes);
    include(batteries);
    include(gps);
    include(heartbeats);
    include(messages);
    include(packets);
    return range;
}

const VehicleData *FlightStore::mainVehicle() const
{
    const VehicleData *best = nullptr;
    for (const auto &[systemId, vehicle] : m_vehicles) {
        if (!best || vehicle.positions.samples().size() > best->positions.samples().size())
            best = &vehicle;
    }
    return best;
}

} // namespace groundseen
