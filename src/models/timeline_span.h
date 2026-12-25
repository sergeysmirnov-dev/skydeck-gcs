// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// A named part of the flight, in seconds from its start.
struct TimelineSpan {
    Q_GADGET
    QML_VALUE_TYPE(timelineSpan)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(double startS MEMBER startS)
    Q_PROPERTY(double endS MEMBER endS)

public:
    QString name;
    double startS = 0;
    double endS = 0;
};
