// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mavlink/flight_mode.h"
#include "mavlink/message_decoder.h"

#include <QTest>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>

using namespace groundseen;

namespace {

constexpr std::int64_t kTimeUs = 1'778'581'800'000'000;
constexpr std::uint8_t kVehicleId = 1;

mavlink_message_t heartbeat(std::uint8_t systemId, std::uint8_t componentId)
{
    mavlink_message_t message{};
    mavlink_msg_heartbeat_pack(systemId, componentId, &message, MAV_TYPE_QUADROTOR,
                               MAV_AUTOPILOT_ARDUPILOTMEGA, MAV_MODE_FLAG_SAFETY_ARMED,
                               COPTER_MODE_RTL, MAV_STATE_ACTIVE);
    return message;
}

mavlink_message_t position(std::int32_t lat, std::int32_t lon)
{
    mavlink_message_t message{};
    mavlink_msg_global_position_int_pack(kVehicleId, MAV_COMP_ID_AUTOPILOT1, &message, 0, lat, lon,
                                         634'500, 50'500, 300, -400, -150, 0);
    return message;
}

mavlink_message_t attitude(float yawRad)
{
    mavlink_message_t message{};
    mavlink_msg_attitude_pack(kVehicleId, MAV_COMP_ID_AUTOPILOT1, &message, 0, 0.1f, -0.2f, yawRad,
                              0, 0, 0);
    return message;
}

mavlink_message_t battery(std::uint16_t voltageMv, std::int8_t remainingPercent)
{
    mavlink_message_t message{};
    mavlink_msg_sys_status_pack(kVehicleId, MAV_COMP_ID_AUTOPILOT1, &message, 0, 0, 0, 0, voltageMv,
                                0, remainingPercent, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    return message;
}

mavlink_message_t gps(std::uint8_t fixType, std::uint8_t satellites)
{
    mavlink_message_t message{};
    mavlink_msg_gps_raw_int_pack(kVehicleId, MAV_COMP_ID_AUTOPILOT1, &message, 0, fixType, 0, 0, 0,
                                 0, 0, 0, 0, satellites, 0, 0, 0, 0, 0, 0);
    return message;
}

mavlink_message_t statusText(std::uint8_t severity, const char *text, std::uint16_t id = 0,
                             std::uint8_t part = 0)
{
    char field[MAVLINK_MSG_STATUSTEXT_FIELD_TEXT_LEN] = {};
    std::copy_n(text, std::min(std::strlen(text), sizeof(field)), field);
    mavlink_message_t message{};
    mavlink_msg_statustext_pack(kVehicleId, MAV_COMP_ID_AUTOPILOT1, &message, severity, field, id, part);
    return message;
}

} // namespace

class TestMessageDecoder : public QObject
{
    Q_OBJECT

private slots:
    void heartbeatGivesModeAndArmedState();
    void positionIsConvertedToPlainUnits();
    void zeroPositionIsNotAPlace();
    void headingIsBetween0And360_data();
    void headingIsBetween0And360();
    void brokenAttitudeIsIgnored();
    void unknownBatteryValuesStayEmpty();
    void gpsNeeds3dFix();
    void textKeepsItsLevel();
    void longTextIsJoined();
    void everyAutopilotPacketIsCounted();
    void otherDevicesAreIgnored();
    void modeNameDependsOnVehicleType();
};

void TestMessageDecoder::heartbeatGivesModeAndArmedState()
{
    FlightStore store;
    decodeMessage(kTimeUs, heartbeat(kVehicleId, MAV_COMP_ID_AUTOPILOT1), store);
    const auto &samples = store.vehicle(kVehicleId).heartbeats.samples();
    QCOMPARE(samples.size(), 1u);
    QCOMPARE(samples[0].timestampUs, kTimeUs);
    QCOMPARE(samples[0].modeName, std::string("RTL"));
    QVERIFY(samples[0].armed);
}

void TestMessageDecoder::positionIsConvertedToPlainUnits()
{
    FlightStore store;
    decodeMessage(kTimeUs, position(-353'633'000, 1'491'652'000), store);
    const VehicleData &vehicle = store.vehicle(kVehicleId);
    QCOMPARE(vehicle.positions.samples().at(0).latitudeDeg, -35.3633);
    QCOMPARE(vehicle.positions.samples().at(0).longitudeDeg, 149.1652);
    const MotionSample motion = vehicle.motion.samples().at(0);
    QCOMPARE(motion.altitudeAboveHomeM, 50.5);
    QCOMPARE(motion.altitudeAboveSeaM, 634.5);
    QCOMPARE(motion.groundSpeedMps, 5.0);
    QCOMPARE(motion.climbMps, 1.5);
}

void TestMessageDecoder::zeroPositionIsNotAPlace()
{
    FlightStore store;
    decodeMessage(kTimeUs, position(0, 0), store);
    QVERIFY(store.vehicle(kVehicleId).positions.samples().empty());
    QCOMPARE(store.vehicle(kVehicleId).motion.samples().size(), 1u);
}

void TestMessageDecoder::headingIsBetween0And360_data()
{
    constexpr float pi = std::numbers::pi_v<float>;
    QTest::addColumn<float>("yawRad");
    QTest::addColumn<double>("expectedDeg");
    QTest::newRow("north") << 0.0f << 0.0;
    QTest::newRow("east") << pi / 2 << 90.0;
    QTest::newRow("west") << -pi / 2 << 270.0;
    QTest::newRow("just below north") << -1e-20f << 0.0;
}

void TestMessageDecoder::headingIsBetween0And360()
{
    QFETCH(float, yawRad);
    QFETCH(double, expectedDeg);
    FlightStore store;
    decodeMessage(kTimeUs, attitude(yawRad), store);
    const double headingDeg = store.vehicle(kVehicleId).attitudes.samples().at(0).headingDeg;
    QVERIFY(headingDeg >= 0 && headingDeg < 360);
    QVERIFY(std::abs(headingDeg - expectedDeg) < 1e-4);
}

void TestMessageDecoder::brokenAttitudeIsIgnored()
{
    FlightStore store;
    decodeMessage(kTimeUs, attitude(std::numeric_limits<float>::quiet_NaN()), store);
    QVERIFY(store.vehicle(kVehicleId).attitudes.samples().empty());
}

void TestMessageDecoder::unknownBatteryValuesStayEmpty()
{
    FlightStore store;
    decodeMessage(kTimeUs, battery(12'600, 87), store);
    decodeMessage(kTimeUs + 1, battery(std::numeric_limits<std::uint16_t>::max(), -1), store);
    const auto &samples = store.vehicle(kVehicleId).batteries.samples();
    QCOMPARE(samples.at(0).remainingPercent.value(), 87);
    QCOMPARE(samples.at(0).voltageV.value(), 12.6);
    QVERIFY(!samples.at(1).remainingPercent);
    QVERIFY(!samples.at(1).voltageV);
}

void TestMessageDecoder::gpsNeeds3dFix()
{
    FlightStore store;
    decodeMessage(kTimeUs, gps(GPS_FIX_TYPE_3D_FIX, 14), store);
    decodeMessage(kTimeUs + 1, gps(GPS_FIX_TYPE_2D_FIX, 255), store);
    const auto &samples = store.vehicle(kVehicleId).gps.samples();
    QVERIFY(samples.at(0).hasFix);
    QCOMPARE(samples.at(0).satelliteCount.value(), 14);
    QVERIFY(!samples.at(1).hasFix);
    QVERIFY(!samples.at(1).satelliteCount);
}

void TestMessageDecoder::textKeepsItsLevel()
{
    FlightStore store;
    decodeMessage(kTimeUs, statusText(MAV_SEVERITY_CRITICAL, "EKF variance"), store);
    decodeMessage(kTimeUs + 1, statusText(MAV_SEVERITY_WARNING, "Battery 1 is low"), store);
    decodeMessage(kTimeUs + 2, statusText(MAV_SEVERITY_INFO, "Reached waypoint"), store);
    const auto &samples = store.vehicle(kVehicleId).messages.samples();
    QCOMPARE(samples.size(), 3u);
    QCOMPARE(samples[0].text, std::string("EKF variance"));
    QVERIFY(samples[0].level == MessageLevel::Error);
    QVERIFY(samples[1].level == MessageLevel::Warning);
    QVERIFY(samples[2].level == MessageLevel::Info);
}

void TestMessageDecoder::longTextIsJoined()
{
    const std::string firstPart(50, 'a');
    FlightStore store;
    decodeMessage(kTimeUs, statusText(MAV_SEVERITY_ERROR, firstPart.c_str(), 7, 0), store);
    decodeMessage(kTimeUs + 1, statusText(MAV_SEVERITY_ERROR, "end", 7, 1), store);
    decodeMessage(kTimeUs + 2, statusText(MAV_SEVERITY_ERROR, "next", 8, 0), store);
    const auto &samples = store.vehicle(kVehicleId).messages.samples();
    QCOMPARE(samples.size(), 2u);
    QCOMPARE(samples[0].text, firstPart + "end");
    QCOMPARE(samples[1].text, std::string("next"));
}

void TestMessageDecoder::everyAutopilotPacketIsCounted()
{
    FlightStore store;
    mavlink_message_t message = heartbeat(kVehicleId, MAV_COMP_ID_AUTOPILOT1);
    message.msgid = 0xEEEEEE; // a type we do not know
    message.seq = 77;
    decodeMessage(kTimeUs, message, store);
    const auto &packets = store.vehicle(kVehicleId).packets.samples();
    QCOMPARE(packets.size(), 1u);
    QCOMPARE(int(packets[0].sequence), 77);
}

void TestMessageDecoder::otherDevicesAreIgnored()
{
    FlightStore store;
    decodeMessage(kTimeUs, heartbeat(255, MAV_COMP_ID_MISSIONPLANNER), store);
    decodeMessage(kTimeUs, heartbeat(kVehicleId, MAV_COMP_ID_CAMERA), store);
    QVERIFY(store.vehicles().empty());
}

void TestMessageDecoder::modeNameDependsOnVehicleType()
{
    constexpr std::uint8_t ardupilot = MAV_AUTOPILOT_ARDUPILOTMEGA;
    QCOMPARE(flightModeName(ardupilot, MAV_TYPE_HEXAROTOR, 5), std::string("LOITER"));
    QCOMPARE(flightModeName(ardupilot, MAV_TYPE_FIXED_WING, 5), std::string("FBWA"));
    QCOMPARE(flightModeName(ardupilot, MAV_TYPE_QUADROTOR, 99), std::string("Mode 99"));
    QCOMPARE(flightModeName(MAV_AUTOPILOT_PX4, MAV_TYPE_QUADROTOR, 5), std::string("Mode 5"));
}

QTEST_GUILESS_MAIN(TestMessageDecoder)
#include "tst_message_decoder.moc"
