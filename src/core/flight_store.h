// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/time_range.h"
#include "core/time_series.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace groundseen {

struct PositionSample {
    std::int64_t timestampUs = 0;
    double latitudeDeg = 0;
    double longitudeDeg = 0;
};

struct MotionSample {
    std::int64_t timestampUs = 0;
    double altitudeAboveHomeM = 0;
    double altitudeAboveSeaM = 0;
    double groundSpeedMps = 0;
    double climbMps = 0;
};

struct AttitudeSample {
    std::int64_t timestampUs = 0;
    double rollDeg = 0;
    double pitchDeg = 0;
    double headingDeg = 0; // 0 is north, always in [0, 360)
};

struct BatterySample {
    std::int64_t timestampUs = 0;
    std::optional<int> remainingPercent;
    std::optional<double> voltageV;
};

struct GpsSample {
    std::int64_t timestampUs = 0;
    bool hasFix = false;
    std::optional<int> satelliteCount;
};

// Sent once a second.
struct HeartbeatSample {
    std::int64_t timestampUs = 0;
    std::string modeName;
    bool armed = false;
};

enum class MessageLevel { Error, Warning, Info };

// Text that the autopilot sent to the operator.
struct MessageSample {
    std::int64_t timestampUs = 0;
    MessageLevel level = MessageLevel::Info;
    std::string text;
    int partGroup = 0; // long texts arrive in parts with the same non-zero number
};

// Every packet from the autopilot, including types we do not read.
struct PacketSample {
    std::int64_t timestampUs = 0;
    std::uint8_t sequence = 0; // grows by one with every packet sent
};

struct VehicleData {
    TimeSeries<PositionSample> positions;
    TimeSeries<MotionSample> motion;
    TimeSeries<AttitudeSample> attitudes;
    TimeSeries<BatterySample> batteries;
    TimeSeries<GpsSample> gps;
    TimeSeries<HeartbeatSample> heartbeats;
    TimeSeries<MessageSample> messages;
    TimeSeries<PacketSample> packets;

    // Empty when the vehicle sent nothing we understand.
    [[nodiscard]] std::optional<TimeRange> timeRange() const;
};

// All data of a flight, kept in memory. Vehicles are identified by MAVLink system id.
class FlightStore
{
public:
    [[nodiscard]] VehicleData &vehicle(std::uint32_t systemId) { return m_vehicles[systemId]; }
    [[nodiscard]] const std::map<std::uint32_t, VehicleData> &vehicles() const { return m_vehicles; }

    // The vehicle to show when there is only room for one: the one with the most
    // position data. Returns nullptr when the store is empty.
    [[nodiscard]] const VehicleData *mainVehicle() const;

private:
    std::map<std::uint32_t, VehicleData> m_vehicles;
};

} // namespace groundseen
