// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "analysis/flight_analysis.h"
#include "analysis/rules.h"

#include <QTest>

#include <cmath>
#include <vector>

using namespace groundseen;

namespace {

constexpr std::int64_t kSecondUs = 1'000'000;
constexpr double kDegreesPerMeter = 1 / 111'195.0;

VehicleData withBattery(const std::vector<int> &percents)
{
    VehicleData vehicle;
    std::int64_t timestampUs = 0;
    for (const int percent : percents) {
        vehicle.batteries.append({.timestampUs = timestampUs, .remainingPercent = percent});
        timestampUs += kSecondUs;
    }
    return vehicle;
}

VehicleData withAltitude(const std::vector<double> &altitudes)
{
    VehicleData vehicle;
    std::int64_t timestampUs = 0;
    for (const double altitudeM : altitudes) {
        vehicle.motion.append({.timestampUs = timestampUs, .altitudeAboveHomeM = altitudeM});
        timestampUs += kSecondUs;
    }
    return vehicle;
}

// One sample a second, flying north. The position stands still without GPS.
VehicleData withGps(const std::vector<bool> &fixes, double speedMps)
{
    VehicleData vehicle;
    double knownM = 0;
    for (std::size_t i = 0; i < fixes.size(); ++i) {
        const std::int64_t timestampUs = std::int64_t(i) * kSecondUs;
        if (fixes[i])
            knownM = speedMps * double(i);
        vehicle.gps.append({.timestampUs = timestampUs, .hasFix = fixes[i]});
        vehicle.motion.append({.timestampUs = timestampUs, .groundSpeedMps = speedMps});
        vehicle.positions.append({timestampUs, 1 + knownM * kDegreesPerMeter, 1});
    }
    return vehicle;
}

MessageSample message(int second, MessageLevel level, const char *text)
{
    return {.timestampUs = second * kSecondUs, .level = level, .text = text};
}

} // namespace

class TestAnalysis : public QObject
{
    Q_OBJECT

private slots:
    void lowBatteryIsFound();
    void enoughBatteryGivesNoEvent();
    void unknownBatteryGivesNoEvent();
    void tremblingBatteryIsOneEvent();

    void lostGpsIsFoundWithJump();
    void steadyGpsGivesNoEvent();
    void waitingForFirstFixGivesNoEvent();
    void fastFlightIsNotAJump();
    void gpsLostUntilTheEnd();

    void lostLinkIsFound();
    void steadyLinkGivesNoEvent();

    void autopilotErrorIsFound();
    void autopilotWarningGivesNoEvent();
    void repeatedErrorIsOneEvent();

    void modeChangeIsFound();
    void modeChangeKeepsWarningSentBefore();
    void sameModeGivesNoEvent();

    void highAltitudeIsFound();
    void altitudeAtTheLimitGivesNoEvent();

    void eventsAreSortedAndPlaced();
    void emptyFlightHasNoEvents();
};

void TestAnalysis::lowBatteryIsFound()
{
    const auto events = LowBatteryRule(20).findEvents(withBattery({22, 20, 19, 17, 18}));
    QCOMPARE(events.size(), 1u);
    QVERIFY(events[0].type == EventType::LowBattery);
    QVERIFY(events[0].severity == Severity::Warning);
    QCOMPARE(events[0].range.startUs, 2 * kSecondUs);
    QVERIFY(events[0].lastsToEnd);
    QCOMPARE(events[0].value.value(), 17.0);
    QCOMPARE(events[0].threshold.value(), 20.0);
}

void TestAnalysis::enoughBatteryGivesNoEvent()
{
    QVERIFY(LowBatteryRule(20).findEvents(withBattery({100, 50, 20})).empty());
}

void TestAnalysis::unknownBatteryGivesNoEvent()
{
    VehicleData vehicle;
    vehicle.batteries.append({.timestampUs = 0, .voltageV = 11.1});
    QVERIFY(LowBatteryRule(20).findEvents(vehicle).empty());
}

void TestAnalysis::tremblingBatteryIsOneEvent()
{
    const auto events = LowBatteryRule(20).findEvents(withBattery({21, 19, 21, 19, 21, 18, 25}));
    QCOMPARE(events.size(), 1u);
    QVERIFY(!events[0].lastsToEnd);
    QCOMPARE(events[0].range.endUs, 6 * kSecondUs);
}

void TestAnalysis::lostGpsIsFoundWithJump()
{
    const auto events =
        GpsLostRule().findEvents(withGps({true, true, false, false, false, true, true}, 3));
    QCOMPARE(events.size(), 1u);
    const TimeRange expected{2 * kSecondUs, 5 * kSecondUs};
    QVERIFY(events[0].range == expected);
    QVERIFY(std::abs(events[0].value.value() - 12) < 0.1); // from second 1 to second 5
}

void TestAnalysis::steadyGpsGivesNoEvent()
{
    QVERIFY(GpsLostRule().findEvents(withGps({true, true, true}, 3)).empty());
}

void TestAnalysis::waitingForFirstFixGivesNoEvent()
{
    QVERIFY(GpsLostRule().findEvents(withGps({false, false, true, true}, 0)).empty());
}

void TestAnalysis::fastFlightIsNotAJump()
{
    VehicleData vehicle = withGps(std::vector<bool>(8, true), 25);
    // The status drops for a moment while the position keeps moving normally.
    VehicleData lost;
    lost.positions = vehicle.positions;
    lost.motion = vehicle.motion;
    for (int i = 0; i < 8; ++i)
        lost.gps.append({.timestampUs = i * kSecondUs, .hasFix = i != 4});
    const auto events = GpsLostRule().findEvents(lost);
    QCOMPARE(events.size(), 1u);
    QVERIFY(!events[0].value);
}

void TestAnalysis::gpsLostUntilTheEnd()
{
    const auto events = GpsLostRule().findEvents(withGps({true, false, false}, 3));
    QCOMPARE(events.size(), 1u);
    QVERIFY(events[0].lastsToEnd);
    QVERIFY(!events[0].value);
}

void TestAnalysis::lostLinkIsFound()
{
    VehicleData vehicle;
    for (const int second : {0, 1, 2, 12, 13}) {
        vehicle.packets.append({.timestampUs = second * kSecondUs});
        vehicle.positions.append({second * kSecondUs, 1 + 4.0 * second * kDegreesPerMeter, 1});
    }
    const auto events = LinkLostRule().findEvents(vehicle);
    QCOMPARE(events.size(), 1u);
    const TimeRange expected{2 * kSecondUs, 12 * kSecondUs};
    QVERIFY(events[0].range == expected);
    QVERIFY(std::abs(events[0].value.value() - 40) < 0.1);
}

void TestAnalysis::steadyLinkGivesNoEvent()
{
    VehicleData vehicle;
    for (int second = 0; second < 10; ++second)
        vehicle.packets.append({.timestampUs = second * kSecondUs});
    QVERIFY(LinkLostRule().findEvents(vehicle).empty());
}

void TestAnalysis::autopilotErrorIsFound()
{
    VehicleData vehicle;
    vehicle.messages.append(message(5, MessageLevel::Error, "EKF variance"));
    const auto events = AutopilotErrorRule().findEvents(vehicle);
    QCOMPARE(events.size(), 1u);
    QCOMPARE(events[0].text, std::string("EKF variance"));
    QCOMPARE(events[0].range.startUs, 5 * kSecondUs);
}

void TestAnalysis::autopilotWarningGivesNoEvent()
{
    VehicleData vehicle;
    vehicle.messages.append(message(5, MessageLevel::Warning, "Battery 1 is low"));
    vehicle.messages.append(message(6, MessageLevel::Info, "Reached waypoint"));
    QVERIFY(AutopilotErrorRule().findEvents(vehicle).empty());
}

void TestAnalysis::repeatedErrorIsOneEvent()
{
    VehicleData vehicle;
    vehicle.messages.append(message(0, MessageLevel::Error, "EKF variance"));
    vehicle.messages.append(message(10, MessageLevel::Error, "Compass error"));
    vehicle.messages.append(message(20, MessageLevel::Error, "EKF variance"));
    vehicle.messages.append(message(200, MessageLevel::Error, "EKF variance"));
    const auto events = AutopilotErrorRule().findEvents(vehicle);
    QCOMPARE(events.size(), 3u);
    QCOMPARE(events[0].value.value(), 2.0);
    QCOMPARE(events[0].range.endUs, 20 * kSecondUs);
}

void TestAnalysis::modeChangeIsFound()
{
    VehicleData vehicle;
    vehicle.heartbeats.append({.timestampUs = 0, .modeName = "AUTO"});
    vehicle.heartbeats.append({.timestampUs = kSecondUs, .modeName = "RTL"});
    const auto events = ModeChangeRule().findEvents(vehicle);
    QCOMPARE(events.size(), 1u);
    QVERIFY(events[0].severity == Severity::Info);
    QCOMPARE(events[0].range.startUs, kSecondUs);
    QCOMPARE(events[0].text, std::string("RTL"));
    QCOMPARE(events[0].previousText, std::string("AUTO"));
}

void TestAnalysis::modeChangeKeepsWarningSentBefore()
{
    const auto messageBeforeChange = [](const std::vector<MessageSample> &messages) {
        VehicleData vehicle;
        vehicle.heartbeats.append({.timestampUs = 0, .modeName = "AUTO"});
        vehicle.heartbeats.append({.timestampUs = 100 * kSecondUs, .modeName = "RTL"});
        for (const MessageSample &sample : messages)
            vehicle.messages.append(sample);
        const auto events = ModeChangeRule().findEvents(vehicle);
        const auto &found = events.at(0).precedingMessage;
        return found ? found->text : std::string();
    };
    QCOMPARE(messageBeforeChange({message(80, MessageLevel::Error, "EKF variance"),
                                  message(94, MessageLevel::Warning, "Battery 1 is low"),
                                  message(96, MessageLevel::Info, "Reached waypoint"),
                                  message(101, MessageLevel::Error, "Too late")}),
             std::string("Battery 1 is low"));
    QCOMPARE(messageBeforeChange({message(69, MessageLevel::Error, "Too old")}), std::string());
    QCOMPARE(messageBeforeChange({}), std::string());
}

void TestAnalysis::sameModeGivesNoEvent()
{
    VehicleData vehicle;
    vehicle.heartbeats.append({.timestampUs = 0, .modeName = "AUTO"});
    vehicle.heartbeats.append({.timestampUs = kSecondUs, .modeName = "AUTO"});
    QVERIFY(ModeChangeRule().findEvents(vehicle).empty());
}

void TestAnalysis::highAltitudeIsFound()
{
    const auto events = HighAltitudeRule(120).findEvents(withAltitude({100, 121, 125, 122, 110}));
    QCOMPARE(events.size(), 1u);
    const TimeRange expected{kSecondUs, 4 * kSecondUs};
    QVERIFY(events[0].range == expected);
    QCOMPARE(events[0].value.value(), 125.0);
    QCOMPARE(events[0].threshold.value(), 120.0);
}

void TestAnalysis::altitudeAtTheLimitGivesNoEvent()
{
    QVERIFY(HighAltitudeRule(120).findEvents(withAltitude({100, 120, 100})).empty());
}

void TestAnalysis::eventsAreSortedAndPlaced()
{
    VehicleData vehicle = withAltitude({10, 130, 130, 10});
    vehicle.batteries = withBattery({30, 30, 10, 10}).batteries;
    vehicle.positions.append({0, 50, 8});
    const auto events = analyseFlight(vehicle, {});
    QCOMPARE(events.size(), 2u);
    QVERIFY(events[0].type == EventType::HighAltitude);
    QVERIFY(events[1].type == EventType::LowBattery);
    QCOMPARE(events[1].position.value().latitudeDeg, 50.0);

    const AnalysisSettings tolerant{.batteryLimitPercent = 5, .altitudeLimitM = 200};
    QVERIFY(analyseFlight(vehicle, tolerant).empty());
}

void TestAnalysis::emptyFlightHasNoEvents()
{
    QVERIFY(analyseFlight({}, {}).empty());
}

QTEST_GUILESS_MAIN(TestAnalysis)
#include "tst_analysis.moc"
