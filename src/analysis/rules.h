// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "analysis/flight_event.h"

#include <vector>

namespace groundseen {

// Finds one kind of event. A rule keeps no state between calls: for a live flight it
// simply runs again on the data received so far.
class AnalysisRule
{
public:
    virtual ~AnalysisRule() = default;
    [[nodiscard]] virtual std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const = 0;
};

// The charge is below the limit.
class LowBatteryRule : public AnalysisRule
{
public:
    explicit LowBatteryRule(int limitPercent) : m_limitPercent(limitPercent) {}
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;

private:
    int m_limitPercent;
};

// GPS had a fix and lost it. Waiting for the first fix is normal and not reported.
class GpsLostRule : public AnalysisRule
{
public:
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;
};

// Nothing arrived from the vehicle for longer than the link timeout.
class LinkLostRule : public AnalysisRule
{
public:
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;
};

// The autopilot reported an error. The same text sent again soon is one event.
class AutopilotErrorRule : public AnalysisRule
{
public:
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;
};

class ModeChangeRule : public AnalysisRule
{
public:
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;
};

// Higher above the takeoff point than the limit.
class HighAltitudeRule : public AnalysisRule
{
public:
    explicit HighAltitudeRule(double limitM) : m_limitM(limitM) {}
    std::vector<FlightEvent> findEvents(const VehicleData &vehicle) const override;

private:
    double m_limitM;
};

} // namespace groundseen
