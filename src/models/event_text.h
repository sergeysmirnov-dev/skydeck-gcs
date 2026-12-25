// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "analysis/flight_event.h"

#include <QString>

#include <vector>

// Turns an event into plain words. The text only repeats what the log contains:
// it never names a cause.
[[nodiscard]] QString eventTitle(const groundseen::FlightEvent &event);

// The measured effect, or an empty string. All events of the flight are needed to say
// what happened shortly before.
[[nodiscard]] QString eventDetail(const groundseen::FlightEvent &event,
                                  const std::vector<groundseen::FlightEvent> &allEvents);
