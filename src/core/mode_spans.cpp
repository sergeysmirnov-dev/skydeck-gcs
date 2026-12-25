// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/mode_spans.h"

namespace groundseen {

std::vector<ModeSpan> modeSpans(const VehicleData &vehicle)
{
    std::vector<ModeSpan> spans;
    for (const HeartbeatSample &sample : vehicle.heartbeats.samples()) {
        if (!spans.empty())
            spans.back().range.endUs = sample.timestampUs;
        if (spans.empty() || spans.back().modeName != sample.modeName)
            spans.push_back({{sample.timestampUs, sample.timestampUs}, sample.modeName});
    }
    return spans;
}

} // namespace groundseen
