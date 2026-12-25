// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace groundseen {

// Closed time interval [startUs, endUs] in Unix microseconds.
// Every data source (telemetry, events, later video) reports its extent this way,
// so the timeline does not need to know what the source contains.
struct TimeRange {
    std::int64_t startUs = 0;
    std::int64_t endUs = 0;

    bool operator==(const TimeRange &) const = default;
};

[[nodiscard]] std::int64_t durationUs(const TimeRange &range);
[[nodiscard]] bool contains(const TimeRange &range, std::int64_t timestampUs);

// Moves a timestamp to the nearest point inside the range.
[[nodiscard]] std::int64_t clampTo(const TimeRange &range, std::int64_t timestampUs);

// Smallest range that covers both arguments, including any gap between them.
[[nodiscard]] TimeRange united(const TimeRange &a, const TimeRange &b);

} // namespace groundseen
