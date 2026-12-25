// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <mavlink/ardupilotmega/mavlink.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

namespace groundseen {

struct TlogStats {
    std::size_t messageCount = 0;
    std::size_t unknownMessageCount = 0; // part of messageCount, but not in our dialect
    std::size_t skippedByteCount = 0;
    std::size_t repairedTimestampCount = 0;
};

using TlogMessageHandler =
    std::function<void(std::int64_t timestampUs, const mavlink_message_t &message)>;

// Reads a telemetry log: every MAVLink packet is preceded by its receive time,
// 8 bytes of big-endian Unix microseconds.
// Messages of unknown types are passed on too: only their header is meaningful.
// Damaged parts are skipped and counted. Messages come in file order, from every
// system in the log, which usually includes the ground station itself.
TlogStats readTlog(std::span<const std::uint8_t> data, const TlogMessageHandler &onMessage);

} // namespace groundseen
