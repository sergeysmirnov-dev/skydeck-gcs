// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"

namespace groundseen {

// Distance over the ground between two positions.
[[nodiscard]] double distanceM(const PositionSample &a, const PositionSample &b);

} // namespace groundseen
