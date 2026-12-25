// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

#include <string>
#include <vector>

namespace groundseen {

struct ModeSpan {
    TimeRange range;
    std::string modeName;

    bool operator==(const ModeSpan &) const = default;
};

// Periods of one flight mode, each lasting until the next one starts.
[[nodiscard]] std::vector<ModeSpan> modeSpans(const VehicleData &vehicle);

} // namespace groundseen
