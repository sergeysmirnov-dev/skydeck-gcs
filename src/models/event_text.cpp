// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/event_text.h"

#include <QCoreApplication>

#include <cmath>

using namespace groundseen;

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("EventText", text);
}

QString durationText(std::int64_t startUs, std::int64_t endUs)
{
    const auto seconds = std::llround(double(endUs - startUs) / 1e6);
    if (seconds < 60)
        return tr("%1 s").arg(seconds);
    return tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60);
}

QString durationText(const FlightEvent &event)
{
    return durationText(event.range.startUs, event.range.endUs);
}

QString wholeNumber(const std::optional<double> &value)
{
    return QString::number(std::llround(value.value_or(0)));
}

QString text(const std::string &value)
{
    return QString::fromStdString(value).simplified();
}

QString afterText(std::int64_t earlierUs, std::int64_t laterUs)
{
    return laterUs - earlierUs < 1'000'000 ? tr("Right after")
                                           : tr("%1 after").arg(durationText(earlierUs, laterUs));
}

// What a mode change may be a reaction to: the nearest warning, in the autopilot's own
// words when it sent any. The reader draws the conclusion.
QString precedingWarning(const FlightEvent &event, const std::vector<FlightEvent> &allEvents)
{
    constexpr std::int64_t searchUs = 30'000'000;
    const FlightEvent *latest = nullptr;
    for (const FlightEvent &other : allEvents) {
        const std::int64_t agoUs = event.range.startUs - other.range.startUs;
        if (other.severity == Severity::Warning && agoUs >= 0 && agoUs <= searchUs)
            latest = &other;
    }
    const auto &message = event.precedingMessage;
    if (message && (!latest || message->timestampUs >= latest->range.startUs)) {
        return tr("%1 autopilot message: \"%2\"")
            .arg(afterText(message->timestampUs, event.range.startUs), text(message->text));
    }
    if (!latest)
        return {};
    return tr("%1: %2").arg(afterText(latest->range.startUs, event.range.startUs), eventTitle(*latest));
}

} // namespace

QString eventTitle(const FlightEvent &event)
{
    switch (event.type) {
    case EventType::LowBattery:
        return tr("Battery below %1%").arg(wholeNumber(event.threshold));
    case EventType::GpsLost:
        return event.lastsToEnd ? tr("GPS lost until the end of the log")
                                : tr("GPS lost for %1").arg(durationText(event));
    case EventType::LinkLost:
        return tr("No link for %1").arg(durationText(event));
    case EventType::AutopilotError:
        return tr("Autopilot: %1").arg(text(event.text));
    case EventType::ModeChange:
        return tr("Mode changed to %1").arg(text(event.text));
    case EventType::HighAltitude:
        return tr("Higher than %1 m above takeoff point").arg(wholeNumber(event.threshold));
    }
    return {};
}

QString eventDetail(const FlightEvent &event, const std::vector<FlightEvent> &allEvents)
{
    switch (event.type) {
    case EventType::LowBattery:
        return tr("Lowest value %1%").arg(wholeNumber(event.value));
    case EventType::GpsLost:
        return event.value ? tr("Position jumped %1 m when it returned").arg(wholeNumber(event.value))
                           : QString();
    case EventType::LinkLost:
        return event.value ? tr("The next known position is %1 m away").arg(wholeNumber(event.value))
                           : QString();
    case EventType::AutopilotError:
        return event.value.value_or(1) > 1 ? tr("Repeated %1 times").arg(wholeNumber(event.value))
                                           : QString();
    case EventType::ModeChange: {
        const QString before = tr("Was %1").arg(text(event.previousText));
        const QString warning = precedingWarning(event, allEvents);
        return warning.isEmpty() ? before : before + QStringLiteral(". ") + warning;
    }
    case EventType::HighAltitude:
        return tr("Up to %1 m, lasted %2").arg(wholeNumber(event.value), durationText(event));
    }
    return {};
}
