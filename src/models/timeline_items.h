// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QGeoCoordinate>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Items of the timeline and the side panel, ready for QML. Times are seconds from
// the start of the flight.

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

struct EventItem {
    Q_GADGET
    QML_VALUE_TYPE(eventItem)
    Q_PROPERTY(double timeS MEMBER timeS)
    Q_PROPERTY(double endS MEMBER endS)
    Q_PROPERTY(bool warning MEMBER warning)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString detail MEMBER detail)
    Q_PROPERTY(QGeoCoordinate coordinate MEMBER coordinate)

public:
    double timeS = 0;
    double endS = 0;
    bool warning = false;
    QString title;
    QString detail;
    QGeoCoordinate coordinate; // invalid when unknown
};

struct MessageItem {
    Q_GADGET
    QML_VALUE_TYPE(messageItem)
    Q_PROPERTY(double timeS MEMBER timeS)
    Q_PROPERTY(bool warning MEMBER warning)
    Q_PROPERTY(QString text MEMBER text)

public:
    double timeS = 0;
    bool warning = false;
    QString text;
};
