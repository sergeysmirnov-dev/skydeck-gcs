// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <string>

namespace groundseen {

// Name of an ArduPilot flight mode, for example "AUTO". The same number means different
// modes for different vehicle types. Unknown modes are returned as "Mode 42".
[[nodiscard]] std::string flightModeName(std::uint8_t autopilot, std::uint8_t vehicleType,
                                         std::uint32_t customMode);

} // namespace groundseen
