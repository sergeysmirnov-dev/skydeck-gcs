// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/time_range.h"

#include <algorithm>

namespace groundseen {

std::int64_t durationUs(const TimeRange &range)
{
    return range.endUs - range.startUs;
}

bool contains(const TimeRange &range, std::int64_t timestampUs)
{
    return timestampUs >= range.startUs && timestampUs <= range.endUs;
}

std::int64_t clampTo(const TimeRange &range, std::int64_t timestampUs)
{
    return std::clamp(timestampUs, range.startUs, range.endUs);
}

TimeRange united(const TimeRange &a, const TimeRange &b)
{
    return {std::min(a.startUs, b.startUs), std::max(a.endUs, b.endUs)};
}

} // namespace groundseen
