// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mavlink/flight_mode.h"

#include <mavlink/ardupilotmega/mavlink.h>

namespace groundseen {

namespace {

const char *copterModeName(std::uint32_t mode)
{
    switch (mode) {
    case COPTER_MODE_STABILIZE:
        return "STABILIZE";
    case COPTER_MODE_ACRO:
        return "ACRO";
    case COPTER_MODE_ALT_HOLD:
        return "ALT_HOLD";
    case COPTER_MODE_AUTO:
        return "AUTO";
    case COPTER_MODE_GUIDED:
        return "GUIDED";
    case COPTER_MODE_LOITER:
        return "LOITER";
    case COPTER_MODE_RTL:
        return "RTL";
    case COPTER_MODE_CIRCLE:
        return "CIRCLE";
    case COPTER_MODE_LAND:
        return "LAND";
    case COPTER_MODE_DRIFT:
        return "DRIFT";
    case COPTER_MODE_SPORT:
        return "SPORT";
    case COPTER_MODE_FLIP:
        return "FLIP";
    case COPTER_MODE_AUTOTUNE:
        return "AUTOTUNE";
    case COPTER_MODE_POSHOLD:
        return "POSHOLD";
    case COPTER_MODE_BRAKE:
        return "BRAKE";
    case COPTER_MODE_THROW:
        return "THROW";
    case COPTER_MODE_AVOID_ADSB:
        return "AVOID_ADSB";
    case COPTER_MODE_GUIDED_NOGPS:
        return "GUIDED_NOGPS";
    case COPTER_MODE_SMART_RTL:
        return "SMART_RTL";
    case COPTER_MODE_FLOWHOLD:
        return "FLOWHOLD";
    case COPTER_MODE_FOLLOW:
        return "FOLLOW";
    case COPTER_MODE_ZIGZAG:
        return "ZIGZAG";
    case COPTER_MODE_SYSTEMID:
        return "SYSTEMID";
    case COPTER_MODE_AUTOROTATE:
        return "AUTOROTATE";
    case COPTER_MODE_AUTO_RTL:
        return "AUTO_RTL";
    case COPTER_MODE_TURTLE:
        return "TURTLE";
    default:
        return nullptr;
    }
}

const char *planeModeName(std::uint32_t mode)
{
    switch (mode) {
    case PLANE_MODE_MANUAL:
        return "MANUAL";
    case PLANE_MODE_CIRCLE:
        return "CIRCLE";
    case PLANE_MODE_STABILIZE:
        return "STABILIZE";
    case PLANE_MODE_TRAINING:
        return "TRAINING";
    case PLANE_MODE_ACRO:
        return "ACRO";
    case PLANE_MODE_FLY_BY_WIRE_A:
        return "FBWA";
    case PLANE_MODE_FLY_BY_WIRE_B:
        return "FBWB";
    case PLANE_MODE_CRUISE:
        return "CRUISE";
    case PLANE_MODE_AUTOTUNE:
        return "AUTOTUNE";
    case PLANE_MODE_AUTO:
        return "AUTO";
    case PLANE_MODE_RTL:
        return "RTL";
    case PLANE_MODE_LOITER:
        return "LOITER";
    case PLANE_MODE_TAKEOFF:
        return "TAKEOFF";
    case PLANE_MODE_AVOID_ADSB:
        return "AVOID_ADSB";
    case PLANE_MODE_GUIDED:
        return "GUIDED";
    case PLANE_MODE_INITIALIZING:
        return "INITIALIZING";
    case PLANE_MODE_QSTABILIZE:
        return "QSTABILIZE";
    case PLANE_MODE_QHOVER:
        return "QHOVER";
    case PLANE_MODE_QLOITER:
        return "QLOITER";
    case PLANE_MODE_QLAND:
        return "QLAND";
    case PLANE_MODE_QRTL:
        return "QRTL";
    case PLANE_MODE_QAUTOTUNE:
        return "QAUTOTUNE";
    case PLANE_MODE_QACRO:
        return "QACRO";
    case PLANE_MODE_THERMAL:
        return "THERMAL";
    case PLANE_MODE_LOITER_ALT_QLAND:
        return "LOITER_ALT_QLAND";
    case PLANE_MODE_AUTOLAND:
        return "AUTOLAND";
    default:
        return nullptr;
    }
}

const char *roverModeName(std::uint32_t mode)
{
    switch (mode) {
    case ROVER_MODE_MANUAL:
        return "MANUAL";
    case ROVER_MODE_ACRO:
        return "ACRO";
    case ROVER_MODE_STEERING:
        return "STEERING";
    case ROVER_MODE_HOLD:
        return "HOLD";
    case ROVER_MODE_LOITER:
        return "LOITER";
    case ROVER_MODE_FOLLOW:
        return "FOLLOW";
    case ROVER_MODE_SIMPLE:
        return "SIMPLE";
    case ROVER_MODE_DOCK:
        return "DOCK";
    case ROVER_MODE_CIRCLE:
        return "CIRCLE";
    case ROVER_MODE_AUTO:
        return "AUTO";
    case ROVER_MODE_RTL:
        return "RTL";
    case ROVER_MODE_SMART_RTL:
        return "SMART_RTL";
    case ROVER_MODE_GUIDED:
        return "GUIDED";
    case ROVER_MODE_INITIALIZING:
        return "INITIALIZING";
    default:
        return nullptr;
    }
}

const char *knownModeName(std::uint8_t vehicleType, std::uint32_t mode)
{
    switch (vehicleType) {
    case MAV_TYPE_QUADROTOR:
    case MAV_TYPE_COAXIAL:
    case MAV_TYPE_HELICOPTER:
    case MAV_TYPE_HEXAROTOR:
    case MAV_TYPE_OCTOROTOR:
    case MAV_TYPE_TRICOPTER:
    case MAV_TYPE_DODECAROTOR:
    case MAV_TYPE_DECAROTOR:
        return copterModeName(mode);
    case MAV_TYPE_FIXED_WING:
    case MAV_TYPE_VTOL_TAILSITTER_DUOROTOR:
    case MAV_TYPE_VTOL_TAILSITTER_QUADROTOR:
    case MAV_TYPE_VTOL_TILTROTOR:
    case MAV_TYPE_VTOL_FIXEDROTOR:
    case MAV_TYPE_VTOL_TAILSITTER:
    case MAV_TYPE_VTOL_TILTWING:
        return planeModeName(mode);
    case MAV_TYPE_GROUND_ROVER:
    case MAV_TYPE_SURFACE_BOAT:
        return roverModeName(mode);
    default:
        return nullptr;
    }
}

} // namespace

std::string flightModeName(std::uint8_t autopilot, std::uint8_t vehicleType, std::uint32_t customMode)
{
    if (autopilot == MAV_AUTOPILOT_ARDUPILOTMEGA) {
        if (const char *name = knownModeName(vehicleType, customMode))
            return name;
    }
    return "Mode " + std::to_string(customMode);
}

} // namespace groundseen
