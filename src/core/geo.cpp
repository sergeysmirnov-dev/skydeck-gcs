// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/geo.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace groundseen {

double distanceM(const PositionSample &a, const PositionSample &b)
{
    constexpr double earthRadiusM = 6'371'000;
    constexpr double radiansPerDegree = std::numbers::pi / 180;

    // Haversine formula: stays exact for points close to each other.
    const double lat1 = a.latitudeDeg * radiansPerDegree;
    const double lat2 = b.latitudeDeg * radiansPerDegree;
    const double sinLat = std::sin((lat2 - lat1) / 2);
    const double sinLon = std::sin((b.longitudeDeg - a.longitudeDeg) * radiansPerDegree / 2);
    const double h = sinLat * sinLat + std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
    return 2 * earthRadiusM * std::asin(std::sqrt(std::min(h, 1.0)));
}

} // namespace groundseen
