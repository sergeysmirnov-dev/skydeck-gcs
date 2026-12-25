// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "analysis/rules.h"

#include "core/geo.h"
#include "core/link_quality.h"
#include "core/mode_spans.h"

#include <algorithm>
#include <iterator>

namespace groundseen {

namespace {

constexpr std::int64_t kSecondUs = 1'000'000;

struct Period {
    TimeRange range; // ends at the first sample where the condition is false again
    bool lastsToEnd = false;
};

// Periods where the condition holds. A break of up to maxBreakUs does not split a period,
// so a value that trembles around a limit gives one event instead of many.
template <typename Sample, typename Condition>
std::vector<Period> periodsWhere(const std::vector<Sample> &samples, std::int64_t maxBreakUs,
                                 Condition condition)
{
    std::vector<Period> periods;
    bool active = false;
    for (const Sample &sample : samples) {
        const bool holds = condition(sample);
        if (holds && !active) {
            if (periods.empty() || sample.timestampUs - periods.back().range.endUs > maxBreakUs)
                periods.push_back({{sample.timestampUs, sample.timestampUs}});
        }
        if (active || holds)
            periods.back().range.endUs = sample.timestampUs;
        active = holds;
    }
    if (active)
        periods.back().lastsToEnd = true;
    return periods;
}

FlightEvent eventOf(EventType type, const Period &period)
{
    FlightEvent event;
    event.type = type;
    event.range = period.range;
    event.lastsToEnd = period.lastsToEnd;
    return event;
}

// The longest step between neighbouring positions that speed alone does not explain.
std::optional<double> positionJumpM(const VehicleData &vehicle, const TimeRange &range)
{
    constexpr double minJumpM = 5;
    std::optional<double> jumpM;
    const PositionSample *previous = nullptr;
    for (const PositionSample &position : vehicle.positions.samples()) {
        if (position.timestampUs > range.endUs)
            break;
        if (previous && previous->timestampUs >= range.startUs
            && position.timestampUs - previous->timestampUs <= kLinkTimeoutUs) {
            const MotionSample *motion = vehicle.motion.latestAt(position.timestampUs);
            const double seconds =
                double(position.timestampUs - previous->timestampUs) / double(kSecondUs);
            const double expectedM = motion ? 1.5 * motion->groundSpeedMps * seconds : 0;
            const double stepM = distanceM(*previous, position);
            if (stepM > minJumpM + expectedM)
                jumpM = std::max(jumpM.value_or(0), stepM);
        }
        previous = &position;
    }
    return jumpM;
}

} // namespace

std::vector<FlightEvent> LowBatteryRule::findEvents(const VehicleData &vehicle) const
{
    // Under load the reading sinks and recovers, sometimes for a while.
    constexpr std::int64_t maxBreakUs = 60 * kSecondUs;
    std::vector<BatterySample> known;
    std::ranges::copy_if(vehicle.batteries.samples(), std::back_inserter(known),
                         [](const BatterySample &sample) { return sample.remainingPercent.has_value(); });

    std::vector<FlightEvent> events;
    for (const Period &period : periodsWhere(known, maxBreakUs, [this](const BatterySample &sample) {
             return *sample.remainingPercent < m_limitPercent;
         })) {
        FlightEvent event = eventOf(EventType::LowBattery, period);
        event.threshold = m_limitPercent;
        for (const BatterySample &sample : known) {
            if (contains(period.range, sample.timestampUs))
                event.value = std::min(event.value.value_or(100), double(*sample.remainingPercent));
        }
        events.push_back(event);
    }
    return events;
}

std::vector<FlightEvent> GpsLostRule::findEvents(const VehicleData &vehicle) const
{
    constexpr std::int64_t maxBreakUs = 2 * kSecondUs;
    constexpr std::int64_t settleUs = 2 * kSecondUs;

    bool hadFix = false;
    const auto isLost = [&hadFix](const GpsSample &sample) {
        hadFix = hadFix || sample.hasFix;
        return hadFix && !sample.hasFix;
    };

    std::vector<FlightEvent> events;
    for (const Period &period : periodsWhere(vehicle.gps.samples(), maxBreakUs, isLost)) {
        FlightEvent event = eventOf(EventType::GpsLost, period);
        if (!period.lastsToEnd) {
            // The first good position may come shortly before or after the first good GPS status.
            event.value = positionJumpM(
                vehicle, {period.range.endUs - settleUs, period.range.endUs + settleUs});
        }
        events.push_back(event);
    }
    return events;
}

std::vector<FlightEvent> LinkLostRule::findEvents(const VehicleData &vehicle) const
{
    std::vector<FlightEvent> events;
    const auto &positions = vehicle.positions.samples();
    for (const TimeRange &gap : linkGaps(vehicle)) {
        FlightEvent event;
        event.type = EventType::LinkLost;
        event.range = gap;
        const PositionSample *before = vehicle.positions.latestAt(gap.startUs);
        const auto after = std::ranges::lower_bound(positions, gap.endUs, {}, &PositionSample::timestampUs);
        if (before && after != positions.end())
            event.value = distanceM(*before, *after);
        events.push_back(event);
    }
    return events;
}

std::vector<FlightEvent> AutopilotErrorRule::findEvents(const VehicleData &vehicle) const
{
    constexpr std::int64_t repeatUs = 30 * kSecondUs;
    std::vector<FlightEvent> events;
    for (const MessageSample &message : vehicle.messages.samples()) {
        if (message.level != MessageLevel::Error)
            continue;
        const auto same = std::find_if(events.rbegin(), events.rend(), [&](const FlightEvent &event) {
            return event.text == message.text && message.timestampUs - event.range.endUs <= repeatUs;
        });
        if (same != events.rend()) {
            same->range.endUs = message.timestampUs;
            same->value = *same->value + 1;
            continue;
        }
        FlightEvent event;
        event.type = EventType::AutopilotError;
        event.range = {message.timestampUs, message.timestampUs};
        event.value = 1;
        event.text = message.text;
        events.push_back(event);
    }
    return events;
}

std::vector<FlightEvent> ModeChangeRule::findEvents(const VehicleData &vehicle) const
{
    constexpr std::int64_t searchUs = 30 * kSecondUs;
    std::vector<FlightEvent> events;
    const std::vector<ModeSpan> modes = modeSpans(vehicle);
    for (std::size_t i = 1; i < modes.size(); ++i) {
        FlightEvent event;
        event.type = EventType::ModeChange;
        event.severity = Severity::Info;
        event.range = {modes[i].range.startUs, modes[i].range.startUs};
        event.text = modes[i].modeName;
        event.previousText = modes[i - 1].modeName;
        for (const MessageSample &message : vehicle.messages.samples()) {
            const std::int64_t agoUs = event.range.startUs - message.timestampUs;
            if (message.level != MessageLevel::Info && agoUs >= 0 && agoUs <= searchUs)
                event.precedingMessage = message;
        }
        events.push_back(event);
    }
    return events;
}

std::vector<FlightEvent> HighAltitudeRule::findEvents(const VehicleData &vehicle) const
{
    constexpr std::int64_t maxBreakUs = 5 * kSecondUs;
    std::vector<FlightEvent> events;
    const auto &motion = vehicle.motion.samples();
    for (const Period &period : periodsWhere(motion, maxBreakUs, [this](const MotionSample &sample) {
             return sample.altitudeAboveHomeM > m_limitM;
         })) {
        FlightEvent event = eventOf(EventType::HighAltitude, period);
        event.threshold = m_limitM;
        for (const MotionSample &sample : motion) {
            if (contains(period.range, sample.timestampUs))
                event.value = std::max(event.value.value_or(m_limitM), sample.altitudeAboveHomeM);
        }
        events.push_back(event);
    }
    return events;
}

} // namespace groundseen
