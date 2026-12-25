// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <vector>

namespace groundseen {

struct ChartPoint {
    double timeS = 0;
    double value = 0;

    bool operator==(const ChartPoint &) const = default;
};

// Reduces points sorted by time to about two per interval, keeping the lowest and
// the highest value of each, so that short peaks stay visible.
[[nodiscard]] std::vector<ChartPoint> thinnedOut(const std::vector<ChartPoint> &points,
                                                 std::size_t intervalCount);

// Smallest of 1, 2, 5, 10, 20, 50... that is not less than the value.
[[nodiscard]] double roundAxisMaximum(double value);

} // namespace groundseen
