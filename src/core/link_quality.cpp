// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link_quality.h"

#include <algorithm>

namespace groundseen {

namespace {

constexpr std::int64_t kWindowUs = 5'000'000;
constexpr std::int64_t kMaxReorderingUs = 1'000'000;

int lostBetween(const PacketSample &previous, const PacketSample &next)
{
    // Packet numbers are one byte long and wrap around.
    const auto step = static_cast<std::uint8_t>(next.sequence - previous.sequence);
    if (step == 0)
        return 0; // the same packet, received over a second link
    // A big step within a moment is a late packet, not hundreds of lost ones.
    if (step >= 128 && next.timestampUs - previous.timestampUs < kMaxReorderingUs)
        return 0;
    return step - 1;
}

} // namespace

std::optional<double> linkQualityPercent(const VehicleData &vehicle, std::int64_t timestampUs)
{
    const auto &packets = vehicle.packets.samples();
    const auto isEarlier = [](std::int64_t value, const PacketSample &packet) {
        return value < packet.timestampUs;
    };
    const auto last = std::upper_bound(packets.begin(), packets.end(), timestampUs, isEarlier);
    const auto first = std::upper_bound(packets.begin(), last, timestampUs - kWindowUs, isEarlier);
    if (first == last)
        return std::nullopt;

    int lost = 0;
    for (auto packet = first; packet != last; ++packet) {
        if (packet != packets.begin())
            lost += lostBetween(*std::prev(packet), *packet);
    }
    const auto received = double(last - first);
    return 100.0 * received / (received + lost);
}

std::vector<TimeRange> linkGaps(const VehicleData &vehicle)
{
    std::vector<TimeRange> gaps;
    const PacketSample *previous = nullptr;
    for (const PacketSample &packet : vehicle.packets.samples()) {
        if (previous && packet.timestampUs - previous->timestampUs > kLinkTimeoutUs)
            gaps.push_back({previous->timestampUs, packet.timestampUs});
        previous = &packet;
    }
    return gaps;
}

} // namespace groundseen
