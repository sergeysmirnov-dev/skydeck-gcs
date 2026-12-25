// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <mavlink/ardupilotmega/mavlink.h>

#include <cstdint>

namespace groundseen {

// Converts a message to plain units and adds it to the store. This is the only place
// that knows how MAVLink scales its values and marks unknown ones.
// Messages that do not come from an autopilot are ignored: a log also contains
// the ground station, cameras and other devices.
void decodeMessage(std::int64_t timestampUs, const mavlink_message_t &message, FlightStore &store);

} // namespace groundseen
