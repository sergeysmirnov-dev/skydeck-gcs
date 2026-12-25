// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "analysis/flight_analysis.h"

#include "analysis/rules.h"

#include <algorithm>
#include <iterator>
#include <memory>

namespace groundseen {

std::vector<FlightEvent> analyseFlight(const VehicleData &vehicle, const AnalysisSettings &settings)
{
    std::vector<std::unique_ptr<AnalysisRule>> rules;
    rules.push_back(std::make_unique<LowBatteryRule>(settings.batteryLimitPercent));
    rules.push_back(std::make_unique<GpsLostRule>());
    rules.push_back(std::make_unique<LinkLostRule>());
    rules.push_back(std::make_unique<AutopilotErrorRule>());
    rules.push_back(std::make_unique<ModeChangeRule>());
    rules.push_back(std::make_unique<HighAltitudeRule>(settings.altitudeLimitM));

    std::vector<FlightEvent> events;
    for (const auto &rule : rules)
        std::ranges::move(rule->findEvents(vehicle), std::back_inserter(events));

    const std::int64_t endUs = vehicle.timeRange().value_or(TimeRange{}).endUs;
    for (FlightEvent &event : events) {
        event.range.endUs = std::min(event.range.endUs, endUs);
        if (const PositionSample *position = vehicle.positions.latestAt(event.range.startUs))
            event.position = *position;
    }
    std::ranges::stable_sort(events, {}, [](const FlightEvent &event) { return event.range.startUs; });
    return events;
}

} // namespace groundseen
