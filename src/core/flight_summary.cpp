// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/flight_summary.h"

#include "core/geo.h"
#include "core/mode_spans.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace groundseen {

namespace {

constexpr double kTrackStepM = 1;

bool isReturnMode(std::string_view modeName)
{
    constexpr std::array<std::string_view, 8> names{
        "RTL", "SMART_RTL", "AUTO_RTL", "QRTL", "LAND", "QLAND", "AUTOLAND", "LOITER_ALT_QLAND"};
    return std::ranges::find(names, modeName) != names.end();
}

// Moment when the drone stops climbing for the first time after leaving the ground.
std::optional<std::int64_t> climbEndUs(const VehicleData &vehicle)
{
    constexpr double airborneM = 2;
    constexpr double minClimbM = 1;
    constexpr std::int64_t checkPeriodUs = 5'000'000;

    for (const MotionSample &sample : vehicle.motion.samples()) {
        if (sample.altitudeAboveHomeM < airborneM)
            continue;
        const MotionSample *later = vehicle.motion.latestAt(sample.timestampUs + checkPeriodUs);
        if (later->altitudeAboveHomeM - sample.altitudeAboveHomeM < minClimbM)
            return sample.timestampUs;
    }
    return std::nullopt;
}

} // namespace

std::vector<PositionSample> simplifiedTrack(const VehicleData &vehicle, double minStepM)
{
    std::vector<PositionSample> track;
    for (const PositionSample &sample : vehicle.positions.samples()) {
        if (track.empty() || distanceM(track.back(), sample) >= minStepM)
            track.push_back(sample);
    }
    return track;
}

FlightSummary summaryOf(const VehicleData &vehicle)
{
    FlightSummary summary;
    const std::vector<PositionSample> track = simplifiedTrack(vehicle, kTrackStepM);
    for (std::size_t i = 1; i < track.size(); ++i)
        summary.distanceM += distanceM(track[i - 1], track[i]);

    for (const MotionSample &sample : vehicle.motion.samples()) {
        summary.maxAltitudeAboveHomeM = std::max(
            summary.maxAltitudeAboveHomeM.value_or(sample.altitudeAboveHomeM), sample.altitudeAboveHomeM);
        summary.maxGroundSpeedMps =
            std::max(summary.maxGroundSpeedMps.value_or(0), sample.groundSpeedMps);
    }
    for (const BatterySample &sample : vehicle.batteries.samples()) {
        if (!sample.remainingPercent)
            continue;
        if (!summary.batteryStartPercent)
            summary.batteryStartPercent = sample.remainingPercent;
        summary.batteryEndPercent = sample.remainingPercent;
    }
    return summary;
}

std::vector<PhaseSpan> phasesOf(const VehicleData &vehicle)
{
    const std::optional<TimeRange> range = vehicle.timeRange();
    if (!range)
        return {};

    std::int64_t returnUs = range->endUs;
    const std::vector<ModeSpan> modes = modeSpans(vehicle);
    // Return and landing are often two modes in a row.
    for (auto mode = modes.rbegin(); mode != modes.rend() && isReturnMode(mode->modeName); ++mode)
        returnUs = mode->range.startUs;
    const std::int64_t takeoffEndUs = std::min(climbEndUs(vehicle).value_or(range->startUs), returnUs);

    std::vector<PhaseSpan> phases;
    const auto add = [&phases](std::int64_t startUs, std::int64_t endUs, FlightPhase phase) {
        if (endUs > startUs)
            phases.push_back({{startUs, endUs}, phase});
    };
    add(range->startUs, takeoffEndUs, FlightPhase::Takeoff);
    add(takeoffEndUs, returnUs, FlightPhase::Flight);
    add(returnUs, range->endUs, FlightPhase::Return);
    return phases;
}

} // namespace groundseen
