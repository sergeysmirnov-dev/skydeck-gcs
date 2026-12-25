// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/flight_summary.h"
#include "core/geo.h"

#include <QTest>

#include <cmath>

using namespace groundseen;

namespace {

constexpr std::int64_t kSecondUs = 1'000'000;

// One sample a second: climbs to 50 m in 25 s, stays there, goes down from 80 s.
VehicleData simpleFlight()
{
    VehicleData vehicle;
    for (int second = 0; second <= 100; ++second) {
        const double altitudeM = second < 25 ? 2.0 * second : second < 80 ? 50 : 2.5 * (100 - second);
        vehicle.motion.append({.timestampUs = second * kSecondUs,
                               .altitudeAboveHomeM = altitudeM,
                               .groundSpeedMps = second == 60 ? 9.0 : 4.0});
        vehicle.heartbeats.append({.timestampUs = second * kSecondUs,
                                   .modeName = second < 70 ? "AUTO" : second < 90 ? "RTL" : "LAND"});
    }
    return vehicle;
}

} // namespace

class TestFlightSummary : public QObject
{
    Q_OBJECT

private slots:
    void distanceMatchesKnownValues();
    void hoveringAddsNoDistance();
    void extremesAndBatteryAreReported();
    void emptyFlightHasEmptySummary();
    void phasesAreFound();
    void flightWithoutReturnHasNoReturnPhase();
};

void TestFlightSummary::distanceMatchesKnownValues()
{
    const PositionSample equator{0, 0, 0};
    QVERIFY(std::abs(distanceM(equator, {0, 0, 1}) - 111'195) < 1);
    QVERIFY(std::abs(distanceM({0, 60, 10}, {0, 60, 11}) - 55'597) < 5);
    QVERIFY(std::abs(distanceM({0, 10, 179.9999}, {0, 10, -179.9999}) - 21.9) < 0.1);
    QCOMPARE(distanceM(equator, equator), 0.0);
}

void TestFlightSummary::hoveringAddsNoDistance()
{
    VehicleData vehicle;
    for (int i = 0; i < 1'000; ++i)
        vehicle.positions.append({i, 45 + (i % 2) * 1e-6, 10}); // trembles by 11 cm
    QCOMPARE(simplifiedTrack(vehicle, 1).size(), 1u);
    QCOMPARE(summaryOf(vehicle).distanceM, 0.0);
}

void TestFlightSummary::extremesAndBatteryAreReported()
{
    VehicleData vehicle = simpleFlight();
    vehicle.batteries.append({.timestampUs = 0});
    vehicle.batteries.append({.timestampUs = 1, .remainingPercent = 98});
    vehicle.batteries.append({.timestampUs = 2, .remainingPercent = 40});
    const FlightSummary summary = summaryOf(vehicle);
    QCOMPARE(summary.maxAltitudeAboveHomeM.value(), 50.0);
    QCOMPARE(summary.maxGroundSpeedMps.value(), 9.0);
    QCOMPARE(summary.batteryStartPercent.value(), 98);
    QCOMPARE(summary.batteryEndPercent.value(), 40);
}

void TestFlightSummary::emptyFlightHasEmptySummary()
{
    const FlightSummary summary = summaryOf({});
    QVERIFY(!summary.maxAltitudeAboveHomeM);
    QVERIFY(!summary.batteryStartPercent);
    QVERIFY(phasesOf({}).empty());
}

void TestFlightSummary::phasesAreFound()
{
    const std::vector<PhaseSpan> expected{{{0, 25 * kSecondUs}, FlightPhase::Takeoff},
                                          {{25 * kSecondUs, 70 * kSecondUs}, FlightPhase::Flight},
                                          {{70 * kSecondUs, 100 * kSecondUs}, FlightPhase::Return}};
    QVERIFY(phasesOf(simpleFlight()) == expected);
}

void TestFlightSummary::flightWithoutReturnHasNoReturnPhase()
{
    VehicleData vehicle;
    for (int second = 0; second <= 20; ++second)
        vehicle.heartbeats.append({.timestampUs = second * kSecondUs, .modeName = "LOITER"});
    const std::vector<PhaseSpan> expected{{{0, 20 * kSecondUs}, FlightPhase::Flight}};
    QVERIFY(phasesOf(vehicle) == expected);
}

QTEST_GUILESS_MAIN(TestFlightSummary)
#include "tst_flight_summary.moc"
