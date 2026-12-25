// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/event_text.h"

#include <QTest>

using namespace groundseen;

namespace {

constexpr std::int64_t kSecondUs = 1'000'000;

FlightEvent eventOf(EventType type, int startS, int endS)
{
    FlightEvent event;
    event.type = type;
    event.range = {startS * kSecondUs, endS * kSecondUs};
    return event;
}

} // namespace

class TestEventText : public QObject
{
    Q_OBJECT

private slots:
    void jumpIsMentionedOnlyWhenMeasured();
    void unfinishedLossIsSaidPlainly();
    void longDurationIsInMinutes();
    void repeatedErrorIsCounted();
    void modeChangeNamesOnlyRecentWarning();
    void percentSignInMessageIsKept();
};

void TestEventText::jumpIsMentionedOnlyWhenMeasured()
{
    FlightEvent event = eventOf(EventType::GpsLost, 0, 6);
    QCOMPARE(eventTitle(event), "GPS lost for 6 s");
    QCOMPARE(eventDetail(event, {}), "");
    event.value = 18.2;
    QCOMPARE(eventDetail(event, {}), "Position jumped 18 m when it returned");
}

void TestEventText::unfinishedLossIsSaidPlainly()
{
    FlightEvent event = eventOf(EventType::GpsLost, 0, 6);
    event.lastsToEnd = true;
    QCOMPARE(eventTitle(event), "GPS lost until the end of the log");
}

void TestEventText::longDurationIsInMinutes()
{
    QCOMPARE(eventTitle(eventOf(EventType::LinkLost, 0, 125)), "No link for 2 min 5 s");
}

void TestEventText::repeatedErrorIsCounted()
{
    FlightEvent event = eventOf(EventType::AutopilotError, 0, 6);
    event.text = "Compass error";
    event.value = 1;
    QCOMPARE(eventDetail(event, {}), "");
    event.value = 3;
    QCOMPARE(eventDetail(event, {}), "Repeated 3 times");
}

void TestEventText::modeChangeNamesOnlyRecentWarning()
{
    FlightEvent change = eventOf(EventType::ModeChange, 100, 100);
    change.severity = Severity::Info;
    change.text = "RTL";
    change.previousText = "AUTO";
    const FlightEvent old = eventOf(EventType::LinkLost, 50, 60);
    const FlightEvent later = eventOf(EventType::LinkLost, 105, 110);
    QCOMPARE(eventDetail(change, {old, change, later}), "Was AUTO");
    const FlightEvent recent = eventOf(EventType::LinkLost, 80, 90);
    QCOMPARE(eventDetail(change, {old, recent, change}), "Was AUTO. 20 s after: No link for 10 s");
}

void TestEventText::percentSignInMessageIsKept()
{
    FlightEvent event = eventOf(EventType::AutopilotError, 0, 0);
    event.text = "Throttle %1 failsafe  <b>";
    QCOMPARE(eventTitle(event), "Autopilot: Throttle %1 failsafe <b>");
}

QTEST_GUILESS_MAIN(TestEventText)
#include "tst_event_text.moc"
