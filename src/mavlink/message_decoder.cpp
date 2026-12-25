// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mavlink/message_decoder.h"

#include "mavlink/flight_mode.h"

#include <cmath>
#include <limits>
#include <numbers>

namespace groundseen {

namespace {

constexpr double kDegreesPerRadian = 180.0 / std::numbers::pi;

double headingDeg(double yawRad)
{
    const double degrees = std::fmod(yawRad * kDegreesPerRadian, 360.0);
    // Adding 360 to a tiny negative number gives exactly 360.
    const double heading = degrees < 0 ? degrees + 360.0 : degrees;
    return heading < 360.0 ? heading : 0.0;
}

void decodeHeartbeat(std::int64_t timestampUs, const mavlink_message_t &message, VehicleData &vehicle)
{
    mavlink_heartbeat_t data;
    mavlink_msg_heartbeat_decode(&message, &data);
    vehicle.heartbeats.append({
        .timestampUs = timestampUs,
        .modeName = flightModeName(data.autopilot, data.type, data.custom_mode),
        .armed = (data.base_mode & MAV_MODE_FLAG_SAFETY_ARMED) != 0,
    });
}

void decodePosition(std::int64_t timestampUs, const mavlink_message_t &message, VehicleData &vehicle)
{
    mavlink_global_position_int_t data;
    mavlink_msg_global_position_int_decode(&message, &data);
    vehicle.motion.append({
        .timestampUs = timestampUs,
        .altitudeAboveHomeM = data.relative_alt / 1000.0,
        .altitudeAboveSeaM = data.alt / 1000.0,
        .groundSpeedMps = std::hypot(data.vx, data.vy) / 100.0,
        .climbMps = -data.vz / 100.0,
    });
    // ArduPilot sends zeros until it knows where it is.
    if (data.lat != 0 || data.lon != 0) {
        vehicle.positions.append({
            .timestampUs = timestampUs,
            .latitudeDeg = data.lat / 1e7,
            .longitudeDeg = data.lon / 1e7,
        });
    }
}

void decodeAttitude(std::int64_t timestampUs, const mavlink_message_t &message, VehicleData &vehicle)
{
    mavlink_attitude_t data;
    mavlink_msg_attitude_decode(&message, &data);
    if (!std::isfinite(data.roll) || !std::isfinite(data.pitch) || !std::isfinite(data.yaw))
        return;
    vehicle.attitudes.append({
        .timestampUs = timestampUs,
        .rollDeg = data.roll * kDegreesPerRadian,
        .pitchDeg = data.pitch * kDegreesPerRadian,
        .headingDeg = headingDeg(data.yaw),
    });
}

void decodeBattery(std::int64_t timestampUs, const mavlink_message_t &message, VehicleData &vehicle)
{
    mavlink_sys_status_t data;
    mavlink_msg_sys_status_decode(&message, &data);
    BatterySample sample{.timestampUs = timestampUs};
    if (data.battery_remaining >= 0)
        sample.remainingPercent = data.battery_remaining;
    if (data.voltage_battery != std::numeric_limits<std::uint16_t>::max())
        sample.voltageV = data.voltage_battery / 1000.0;
    vehicle.batteries.append(sample);
}

void decodeGps(std::int64_t timestampUs, const mavlink_message_t &message, VehicleData &vehicle)
{
    mavlink_gps_raw_int_t data;
    mavlink_msg_gps_raw_int_decode(&message, &data);
    GpsSample sample{.timestampUs = timestampUs, .hasFix = data.fix_type >= GPS_FIX_TYPE_3D_FIX};
    if (data.satellites_visible != std::numeric_limits<std::uint8_t>::max())
        sample.satelliteCount = data.satellites_visible;
    vehicle.gps.append(sample);
}

} // namespace

void decodeMessage(std::int64_t timestampUs, const mavlink_message_t &message, FlightStore &store)
{
    if (message.compid != MAV_COMP_ID_AUTOPILOT1)
        return;

    // The store gets a vehicle only when there is something to put into it.
    switch (message.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT:
        decodeHeartbeat(timestampUs, message, store.vehicle(message.sysid));
        break;
    case MAVLINK_MSG_ID_GLOBAL_POSITION_INT:
        decodePosition(timestampUs, message, store.vehicle(message.sysid));
        break;
    case MAVLINK_MSG_ID_ATTITUDE:
        decodeAttitude(timestampUs, message, store.vehicle(message.sysid));
        break;
    case MAVLINK_MSG_ID_SYS_STATUS:
        decodeBattery(timestampUs, message, store.vehicle(message.sysid));
        break;
    case MAVLINK_MSG_ID_GPS_RAW_INT:
        decodeGps(timestampUs, message, store.vehicle(message.sysid));
        break;
    default:
        break;
    }
}

} // namespace groundseen
