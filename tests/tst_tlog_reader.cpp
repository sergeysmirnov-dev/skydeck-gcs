// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "sources/tlog_reader.h"

#include <QFile>
#include <QTest>

#include <vector>

using namespace groundseen;

namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::int64_t kStartUs = 1'778'581'800'000'000; // 2026-05-12 10:30 UTC
constexpr std::int64_t kSecondUs = 1'000'000;
constexpr std::uint8_t kVehicleId = 1;
constexpr std::uint8_t kGroundStationId = 255;

struct Received {
    std::int64_t timestampUs;
    std::uint32_t systemId;
    std::uint32_t messageId;
};

struct ReadResult {
    TlogStats stats;
    std::vector<Received> messages;
};

ReadResult read(const Bytes &data)
{
    ReadResult result;
    result.stats = readTlog(data, [&](std::int64_t timestampUs, const mavlink_message_t &message) {
        result.messages.push_back({timestampUs, message.sysid, message.msgid});
    });
    return result;
}

Bytes timestampBytes(std::int64_t timestampUs)
{
    Bytes bytes;
    for (int shift = 56; shift >= 0; shift -= 8)
        bytes.push_back(static_cast<std::uint8_t>(timestampUs >> shift));
    return bytes;
}

Bytes packetBytes(const mavlink_message_t &message)
{
    Bytes bytes(MAVLINK_MAX_PACKET_LEN);
    bytes.resize(mavlink_msg_to_send_buffer(bytes.data(), &message));
    return bytes;
}

Bytes heartbeatPacket(std::uint8_t systemId = kVehicleId, bool mavlink1 = false)
{
    mavlink_status_t status{};
    if (mavlink1)
        status.flags |= MAVLINK_STATUS_FLAG_OUT_MAVLINK1;
    mavlink_message_t message{};
    mavlink_msg_heartbeat_pack_status(systemId, 1, &status, &message, MAV_TYPE_QUADROTOR,
                                      MAV_AUTOPILOT_ARDUPILOTMEGA, 0, 3, MAV_STATE_ACTIVE);
    return packetBytes(message);
}

void append(Bytes &log, const Bytes &bytes)
{
    log.insert(log.end(), bytes.begin(), bytes.end());
}

void appendRecord(Bytes &log, std::int64_t timestampUs, const Bytes &packet = heartbeatPacket())
{
    append(log, timestampBytes(timestampUs));
    append(log, packet);
}

Bytes logOfHeartbeats(int count)
{
    Bytes log;
    for (int i = 0; i < count; ++i)
        appendRecord(log, kStartUs + i * kSecondUs);
    return log;
}

const std::size_t kRecordSize = 8 + heartbeatPacket().size();

Bytes surveyFlight()
{
    QFile file(QStringLiteral(GROUNDSEEN_TEST_DATA_DIR "/survey_flight.tlog"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray content = file.readAll();
    return Bytes(content.begin(), content.end());
}

} // namespace

class TestTlogReader : public QObject
{
    Q_OBJECT

private slots:
    void readsMessagesWithTheirTime();
    void readsBothProtocolVersions();
    void readsSignedPacket();
    void emptyLogHasNoMessages();
    void truncatedLogKeepsCompleteMessages();
    void damagedPacketIsSkipped();
    void damagedLengthDoesNotLoseNextPacket();
    void garbageBetweenPacketsIsSkipped();
    void unknownMessageIsCounted();
    void damagedTimestampIsReplaced_data();
    void damagedTimestampIsReplaced();
    void clockChangeIsKept();
    void readsSurveyFlight();
    void survivesDamagedSurveyFlight();
};

void TestTlogReader::readsMessagesWithTheirTime()
{
    Bytes log;
    appendRecord(log, kStartUs, heartbeatPacket(kVehicleId));
    appendRecord(log, kStartUs + kSecondUs, heartbeatPacket(kGroundStationId));

    const auto [stats, messages] = read(log);
    QCOMPARE(messages.size(), 2u);
    QCOMPARE(messages[0].timestampUs, kStartUs);
    QCOMPARE(messages[0].systemId, std::uint32_t{kVehicleId});
    QCOMPARE(messages[0].messageId, std::uint32_t{MAVLINK_MSG_ID_HEARTBEAT});
    QCOMPARE(messages[1].timestampUs, kStartUs + kSecondUs);
    QCOMPARE(messages[1].systemId, std::uint32_t{kGroundStationId});
    QCOMPARE(stats.messageCount, 2u);
    QCOMPARE(stats.skippedByteCount, 0u);
    QCOMPARE(stats.repairedTimestampCount, 0u);
}

void TestTlogReader::readsBothProtocolVersions()
{
    const Bytes oldPacket = heartbeatPacket(kVehicleId, true);
    QCOMPARE(oldPacket[0], std::uint8_t{MAVLINK_STX_MAVLINK1});

    Bytes log;
    appendRecord(log, kStartUs, oldPacket);
    appendRecord(log, kStartUs + kSecondUs);
    QCOMPARE(read(log).stats.messageCount, 2u);
    QCOMPARE(read(log).stats.skippedByteCount, 0u);
}

void TestTlogReader::readsSignedPacket()
{
    mavlink_signing_t signing{};
    signing.flags = MAVLINK_SIGNING_FLAG_SIGN_OUTGOING;
    mavlink_status_t status{};
    status.signing = &signing;
    mavlink_message_t message{};
    mavlink_msg_heartbeat_pack_status(kVehicleId, 1, &status, &message, MAV_TYPE_QUADROTOR,
                                      MAV_AUTOPILOT_ARDUPILOTMEGA, 0, 3, MAV_STATE_ACTIVE);
    const Bytes packet = packetBytes(message);
    QCOMPARE(packet.size(), heartbeatPacket().size() + MAVLINK_SIGNATURE_BLOCK_LEN);

    Bytes log;
    appendRecord(log, kStartUs, packet);
    appendRecord(log, kStartUs + kSecondUs);
    QCOMPARE(read(log).stats.messageCount, 2u);
    QCOMPARE(read(log).stats.skippedByteCount, 0u);
}

void TestTlogReader::emptyLogHasNoMessages()
{
    QCOMPARE(read({}).stats.messageCount, 0u);
}

void TestTlogReader::truncatedLogKeepsCompleteMessages()
{
    const Bytes log = logOfHeartbeats(3);
    for (std::size_t size = 0; size <= log.size(); ++size) {
        const auto stats = read(Bytes(log.begin(), log.begin() + std::ptrdiff_t(size))).stats;
        QCOMPARE(stats.messageCount, size / kRecordSize);
        QCOMPARE(stats.skippedByteCount, size % kRecordSize);
    }
}

void TestTlogReader::damagedPacketIsSkipped()
{
    Bytes log = logOfHeartbeats(3);
    log[2 * kRecordSize - 5] ^= 0xFF; // payload of the second packet

    const auto [stats, messages] = read(log);
    QCOMPARE(messages.size(), 2u);
    QCOMPARE(messages[1].timestampUs, kStartUs + 2 * kSecondUs);
    QCOMPARE(stats.skippedByteCount, kRecordSize);
}

void TestTlogReader::damagedLengthDoesNotLoseNextPacket()
{
    Bytes log = logOfHeartbeats(3);
    log[kRecordSize + 9] = 0xFF; // now claims to be longer than the rest of the log

    const auto [stats, messages] = read(log);
    QCOMPARE(messages.size(), 2u);
    QCOMPARE(messages[1].timestampUs, kStartUs + 2 * kSecondUs);
    QCOMPARE(stats.skippedByteCount, kRecordSize);
}

void TestTlogReader::garbageBetweenPacketsIsSkipped()
{
    const Bytes garbage{0xFD, 0x00, 0xFE, 0x12, 0xFD, 0xFD, 0x34};
    Bytes log = logOfHeartbeats(1);
    append(log, garbage);
    appendRecord(log, kStartUs + kSecondUs);

    const auto [stats, messages] = read(log);
    QCOMPARE(messages.size(), 2u);
    QCOMPARE(messages[1].timestampUs, kStartUs + kSecondUs);
    QCOMPARE(stats.skippedByteCount, garbage.size());
}

void TestTlogReader::unknownMessageIsCounted()
{
    Bytes unknown = heartbeatPacket();
    unknown[7] = unknown[8] = unknown[9] = 0xEE; // message id
    QVERIFY(mavlink_get_msg_entry(0xEEEEEE) == nullptr);

    Bytes log = logOfHeartbeats(1);
    appendRecord(log, kStartUs + kSecondUs, unknown);
    appendRecord(log, kStartUs + 2 * kSecondUs);

    const auto [stats, messages] = read(log);
    QCOMPARE(stats.messageCount, 3u);
    QCOMPARE(messages[1].messageId, 0xEEEEEEu);
    QCOMPARE(stats.unknownMessageCount, 1u);
    QCOMPARE(stats.skippedByteCount, 0u);
}

void TestTlogReader::damagedTimestampIsReplaced_data()
{
    constexpr std::int64_t dayUs = 86'400 * kSecondUs;
    QTest::addColumn<int>("index");
    QTest::addColumn<qint64>("damagedUs");
    QTest::addColumn<qint64>("expectedUs");
    QTest::newRow("first, zero") << 0 << qint64{0} << qint64{kStartUs + kSecondUs};
    QTest::newRow("middle, too early") << 1 << qint64{kStartUs - dayUs} << qint64{kStartUs};
    QTest::newRow("middle, too late") << 1 << qint64{kStartUs + dayUs} << qint64{kStartUs};
    QTest::newRow("last, negative") << 2 << qint64{-1} << qint64{kStartUs + kSecondUs};
}

void TestTlogReader::damagedTimestampIsReplaced()
{
    QFETCH(int, index);
    QFETCH(qint64, damagedUs);
    QFETCH(qint64, expectedUs);

    Bytes log;
    for (int i = 0; i < 3; ++i)
        appendRecord(log, i == index ? damagedUs : kStartUs + i * kSecondUs);

    const auto [stats, messages] = read(log);
    QCOMPARE(messages.size(), 3u);
    QCOMPARE(messages[std::size_t(index)].timestampUs, expectedUs);
    QCOMPARE(stats.repairedTimestampCount, 1u);
}

void TestTlogReader::clockChangeIsKept()
{
    constexpr std::int64_t hourUs = 3'600 * kSecondUs;
    for (const std::int64_t shiftUs : {hourUs, -hourUs}) {
        Bytes log = logOfHeartbeats(2);
        appendRecord(log, kStartUs + shiftUs);
        appendRecord(log, kStartUs + shiftUs + kSecondUs);

        const auto [stats, messages] = read(log);
        QCOMPARE(stats.repairedTimestampCount, 0u);
        QCOMPARE(messages[2].timestampUs, kStartUs + shiftUs);
    }
}

// The log is written by tools/flight_sim.py, which breaks the link from 700 s to 710 s.
void TestTlogReader::readsSurveyFlight()
{
    const Bytes log = surveyFlight();
    QVERIFY(!log.empty());

    const auto [stats, messages] = read(log);
    QCOMPARE(stats.messageCount, 14'355u);
    QCOMPARE(stats.unknownMessageCount, 0u);
    QCOMPARE(stats.skippedByteCount, 0u);
    QCOMPARE(stats.repairedTimestampCount, 0u);
    QCOMPARE(messages.front().timestampUs, kStartUs);

    bool groundStationHeard = false;
    for (const Received &message : messages) {
        const std::int64_t elapsedUs = message.timestampUs - kStartUs;
        if (elapsedUs > 701 * kSecondUs && elapsedUs < 709 * kSecondUs) {
            QCOMPARE(message.systemId, std::uint32_t{kGroundStationId});
            groundStationHeard = true;
        }
    }
    QVERIFY(groundStationHeard);
}

void TestTlogReader::survivesDamagedSurveyFlight()
{
    Bytes log = surveyFlight();
    QVERIFY(!log.empty());
    const std::size_t originalCount = read(log).stats.messageCount;

    std::size_t damagedBytes = 0;
    for (std::size_t i = 500; i < log.size(); i += 997) {
        log[i] ^= 0x5A;
        ++damagedBytes;
    }

    // One damaged byte can cost at most the packet it belongs to.
    const auto stats = read(log).stats;
    QVERIFY(stats.messageCount < originalCount);
    QVERIFY(stats.messageCount + damagedBytes >= originalCount);
    QVERIFY(stats.skippedByteCount > 0);
}

QTEST_GUILESS_MAIN(TestTlogReader)
#include "tst_tlog_reader.moc"
