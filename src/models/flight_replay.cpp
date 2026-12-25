// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/flight_replay.h"

#include "core/chart_series.h"
#include "core/link_quality.h"
#include "core/mode_spans.h"

#include <QDateTime>
#include <QFuture>
#include <QLocale>
#include <QPromise>
#include <QThreadPool>
#include <QTimeZone>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

using namespace groundseen;

namespace {

constexpr double kUsPerSecond = 1e6;
constexpr double kUnknown = std::numeric_limits<double>::quiet_NaN();
// Enough for a chart as wide as the screen.
constexpr std::size_t kChartIntervals = 600;
constexpr double kMinTrackStepM = 1;
constexpr int kMaxTimeMarks = 10;

double secondsBetween(std::int64_t startUs, std::int64_t endUs)
{
    return double(endUs - startUs) / kUsPerSecond;
}

QList<QGeoCoordinate> trackOf(const VehicleData &vehicle)
{
    QList<QGeoCoordinate> track;
    for (const PositionSample &sample : vehicle.positions.samples()) {
        const QGeoCoordinate coordinate(sample.latitudeDeg, sample.longitudeDeg);
        // A hovering drone adds thousands of points that nobody can see.
        if (track.isEmpty() || track.last().distanceTo(coordinate) >= kMinTrackStepM)
            track.append(coordinate);
    }
    return track;
}

// valueOf returns NaN for samples that should not be drawn. Gaps are sorted by time.
template <typename Sample, typename ValueOf>
ChartData chartOf(const std::vector<Sample> &samples, const TimeRange &range,
                  const std::vector<TimeRange> &gaps, ValueOf valueOf)
{
    ChartData chart;
    double highest = 0;
    std::vector<ChartPoint> segment;

    const auto finishSegment = [&] {
        if (segment.empty())
            return;
        // Each segment gets a share of points that matches its length.
        const double share = (segment.back().timeS - segment.front().timeS)
            / std::max(secondsBetween(range.startUs, range.endUs), 1.0);
        QList<QPointF> points;
        for (const ChartPoint &point :
             thinnedOut(segment, std::size_t(std::ceil(share * kChartIntervals)))) {
            points.append(QPointF(point.timeS, point.value));
            chart.minimum = std::min(chart.minimum, point.value);
            highest = std::max(highest, point.value);
        }
        chart.segments.append(points);
        segment.clear();
    };

    auto gap = gaps.begin();
    for (const Sample &sample : samples) {
        const double value = valueOf(sample);
        if (std::isnan(value))
            continue;
        if (gap != gaps.end() && sample.timestampUs >= gap->endUs) {
            finishSegment();
            while (gap != gaps.end() && sample.timestampUs >= gap->endUs)
                ++gap;
        }
        segment.push_back({secondsBetween(range.startUs, sample.timestampUs), value});
    }
    finishSegment();
    chart.maximum = roundAxisMaximum(highest);
    return chart;
}

struct LinkSample {
    std::int64_t timestampUs = 0;
    double percent = kUnknown;
};

std::vector<LinkSample> linkSamplesOf(const VehicleData &vehicle, const TimeRange &range)
{
    constexpr std::int64_t stepUs = 1'000'000;
    std::vector<LinkSample> samples;
    for (std::int64_t timestampUs = range.startUs; timestampUs <= range.endUs; timestampUs += stepUs) {
        const VehicleState state = stateAt(vehicle, timestampUs);
        if (!state.linkLost)
            samples.push_back({timestampUs, state.linkQualityPercent.value_or(kUnknown)});
    }
    return samples;
}

QList<TimelineSpan> modesOf(const VehicleData &vehicle, std::int64_t startUs)
{
    QList<TimelineSpan> modes;
    for (const ModeSpan &span : modeSpans(vehicle)) {
        modes.append({.name = QString::fromStdString(span.modeName),
                      .startS = secondsBetween(startUs, span.range.startUs),
                      .endS = secondsBetween(startUs, span.range.endUs)});
    }
    return modes;
}

double percentOf(const BatterySample &sample)
{
    return sample.remainingPercent ? *sample.remainingPercent : kUnknown;
}

} // namespace

FlightReplay::FlightReplay(QObject *parent) : QObject(parent) {}

void FlightReplay::open(const QUrl &file)
{
    const int request = ++m_lastRequest;
    m_loading = true;
    m_errorText.clear();
    emit loadingChanged();

    auto promise = std::make_shared<QPromise<LoadedFlight>>();
    promise->future().then(this, [this, request](QFuture<LoadedFlight> result) {
        // The user may have opened another file in the meantime.
        if (request == m_lastRequest)
            finishLoading(result.takeResult());
    });
    QThreadPool::globalInstance()->start([promise, path = file.toLocalFile()] {
        promise->start();
        promise->addResult(loadFlight(path));
        promise->finish();
    });
}

void FlightReplay::clearError()
{
    m_errorText.clear();
    emit loadingChanged();
}

void FlightReplay::finishLoading(LoadedFlight flight)
{
    m_loading = false;
    m_errorText = flight.error;
    if (flight.error.isEmpty()) {
        setPlaying(false);
        m_flight = std::move(flight);
        m_vehicle = m_flight.store.mainVehicle();
        m_range = m_vehicle->timeRange().value_or(TimeRange{});
        m_title = QLocale::c().toString(
            QDateTime::fromMSecsSinceEpoch(m_range.startUs / 1000, QTimeZone::UTC),
            QStringLiteral("d MMM yyyy, HH:mm 'UTC'"));
        m_track = trackOf(*m_vehicle);
        m_modes = modesOf(*m_vehicle, m_range.startUs);
        const std::vector<TimeRange> gaps = linkGaps(*m_vehicle);
        const auto &motion = m_vehicle->motion.samples();
        m_altitudeChart = chartOf(motion, m_range, gaps, [](const MotionSample &sample) {
            return sample.altitudeAboveHomeM;
        });
        m_speedChart = chartOf(motion, m_range, gaps,
                               [](const MotionSample &sample) { return sample.groundSpeedMps; });
        m_batteryChart = chartOf(m_vehicle->batteries.samples(), m_range, gaps, percentOf);
        m_linkChart = chartOf(linkSamplesOf(*m_vehicle, m_range), m_range, gaps,
                              [](const LinkSample &sample) { return sample.percent; });
        m_positionUs = m_range.startUs;
        m_state = stateAt(*m_vehicle, m_positionUs);
        emit flightChanged();
        emit positionChanged();
    }
    emit loadingChanged();
}

void FlightReplay::moveTo(std::int64_t timestampUs)
{
    if (!m_vehicle)
        return;
    m_positionUs = clampTo(m_range, timestampUs);
    m_state = stateAt(*m_vehicle, m_positionUs);
    emit positionChanged();
}

void FlightReplay::seek(double timeS)
{
    if (!std::isnan(timeS))
        moveTo(timestampAt(timeS));
}

std::int64_t FlightReplay::timestampAt(double timeS) const
{
    // Limits the value first: a huge one does not fit into an integer.
    const double insideS = std::clamp(timeS, 0.0, durationS());
    return m_range.startUs + std::llround(insideS * kUsPerSecond);
}

// Unlike the readings at the time cursor, charts do not repeat old values during a gap.
VehicleState FlightReplay::receivedStateAt(double timeS) const
{
    if (!m_vehicle || std::isnan(timeS))
        return {};
    const VehicleState state = stateAt(*m_vehicle, timestampAt(timeS));
    return state.linkLost ? VehicleState{} : state;
}

double FlightReplay::altitudeAt(double timeS) const
{
    const VehicleState state = receivedStateAt(timeS);
    return state.motion ? state.motion->altitudeAboveHomeM : kUnknown;
}

double FlightReplay::speedAt(double timeS) const
{
    const VehicleState state = receivedStateAt(timeS);
    return state.motion ? state.motion->groundSpeedMps : kUnknown;
}

double FlightReplay::batteryAt(double timeS) const
{
    const VehicleState state = receivedStateAt(timeS);
    return state.battery ? percentOf(*state.battery) : kUnknown;
}

double FlightReplay::linkAt(double timeS) const
{
    return receivedStateAt(timeS).linkQualityPercent.value_or(kUnknown);
}

double FlightReplay::timeMarkStepS() const
{
    return groundseen::timeMarkStepS(durationS(), kMaxTimeMarks);
}

void FlightReplay::advance(double elapsedS)
{
    if (!m_playing)
        return;
    seek(positionS() + elapsedS * m_playbackSpeed);
    if (m_positionUs >= m_range.endUs)
        setPlaying(false);
}

void FlightReplay::togglePlaying()
{
    if (!m_vehicle)
        return;
    if (!m_playing && m_positionUs >= m_range.endUs)
        moveTo(m_range.startUs);
    setPlaying(!m_playing);
}

void FlightReplay::setPlaying(bool playing)
{
    if (m_playing == playing)
        return;
    m_playing = playing;
    emit playingChanged();
}

void FlightReplay::setPlaybackSpeed(double speed)
{
    if (m_playbackSpeed == speed)
        return;
    m_playbackSpeed = speed;
    emit playbackSpeedChanged();
}

double FlightReplay::durationS() const
{
    return secondsBetween(m_range.startUs, m_range.endUs);
}

double FlightReplay::positionS() const
{
    return m_vehicle ? secondsBetween(m_range.startUs, m_positionUs) : 0;
}

QGeoCoordinate FlightReplay::coordinate() const
{
    return m_state.position
        ? QGeoCoordinate(m_state.position->latitudeDeg, m_state.position->longitudeDeg)
        : QGeoCoordinate();
}

double FlightReplay::headingDeg() const
{
    return m_state.attitude ? m_state.attitude->headingDeg : kUnknown;
}

double FlightReplay::altitudeM() const
{
    return m_state.motion ? m_state.motion->altitudeAboveHomeM : kUnknown;
}

double FlightReplay::speedMps() const
{
    return m_state.motion ? m_state.motion->groundSpeedMps : kUnknown;
}

double FlightReplay::batteryPercent() const
{
    return m_state.battery ? percentOf(*m_state.battery) : kUnknown;
}

double FlightReplay::batteryVoltageV() const
{
    return m_state.battery ? m_state.battery->voltageV.value_or(kUnknown) : kUnknown;
}

double FlightReplay::linkPercent() const
{
    return m_state.linkQualityPercent.value_or(kUnknown);
}

bool FlightReplay::isGpsLost() const
{
    return m_state.gps && !m_state.gps->hasFix;
}

int FlightReplay::satellites() const
{
    return m_state.gps ? m_state.gps->satelliteCount.value_or(-1) : -1;
}

QString FlightReplay::mode() const
{
    return m_state.heartbeat ? QString::fromStdString(m_state.heartbeat->modeName) : QString();
}
