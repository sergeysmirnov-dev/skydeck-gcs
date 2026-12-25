// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/chart_series.h"

#include <algorithm>
#include <cmath>

namespace groundseen {

std::vector<ChartPoint> thinnedOut(const std::vector<ChartPoint> &points, std::size_t intervalCount)
{
    if (intervalCount == 0 || points.size() <= 2 * intervalCount)
        return points;

    const double startS = points.front().timeS;
    const double intervalS = (points.back().timeS - startS) / double(intervalCount);

    std::vector<ChartPoint> result{points.front()};
    auto first = points.begin();
    for (std::size_t i = 1; i <= intervalCount && first != points.end(); ++i) {
        const double endS = startS + intervalS * double(i);
        const auto last = i == intervalCount
            ? points.end()
            : std::find_if(first, points.end(),
                           [endS](const ChartPoint &point) { return point.timeS >= endS; });
        if (first == last)
            continue;
        auto [low, high] = std::minmax_element(
            first, last,
            [](const ChartPoint &a, const ChartPoint &b) { return a.value < b.value; });
        if (high < low)
            std::swap(low, high);
        result.push_back(*low);
        if (high != low)
            result.push_back(*high);
        first = last;
    }
    result.push_back(points.back());
    return result;
}

double roundAxisMaximum(double value)
{
    if (value <= 1)
        return 1;
    const double power = std::pow(10, std::floor(std::log10(value)));
    for (const double step : {1.0, 1.5, 2.0, 3.0, 5.0, 7.5}) {
        if (value <= step * power)
            return step * power;
    }
    return 10 * power;
}

double timeMarkStepS(double durationS, int maxCount)
{
    for (const double stepS : {1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 900, 1'800}) {
        if (durationS <= stepS * maxCount)
            return stepS;
    }
    return 3'600 * std::ceil(durationS / 3'600 / maxCount);
}

} // namespace groundseen
