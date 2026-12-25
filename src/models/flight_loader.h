// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_store.h"
#include "sources/tlog_reader.h"

#include <QString>

struct LoadedFlight {
    groundseen::FlightStore store;
    groundseen::TlogStats stats;
    QString error; // empty on success
};

// Reads a whole log file. Slow for long flights, so call it from a worker thread.
[[nodiscard]] LoadedFlight loadFlight(const QString &path);
