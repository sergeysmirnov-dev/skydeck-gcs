// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/flight_replay.h"

#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

const QString kSurveyFlight = QStringLiteral(GROUNDSEEN_TEST_DATA_DIR "/survey_flight.tlog");

bool openAndWait(FlightReplay &replay, const QString &path)
{
    replay.open(QUrl::fromLocalFile(path));
    return QTest::qWaitFor([&replay] { return !replay.isLoading(); });
}

} // namespace

// The expected values are the ones planted by tools/flight_sim.py.
class TestFlightReplay : public QObject
{
    Q_OBJECT

private slots:
    void emptyReplayIsHarmless();
    void opensSurveyFlight();
    void stateFollowsTimeCursor();
    void lostLinkBreaksCharts();
    void weakLinkIsMeasured();
    void modesCoverTheFlight();
    void plantedProblemsAreFound();
    void limitsChangeEvents();
    void messagesFollowTimeCursor();
    void playbackStopsAtTheEnd();
    void seekStaysInsideTheFlight();
    void failedOpenKeepsTheFlight();
    void lastOpenedFileWins();
};

void TestFlightReplay::emptyReplayIsHarmless()
{
    FlightReplay replay;
    replay.seek(10);
    replay.togglePlaying();
    replay.advance(1);
    QVERIFY(!replay.isLoaded());
    QVERIFY(!replay.isPlaying());
    QCOMPARE(replay.positionS(), 0.0);
    QVERIFY(std::isnan(replay.altitudeM()));
    QVERIFY(!replay.coordinate().isValid());
}

void TestFlightReplay::opensSurveyFlight()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    QVERIFY(replay.isLoaded());
    QCOMPARE(replay.errorText(), QString());
    QCOMPARE(replay.title(), QStringLiteral("12 May 2026, 10:30 UTC"));
    QVERIFY(std::abs(replay.durationS() - 1122) < 0.1);
    QCOMPARE(replay.skippedBytes(), 0.0);
    QVERIFY(replay.track().size() > 1'000);

    // The short climb to 125 m must survive the reduction of points.
    const auto segments = replay.altitudeChart().segments;
    QVERIFY(std::ranges::any_of(segments.first(), [](const QPointF &point) { return point.y() > 124.5; }));
    QCOMPARE(replay.altitudeChart().maximum, 150.0);
    QCOMPARE(replay.batteryChart().maximum, 100.0);
}

void TestFlightReplay::stateFollowsTimeCursor()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));

    // Everything is known right after opening.
    QVERIFY(!std::isnan(replay.altitudeM()));
    QVERIFY(!std::isnan(replay.batteryPercent()));
    QCOMPARE(replay.mode(), QStringLiteral("GUIDED"));
    QVERIFY(replay.coordinate().isValid());

    replay.seek(20.5);
    QCOMPARE(replay.mode(), QStringLiteral("GUIDED"));
    QVERIFY(!replay.isGpsLost());
    QCOMPARE(replay.satellites(), 14);

    replay.seek(255);
    QCOMPARE(replay.mode(), QStringLiteral("AUTO"));
    QVERIFY(replay.isGpsLost());

    replay.seek(520.5);
    QVERIFY(std::abs(replay.altitudeM() - 125) < 0.1);

    replay.seek(708);
    QVERIFY(replay.isLinkLost());
    replay.seek(712);
    QVERIFY(!replay.isLinkLost());

    replay.seek(940);
    QCOMPARE(replay.mode(), QStringLiteral("RTL"));
    QVERIFY(replay.batteryPercent() < 20);
    QVERIFY(replay.coordinate().isValid());

    // Going back gives the same state as going forward.
    replay.seek(255);
    QVERIFY(replay.isGpsLost());
}

void TestFlightReplay::lostLinkBreaksCharts()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    for (const ChartData &chart : {replay.altitudeChart(), replay.speedChart(),
                                   replay.batteryChart(), replay.linkChart()}) {
        QCOMPARE(chart.segments.size(), 2);
        QVERIFY(chart.segments[0].last().x() < 703.1);
        QVERIFY(chart.segments[1].first().x() >= 710);
    }

    QVERIFY(std::abs(replay.altitudeAt(520.5) - 125) < 0.1);
    QVERIFY(std::isnan(replay.altitudeAt(708)));
    QVERIFY(std::isnan(replay.linkAt(708)));
    QVERIFY(!std::isnan(replay.batteryAt(712)));
}

void TestFlightReplay::weakLinkIsMeasured()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    QCOMPARE(replay.linkAt(600), 100.0);
    replay.seek(840); // every third packet is lost
    QVERIFY(std::abs(replay.linkPercent() - 67) < 2);
    QVERIFY(!replay.isLinkLost());
}

void TestFlightReplay::modesCoverTheFlight()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    const auto modes = replay.modes();
    QCOMPARE(modes.size(), 3);
    QCOMPARE(modes[0].name, QStringLiteral("GUIDED"));
    QCOMPARE(modes[1].name, QStringLiteral("AUTO"));
    QCOMPARE(modes[2].name, QStringLiteral("RTL"));
    QVERIFY(std::abs(modes[1].startS - 45) < 0.1);
    QCOMPARE(modes[1].endS, modes[2].startS);
    QVERIFY(std::abs(modes[2].endS - replay.durationS()) < 0.1);
}

void TestFlightReplay::plantedProblemsAreFound()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));

    struct Expected {
        double timeS;
        bool warning;
        QString title;
        QString detail;
    };
    const QList<Expected> expected{
        {45, false, "Mode changed to AUTO", "Was GUIDED"},
        {252, true, "GPS lost for 6 s", "Position jumped 18 m when it returned"},
        {254, true, "Autopilot: EKF variance", ""},
        {508.25, true, "Higher than 120 m above takeoff point", "Up to 125 m, lasted 24 s"},
        {699.75, true, "No link for 10 s", "The next known position is 31 m away"},
        {913, true, "Battery below 20%", "Lowest value 1%"},
        {936, false, "Mode changed to RTL", "Was AUTO. 6 s after autopilot message: \"Battery 1 is low\""},
    };
    const QList<EventItem> events = replay.events();
    QCOMPARE(events.size(), expected.size());
    for (qsizetype i = 0; i < events.size(); ++i) {
        QCOMPARE(events[i].title, expected[i].title);
        QCOMPARE(events[i].detail, expected[i].detail);
        QCOMPARE(events[i].warning, expected[i].warning);
        QVERIFY(std::abs(events[i].timeS - expected[i].timeS) < 0.1);
        QVERIFY(events[i].coordinate.isValid());
    }
    QCOMPARE(replay.warningCount(), 5);

    QStringList phases;
    for (const TimelineSpan &phase : replay.phases())
        phases.append(phase.name);
    QCOMPARE(phases, QStringList({"Takeoff", "Flight", "Return"}));
}

void TestFlightReplay::limitsChangeEvents()
{
    FlightReplay replay;
    replay.setBatteryLimitPercent(50);
    QVERIFY(replay.events().isEmpty());
    QVERIFY(openAndWait(replay, kSurveyFlight));
    const auto hasEvent = [&replay](const QString &title) {
        return std::ranges::any_of(replay.events(),
                                   [&title](const EventItem &event) { return event.title == title; });
    };
    QVERIFY(hasEvent("Battery below 50%"));
    replay.setAltitudeLimitM(130);
    QCOMPARE(replay.warningCount(), 4);
    replay.setAltitudeLimitM(40);
    QVERIFY(hasEvent("Higher than 40 m above takeoff point"));

    replay.setBatteryLimitPercent(-7);
    QCOMPARE(replay.batteryLimitPercent(), 1);
}

void TestFlightReplay::messagesFollowTimeCursor()
{
    FlightReplay replay;
    QCOMPARE(replay.currentMessage(), -1);
    QVERIFY(openAndWait(replay, kSurveyFlight));
    QCOMPARE(replay.messages().size(), 2);
    QCOMPARE(replay.messages()[1].text, QStringLiteral("Battery 1 is low"));
    QCOMPARE(replay.currentMessage(), -1);
    replay.seek(300);
    QCOMPARE(replay.currentMessage(), 0);
    replay.seek(replay.messages()[1].timeS);
    QCOMPARE(replay.currentMessage(), 1);
}

void TestFlightReplay::playbackStopsAtTheEnd()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));

    replay.advance(1);
    QCOMPARE(replay.positionS(), 0.0);

    replay.togglePlaying();
    replay.setPlaybackSpeed(10);
    replay.advance(0.5);
    QCOMPARE(replay.positionS(), 5.0);

    replay.advance(1'000);
    QVERIFY(!replay.isPlaying());
    QCOMPARE(replay.positionS(), replay.durationS());

    replay.togglePlaying();
    QVERIFY(replay.isPlaying());
    QCOMPARE(replay.positionS(), 0.0);
}

void TestFlightReplay::seekStaysInsideTheFlight()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    replay.seek(-5);
    QCOMPARE(replay.positionS(), 0.0);
    replay.seek(std::numeric_limits<double>::max());
    QCOMPARE(replay.positionS(), replay.durationS());

    constexpr double noTime = std::numeric_limits<double>::quiet_NaN();
    replay.seek(noTime);
    QCOMPARE(replay.positionS(), replay.durationS());
    QVERIFY(std::isnan(replay.altitudeAt(noTime)));
    QVERIFY(std::isnan(replay.linkAt(noTime)));
}

void TestFlightReplay::failedOpenKeepsTheFlight()
{
    FlightReplay replay;
    QVERIFY(openAndWait(replay, kSurveyFlight));
    replay.seek(100);

    QVERIFY(openAndWait(replay, QStringLiteral("no_such_file.tlog")));
    QVERIFY(!replay.errorText().isEmpty());
    QVERIFY(replay.isLoaded());
    QCOMPARE(replay.positionS(), 100.0);

    QTemporaryFile text;
    QVERIFY(text.open());
    text.write("This is not a log.");
    text.close();
    QVERIFY(openAndWait(replay, text.fileName()));
    QVERIFY(!replay.errorText().isEmpty());
    QVERIFY(replay.isLoaded());

    QVERIFY(openAndWait(replay, kSurveyFlight));
    QVERIFY(replay.errorText().isEmpty());
    QCOMPARE(replay.positionS(), 0.0);
}

void TestFlightReplay::lastOpenedFileWins()
{
    FlightReplay replay;
    QSignalSpy flightChanged(&replay, &FlightReplay::flightChanged);
    replay.open(QUrl::fromLocalFile(QStringLiteral("no_such_file.tlog")));
    replay.open(QUrl::fromLocalFile(kSurveyFlight));
    QVERIFY(QTest::qWaitFor([&replay] { return !replay.isLoading(); }));
    QVERIFY(replay.isLoaded());
    QVERIFY(replay.errorText().isEmpty());
    QCOMPARE(flightChanged.count(), 1);
}

QTEST_GUILESS_MAIN(TestFlightReplay)
#include "tst_flight_replay.moc"
