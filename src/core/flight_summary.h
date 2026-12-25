// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <optional>
#include <vector>

namespace groundseen {

// Positions without those closer than the given step to the previous one:
// a hovering drone adds thousands of points that nobody can see.
[[nodiscard]] std::vector<PositionSample> simplifiedTrack(const VehicleData &vehicle, double minStepM);

struct FlightSummary {
    double distanceM = 0;
    std::optional<double> maxAltitudeAboveHomeM;
    std::optional<double> maxGroundSpeedMps;
    std::optional<int> batteryStartPercent;
    std::optional<int> batteryEndPercent;
};

[[nodiscard]] FlightSummary summaryOf(const VehicleData &vehicle);

enum class FlightPhase { Takeoff, Flight, Return };

struct PhaseSpan {
    TimeRange range;
    FlightPhase phase = FlightPhase::Flight;

    bool operator==(const PhaseSpan &) const = default;
};

// Takeoff lasts until the first climb ends. Return is the last period of a return or
// landing mode. Everything else is Flight.
[[nodiscard]] std::vector<PhaseSpan> phasesOf(const VehicleData &vehicle);

} // namespace groundseen
