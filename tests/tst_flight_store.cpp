// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/vehicle_state.h"

#include <QTest>

using namespace groundseen;

class TestFlightStore : public QObject
{
    Q_OBJECT

private slots:
    void latestSampleIsAtOrBeforeTheMoment();
    void lateSampleIsPutInOrder();
    void timeRangeCoversAllSeries();
    void mainVehicleHasMostPositions();
    void stateHasNoValuesBeforeFirstSample();
    void stateKeepsLastKnownValue();
    void linkIsLostWithoutPackets();
};

void TestFlightStore::latestSampleIsAtOrBeforeTheMoment()
{
    TimeSeries<GpsSample> series;
    series.append({.timestampUs = 100});
    series.append({.timestampUs = 200});
    QVERIFY(series.latestAt(99) == nullptr);
    QCOMPARE(series.latestAt(100)->timestampUs, 100);
    QCOMPARE(series.latestAt(199)->timestampUs, 100);
    QCOMPARE(series.latestAt(5'000)->timestampUs, 200);
}

void TestFlightStore::lateSampleIsPutInOrder()
{
    TimeSeries<GpsSample> series;
    for (const std::int64_t timestampUs : {100, 300, 200})
        series.append({.timestampUs = timestampUs});
    QCOMPARE(series.latestAt(250)->timestampUs, 200);
    QCOMPARE(series.samples().back().timestampUs, 300);
}

void TestFlightStore::timeRangeCoversAllSeries()
{
    VehicleData vehicle;
    QVERIFY(!vehicle.timeRange());
    vehicle.gps.append({.timestampUs = 200});
    vehicle.heartbeats.append({.timestampUs = 100});
    vehicle.motion.append({.timestampUs = 300});
    const TimeRange expected{100, 300};
    QVERIFY(vehicle.timeRange() == expected);
}

void TestFlightStore::mainVehicleHasMostPositions()
{
    FlightStore store;
    QVERIFY(store.mainVehicle() == nullptr);
    store.vehicle(1).heartbeats.append({.timestampUs = 100});
    store.vehicle(2).positions.append({.timestampUs = 100});
    QCOMPARE(store.mainVehicle(), &store.vehicle(2));
}

void TestFlightStore::stateHasNoValuesBeforeFirstSample()
{
    VehicleData vehicle;
    vehicle.motion.append({.timestampUs = 5'000'000});
    const VehicleState state = stateAt(vehicle, 3'000'000);
    QVERIFY(!state.motion);
    QVERIFY(stateAt(vehicle, 4'500'000).motion);
    QVERIFY(!state.battery);
    QVERIFY(!state.linkLost);
}

void TestFlightStore::stateKeepsLastKnownValue()
{
    VehicleData vehicle;
    vehicle.motion.append({.timestampUs = 100, .altitudeAboveHomeM = 40});
    vehicle.motion.append({.timestampUs = 200, .altitudeAboveHomeM = 50});
    QCOMPARE(stateAt(vehicle, 150).motion->altitudeAboveHomeM, 40.0);
    QCOMPARE(stateAt(vehicle, 900).motion->altitudeAboveHomeM, 50.0);
}

void TestFlightStore::linkIsLostWithoutPackets()
{
    VehicleData vehicle;
    vehicle.packets.append({.timestampUs = 1'000'000});
    vehicle.packets.append({.timestampUs = 11'000'000});
    QVERIFY(!stateAt(vehicle, 4'000'000).linkLost);
    QVERIFY(stateAt(vehicle, 4'000'001).linkLost);
    QVERIFY(!stateAt(vehicle, 11'000'000).linkLost);
}

QTEST_GUILESS_MAIN(TestFlightStore)
#include "tst_flight_store.moc"
