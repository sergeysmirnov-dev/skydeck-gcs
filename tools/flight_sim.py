# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later
"""Simulates a survey flight and saves it as a MAVLink telemetry log (.tlog).

The flight contains known problems, so tests can check that all of them are found.
The same arguments always produce the same file.
"""

import argparse
import math
import os
import struct
from dataclasses import dataclass
from datetime import datetime, timezone

os.environ["MAVLINK20"] = "1"
from pymavlink.dialects.v20 import ardupilotmega as mavlink  # noqa: E402

START_US = int(datetime(2026, 5, 12, 10, 30, tzinfo=timezone.utc).timestamp()) * 1_000_000
STEP_S = 0.25
DURATION_S = 1122

# Default start position of the ArduPilot simulator.
HOME_LAT_DEG = -35.3633
HOME_LON_DEG = 149.1652
HOME_ALTITUDE_M = 584.0
M_PER_DEG_LAT = 111_320.0
M_PER_DEG_LON = M_PER_DEG_LAT * math.cos(math.radians(HOME_LAT_DEG))

# Time in seconds, metres east and north of home, metres above home.
WAYPOINTS = [
    (0, 0, 0, 0), (45, 0, 0, 50), (123, -210, -100, 50),
    (263, 210, -100, 50), (276, 210, -60, 50), (416, -210, -60, 50), (429, -210, -20, 50),
    (480, -57, -20, 50), (510, 33, -20, 125), (530, 93, -20, 125), (560, 183, -20, 50),
    (569, 210, -20, 50), (582, 210, 20, 50), (722, -210, 20, 50), (735, -210, 60, 50),
    (875, 210, 60, 50), (888, 210, 100, 50), (936, 66, 100, 50),
    (1040, 0, 0, 50), (1122, 0, 0, 0),
]

# Planted problems, seconds from the start: first moment included, last one excluded.
GPS_LOST_S = (252, 258)
LINK_LOST_S = (700, 710)
LINK_WEAK_S = (820, 850)  # every third packet is lost
MODES = [(0, mavlink.COPTER_MODE_GUIDED), (45, mavlink.COPTER_MODE_AUTO), (936, mavlink.COPTER_MODE_RTL)]
STATUS_TEXTS = {
    254: (mavlink.MAV_SEVERITY_CRITICAL, b"EKF variance"),
    930: (mavlink.MAV_SEVERITY_WARNING, b"Battery 1 is low"),
}


@dataclass
class State:
    lat_deg: float
    lon_deg: float
    height_m: float
    speed_north_mps: float
    speed_east_mps: float
    climb_mps: float
    heading_deg: float
    battery_percent: float
    battery_v: float
    gps_lost: bool
    mode: int


def is_within(period, time_s):
    return period[0] <= time_s < period[1]


def state_at(time_s):
    gps_lost = is_within(GPS_LOST_S, time_s)
    # The autopilot keeps reporting the last known position until GPS returns.
    known_s = GPS_LOST_S[0] if gps_lost else time_s
    start, end = next(pair for pair in zip(WAYPOINTS, WAYPOINTS[1:]) if known_s <= pair[1][0])
    leg_s = end[0] - start[0]
    east, north, height = (a + (b - a) * (known_s - start[0]) / leg_s for a, b in zip(start[1:], end[1:]))
    speed_east, speed_north, climb = ((b - a) / leg_s for a, b in zip(start[1:], end[1:]))
    battery_percent = 100 - 82 * time_s / 930
    return State(
        lat_deg=HOME_LAT_DEG + north / M_PER_DEG_LAT,
        lon_deg=HOME_LON_DEG + east / M_PER_DEG_LON,
        height_m=height,
        speed_north_mps=speed_north,
        speed_east_mps=speed_east,
        climb_mps=climb,
        heading_deg=math.degrees(math.atan2(speed_east, speed_north)) % 360,
        battery_percent=battery_percent,
        battery_v=13.2 + 3.6 * battery_percent / 100,
        gps_lost=gps_lost,
        mode=next(mode for start_s, mode in reversed(MODES) if time_s >= start_s),
    )


def vehicle_messages(time_s):
    """Returns the messages that the vehicle sends at this moment."""
    state = state_at(time_s)
    boot_ms = int(time_s * 1000)
    lat, lon = round(state.lat_deg * 1e7), round(state.lon_deg * 1e7)
    altitude_mm = round((HOME_ALTITUDE_M + state.height_m) * 1000)
    ground_speed = math.hypot(state.speed_north_mps, state.speed_east_mps)
    yaw_rad = math.remainder(math.radians(state.heading_deg), math.tau)

    messages = [
        mavlink.MAVLink_attitude_message(boot_ms, 0.0, -0.02 * ground_speed, yaw_rad, 0.0, 0.0, 0.0),
        mavlink.MAVLink_global_position_int_message(
            boot_ms, lat, lon, altitude_mm, round(state.height_m * 1000),
            round(state.speed_north_mps * 100), round(state.speed_east_mps * 100),
            round(-state.climb_mps * 100), round(state.heading_deg * 100) % 36000),
    ]
    if time_s % 1 == 0:
        messages += [
            mavlink.MAVLink_heartbeat_message(
                mavlink.MAV_TYPE_QUADROTOR, mavlink.MAV_AUTOPILOT_ARDUPILOTMEGA,
                mavlink.MAV_MODE_FLAG_CUSTOM_MODE_ENABLED | mavlink.MAV_MODE_FLAG_SAFETY_ARMED,
                state.mode, mavlink.MAV_STATE_ACTIVE, 3),
            mavlink.MAVLink_gps_raw_int_message(
                boot_ms * 1000,
                mavlink.GPS_FIX_TYPE_NO_FIX if state.gps_lost else mavlink.GPS_FIX_TYPE_3D_FIX,
                lat, lon, altitude_mm,
                9999 if state.gps_lost else 80, 9999 if state.gps_lost else 120,
                round(ground_speed * 100), round(state.heading_deg * 100) % 36000,
                0 if state.gps_lost else 14),
            mavlink.MAVLink_vfr_hud_message(
                ground_speed, ground_speed, round(state.heading_deg) % 360, 45,
                HOME_ALTITUDE_M + state.height_m, state.climb_mps),
            mavlink.MAVLink_sys_status_message(
                0, 0, 0, 350, round(state.battery_v * 1000), 1500, round(state.battery_percent),
                0, 0, 0, 0, 0, 0),
        ]
    if time_s in STATUS_TEXTS:
        messages.append(mavlink.MAVLink_statustext_message(*STATUS_TEXTS[time_s]))
    return messages


def encode(sender, message):
    packet = message.pack(sender)
    sender.seq = (sender.seq + 1) % 256
    return packet


def write_tlog(path):
    vehicle = mavlink.MAVLink(None, srcSystem=1, srcComponent=mavlink.MAV_COMP_ID_AUTOPILOT1)
    # Real logs also contain the heartbeat of the ground station itself.
    station = mavlink.MAVLink(None, srcSystem=255, srcComponent=mavlink.MAV_COMP_ID_MISSIONPLANNER)

    count = 0
    sent = 0
    with open(path, "wb") as log:
        for step in range(int(DURATION_S / STEP_S) + 1):
            time_s = step * STEP_S
            packets = []
            if time_s % 1 == 0:
                heartbeat = mavlink.MAVLink_heartbeat_message(
                    mavlink.MAV_TYPE_GCS, mavlink.MAV_AUTOPILOT_INVALID, 0, 0, mavlink.MAV_STATE_ACTIVE, 3)
                packets.append(encode(station, heartbeat))
            for message in vehicle_messages(time_s):
                packet = encode(vehicle, message)
                sent += 1
                lost = is_within(LINK_LOST_S, time_s) or (is_within(LINK_WEAK_S, time_s) and sent % 3 == 0)
                # Lost packets still use up sequence numbers.
                if not lost:
                    packets.append(packet)
            for i, packet in enumerate(packets):
                # Each packet is preceded by its receive time: Unix microseconds, big-endian.
                log.write(struct.pack(">Q", START_US + int(time_s * 1_000_000) + i * 1000))
                log.write(packet)
            count += len(packets)
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("output", help="path of the .tlog file to create")
    path = parser.parse_args().output
    count = write_tlog(path)
    print(f"{path}: {count} messages, {DURATION_S} s, {os.path.getsize(path) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
