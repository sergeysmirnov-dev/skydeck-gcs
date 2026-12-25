// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "models/chart_data.h"
#include "analysis/flight_analysis.h"
#include "core/vehicle_state.h"
#include "models/flight_loader.h"
#include "models/timeline_items.h"

#include <QDateTime>
#include <QGeoCoordinate>
#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// A recorded flight for QML: the whole flight as track and charts, and the state
// of the drone at the time cursor. Unknown numbers are NaN, an unknown count is -1.
class FlightReplay : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY loadingChanged)

    Q_PROPERTY(bool loaded READ isLoaded NOTIFY flightChanged)
    Q_PROPERTY(QString title READ title NOTIFY flightChanged)
    Q_PROPERTY(double durationS READ durationS NOTIFY flightChanged)
    Q_PROPERTY(double skippedBytes READ skippedBytes NOTIFY flightChanged)
    Q_PROPERTY(QList<QGeoCoordinate> track READ track NOTIFY flightChanged)
    Q_PROPERTY(QList<TimelineSpan> phases READ phases NOTIFY flightChanged)
    Q_PROPERTY(QList<MessageItem> messages READ messages NOTIFY flightChanged)
    Q_PROPERTY(QList<TimelineSpan> modes READ modes NOTIFY flightChanged)
    Q_PROPERTY(double timeMarkStepS READ timeMarkStepS NOTIFY flightChanged)
    Q_PROPERTY(ChartData altitudeChart READ altitudeChart NOTIFY flightChanged)
    Q_PROPERTY(ChartData speedChart READ speedChart NOTIFY flightChanged)
    Q_PROPERTY(ChartData batteryChart READ batteryChart NOTIFY flightChanged)
    Q_PROPERTY(ChartData linkChart READ linkChart NOTIFY flightChanged)

    Q_PROPERTY(QList<EventItem> events READ events NOTIFY eventsChanged)
    Q_PROPERTY(int warningCount READ warningCount NOTIFY eventsChanged)
    // Changing a limit searches the flight again.
    Q_PROPERTY(int batteryLimitPercent READ batteryLimitPercent WRITE setBatteryLimitPercent NOTIFY limitsChanged)
    Q_PROPERTY(int altitudeLimitM READ altitudeLimitM WRITE setAltitudeLimitM NOTIFY limitsChanged)

    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(double playbackSpeed READ playbackSpeed WRITE setPlaybackSpeed NOTIFY playbackSpeedChanged)

    Q_PROPERTY(double positionS READ positionS NOTIFY positionChanged)
    Q_PROPERTY(QGeoCoordinate coordinate READ coordinate NOTIFY positionChanged)
    Q_PROPERTY(double headingDeg READ headingDeg NOTIFY positionChanged)
    Q_PROPERTY(double altitudeM READ altitudeM NOTIFY positionChanged)
    Q_PROPERTY(double speedMps READ speedMps NOTIFY positionChanged)
    Q_PROPERTY(double batteryPercent READ batteryPercent NOTIFY positionChanged)
    Q_PROPERTY(double batteryVoltageV READ batteryVoltageV NOTIFY positionChanged)
    Q_PROPERTY(bool gpsLost READ isGpsLost NOTIFY positionChanged)
    Q_PROPERTY(int satellites READ satellites NOTIFY positionChanged)
    Q_PROPERTY(double linkPercent READ linkPercent NOTIFY positionChanged)
    Q_PROPERTY(bool linkLost READ isLinkLost NOTIFY positionChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY positionChanged)
    // Index of the last message sent before the time cursor, or -1.
    Q_PROPERTY(int currentMessage READ currentMessage NOTIFY positionChanged)

public:
    explicit FlightReplay(QObject *parent = nullptr);

    // Reads the file in the background. A flight that is already open stays until
    // the new one has been read successfully.
    Q_INVOKABLE void open(const QUrl &file);
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void seek(double timeS);
    Q_INVOKABLE void togglePlaying();
    // Moves the time cursor while playing. The screen calls it for every frame.
    Q_INVOKABLE void advance(double elapsedS);

    // Writes a PDF. On failure returns false and sets errorText.
    Q_INVOKABLE bool saveReport(const QUrl &file);
    // File name to suggest for the report.
    Q_INVOKABLE QString reportName() const;

    // Values at any moment, for reading a chart. NaN while the link is lost
    // and when the moment itself is NaN.
    Q_INVOKABLE double altitudeAt(double timeS) const;
    Q_INVOKABLE double speedAt(double timeS) const;
    Q_INVOKABLE double batteryAt(double timeS) const;
    Q_INVOKABLE double linkAt(double timeS) const;

    bool isLoading() const { return m_loading; }
    QString errorText() const { return m_errorText; }

    bool isLoaded() const { return m_vehicle != nullptr; }
    QString title() const { return m_title; }
    double durationS() const;
    double skippedBytes() const { return double(m_flight.stats.skippedByteCount); }
    QList<QGeoCoordinate> track() const { return m_track; }
    QList<TimelineSpan> phases() const { return m_phases; }
    QList<MessageItem> messages() const { return m_messages; }
    QList<TimelineSpan> modes() const { return m_modes; }
    double timeMarkStepS() const;
    ChartData altitudeChart() const { return m_altitudeChart; }
    ChartData speedChart() const { return m_speedChart; }
    ChartData batteryChart() const { return m_batteryChart; }
    ChartData linkChart() const { return m_linkChart; }

    QList<EventItem> events() const { return m_events; }
    int warningCount() const;
    int batteryLimitPercent() const { return m_settings.batteryLimitPercent; }
    void setBatteryLimitPercent(int percent);
    int altitudeLimitM() const { return int(m_settings.altitudeLimitM); }
    void setAltitudeLimitM(int altitudeM);

    bool isPlaying() const { return m_playing; }
    double playbackSpeed() const { return m_playbackSpeed; }
    void setPlaybackSpeed(double speed);

    double positionS() const;
    QGeoCoordinate coordinate() const;
    double headingDeg() const;
    double altitudeM() const;
    double speedMps() const;
    double batteryPercent() const;
    double batteryVoltageV() const;
    bool isGpsLost() const;
    int satellites() const;
    double linkPercent() const;
    bool isLinkLost() const { return m_state.linkLost; }
    QString mode() const;
    int currentMessage() const;

signals:
    void loadingChanged();
    void flightChanged();
    void eventsChanged();
    void limitsChanged();
    void playingChanged();
    void playbackSpeedChanged();
    void positionChanged();

private:
    void finishLoading(LoadedFlight flight, const QString &logName);
    void findEvents();
    QDateTime startTime() const;
    void setPlaying(bool playing);
    std::int64_t timestampAt(double timeS) const;
    groundseen::VehicleState receivedStateAt(double timeS) const;
    void moveTo(std::int64_t timestampUs);

    LoadedFlight m_flight;
    QString m_logName;
    const groundseen::VehicleData *m_vehicle = nullptr; // points into m_flight
    groundseen::TimeRange m_range;
    QString m_title;
    QList<QGeoCoordinate> m_track;
    ChartData m_altitudeChart;
    ChartData m_speedChart;
    ChartData m_batteryChart;
    ChartData m_linkChart;
    QList<TimelineSpan> m_modes;
    QList<TimelineSpan> m_phases;
    QList<MessageItem> m_messages;
    QList<EventItem> m_events;
    groundseen::AnalysisSettings m_settings;

    std::int64_t m_positionUs = 0;
    groundseen::VehicleState m_state;
    bool m_playing = false;
    double m_playbackSpeed = 1;

    bool m_loading = false;
    QString m_errorText;
    int m_lastRequest = 0;
};
