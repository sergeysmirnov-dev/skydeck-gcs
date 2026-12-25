// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/flight_summary.h"
#include "models/chart_data.h"
#include "models/timeline_items.h"

#include <QGeoCoordinate>
#include <QList>
#include <QString>

struct FlightReport {
    QString title; // date and time of the flight
    QString logName;
    double durationS = 0;
    double skippedBytes = 0;
    groundseen::FlightSummary summary;
    QList<EventItem> events;
    QList<QGeoCoordinate> track;
    ChartData altitudeChart;
};

// Writes the report as an A4 PDF. Returns an empty string or the reason of a failure.
// A file that already exists is replaced only when the new one is complete.
[[nodiscard]] QString writePdf(const FlightReport &report, const QString &path);
