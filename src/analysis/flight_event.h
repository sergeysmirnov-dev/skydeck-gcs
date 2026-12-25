// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <optional>
#include <string>

namespace groundseen {

enum class EventType { LowBattery, GpsLost, LinkLost, AutopilotError, ModeChange, HighAltitude };

enum class Severity { Info, Warning };

// Only facts from the log. The sentence for the user is built from them elsewhere.
struct FlightEvent {
    EventType type = EventType::ModeChange;
    Severity severity = Severity::Warning;
    TimeRange range;
    bool lastsToEnd = false; // still going on when the log ends
    std::optional<PositionSample> position; // where it started, if known

    // LowBattery: lowest percent. HighAltitude: highest altitude, m.
    // GpsLost: jump of the position when GPS returned, m, if there was one.
    // LinkLost: distance between the positions before and after, m.
    // AutopilotError: how many times the message was sent.
    std::optional<double> value;
    std::optional<double> threshold;

    std::string text; // AutopilotError: the message. ModeChange: the new mode.
    std::string previousText; // ModeChange: the mode before.
    // ModeChange: the last warning or error the autopilot sent shortly before, if any.
    std::optional<MessageSample> precedingMessage;
};

} // namespace groundseen
