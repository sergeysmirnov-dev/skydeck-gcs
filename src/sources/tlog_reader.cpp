// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "sources/tlog_reader.h"

#include <optional>

namespace groundseen {

namespace {

constexpr std::size_t kTimestampSize = 8;
constexpr std::int64_t kYear2000Us = 946'684'800'000'000;
constexpr std::int64_t kYear2100Us = 4'102'444'800'000'000;

enum class FrameResult { Ok, Unknown, Damaged };

struct Frame {
    FrameResult result = FrameResult::Damaged;
    std::size_t size = 0;
};

std::int64_t readTimestampUs(std::span<const std::uint8_t> data)
{
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < kTimestampSize; ++i)
        value = (value << 8) | data[i];
    return static_cast<std::int64_t>(value);
}

bool isMagic(std::uint8_t byte)
{
    return byte == MAVLINK_STX || byte == MAVLINK_STX_MAVLINK1;
}

// Expects the packet to start at the first byte of data.
Frame parseFrame(std::span<const std::uint8_t> data, mavlink_message_t &message)
{
    if (data.empty() || !isMagic(data[0]))
        return {};

    mavlink_status_t status{};
    for (std::size_t i = 0; i < data.size(); ++i) {
        const auto framing =
            mavlink_frame_char_buffer(&message, &status, data[i], nullptr, nullptr);
        if (framing == MAVLINK_FRAMING_OK)
            return {FrameResult::Ok, i + 1};
        if (framing != MAVLINK_FRAMING_INCOMPLETE) {
            // The checksum depends on the message definition, so without one
            // the parser always reports a bad checksum.
            const bool known = mavlink_get_msg_entry(message.msgid) != nullptr;
            return {known ? FrameResult::Damaged : FrameResult::Unknown, i + 1};
        }
        if (status.parse_state == MAVLINK_PARSE_STATE_IDLE)
            return {};
    }
    return {};
}

bool isRecordBoundary(std::span<const std::uint8_t> data, std::size_t offset)
{
    return offset == data.size()
        || (offset + kTimestampSize < data.size() && isMagic(data[offset + kTimestampSize]));
}

bool isPlausible(std::int64_t timestampUs)
{
    return timestampUs >= kYear2000Us && timestampUs < kYear2100Us;
}

// The packet checksum does not cover the timestamp, so a damaged one is only
// visible next to its neighbours. Holds one message back to see the next time.
class TimestampFilter
{
public:
    TimestampFilter(const TlogMessageHandler &onMessage, TlogStats &stats)
        : m_onMessage(onMessage), m_stats(stats)
    {
    }

    void push(std::int64_t timestampUs, const mavlink_message_t &message)
    {
        deliverPending(timestampUs);
        m_pendingUs = timestampUs;
        m_pendingMessage = message;
    }

    void flush() { deliverPending(std::nullopt); }

private:
    void deliverPending(std::optional<std::int64_t> nextUs)
    {
        if (!m_pendingUs)
            return;
        const std::int64_t timestampUs = repaired(*m_pendingUs, nextUs);
        if (timestampUs != *m_pendingUs)
            ++m_stats.repairedTimestampCount;
        ++m_stats.messageCount;
        m_onMessage(timestampUs, m_pendingMessage);
        m_previousUs = timestampUs;
        m_pendingUs.reset();
    }

    std::int64_t repaired(std::int64_t timestampUs, std::optional<std::int64_t> nextUs) const
    {
        if (!isPlausible(timestampUs)) {
            if (m_previousUs && isPlausible(*m_previousUs))
                return *m_previousUs;
            if (nextUs && isPlausible(*nextUs))
                return *nextUs;
            return timestampUs;
        }
        // A real clock change also moves the following messages, so only
        // a single value that stands out from both sides is replaced.
        if (m_previousUs && nextUs && *m_previousUs <= *nextUs
            && (timestampUs < *m_previousUs || timestampUs > *nextUs)) {
            return *m_previousUs;
        }
        return timestampUs;
    }

    const TlogMessageHandler &m_onMessage;
    TlogStats &m_stats;
    std::optional<std::int64_t> m_previousUs;
    std::optional<std::int64_t> m_pendingUs;
    mavlink_message_t m_pendingMessage{};
};

} // namespace

TlogStats readTlog(std::span<const std::uint8_t> data, const TlogMessageHandler &onMessage)
{
    TlogStats stats;
    TimestampFilter filter(onMessage, stats);
    mavlink_message_t message{};
    std::size_t offset = 0;
    bool inSync = true;

    while (offset + kTimestampSize < data.size()) {
        const auto record = data.subspan(offset);
        const Frame frame = parseFrame(record.subspan(kTimestampSize), message);
        const std::size_t nextOffset = offset + kTimestampSize + frame.size;

        if (frame.result == FrameResult::Ok) {
            filter.push(readTimestampUs(record), message);
            offset = nextOffset;
            inSync = true;
        } else if (frame.result == FrameResult::Unknown && inSync
                   && isRecordBoundary(data, nextOffset)) {
            filter.push(readTimestampUs(record), message);
            ++stats.unknownMessageCount;
            offset = nextOffset;
        } else {
            // The length byte may be damaged too, so look for the next packet byte by byte.
            ++stats.skippedByteCount;
            ++offset;
            inSync = false;
        }
    }
    stats.skippedByteCount += data.size() - offset;
    filter.flush();
    return stats;
}

} // namespace groundseen
