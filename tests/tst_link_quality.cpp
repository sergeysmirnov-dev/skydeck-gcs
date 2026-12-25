// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link_quality.h"
#include "core/mode_spans.h"

#include <QTest>

#include <cmath>

using namespace groundseen;

namespace {

constexpr std::int64_t kSecondUs = 1'000'000;

void addPacket(VehicleData &vehicle, double timeS, int sequence)
{
    vehicle.packets.append({.timestampUs = std::int64_t(timeS * kSecondUs),
                            .sequence = static_cast<std::uint8_t>(sequence)});
}

double qualityAt(const VehicleData &vehicle, double timeS)
{
    return linkQualityPercent(vehicle, std::int64_t(timeS * kSecondUs)).value_or(-1);
}

} // namespace

class TestLinkQuality : public QObject
{
    Q_OBJECT

private slots:
    void allPacketsReceived();
    void lostPacketsAreCounted();
    void repeatedAndLatePacketsAreNotLosses();
    void onlyRecentPacketsMatter();
    void silenceHasNoQuality();
    void longSilenceIsAGap();
    void shortSilenceIsNotAGap();
    void modeLastsUntilTheNextOne();
};

void TestLinkQuality::allPacketsReceived()
{
    VehicleData vehicle;
    for (int i = 0; i < 40; ++i)
        addPacket(vehicle, i * 0.1, 240 + i); // the number wraps around on the way
    QCOMPARE(qualityAt(vehicle, 4), 100.0);
    QCOMPARE(qualityAt(vehicle, 0), 100.0);
}

void TestLinkQuality::lostPacketsAreCounted()
{
    VehicleData vehicle;
    for (int i = 0; i < 40; i += 2)
        addPacket(vehicle, i * 0.1, 240 + i);
    // 20 received and 19 lost between them.
    QVERIFY(std::abs(qualityAt(vehicle, 4) - 100.0 * 20 / 39) < 1e-9);
}

void TestLinkQuality::repeatedAndLatePacketsAreNotLosses()
{
    VehicleData vehicle;
    addPacket(vehicle, 0.0, 10);
    addPacket(vehicle, 0.1, 10);
    addPacket(vehicle, 0.2, 9);
    addPacket(vehicle, 0.3, 10);
    QCOMPARE(qualityAt(vehicle, 1), 100.0);
}

void TestLinkQuality::onlyRecentPacketsMatter()
{
    VehicleData vehicle;
    addPacket(vehicle, 0, 0);
    addPacket(vehicle, 1, 50);
    for (int i = 0; i < 10; ++i)
        addPacket(vehicle, 2 + i, 51 + i);
    QVERIFY(qualityAt(vehicle, 2) < 10);
    QCOMPARE(qualityAt(vehicle, 11), 100.0);
}

void TestLinkQuality::silenceHasNoQuality()
{
    VehicleData vehicle;
    QVERIFY(!linkQualityPercent(vehicle, 0));
    addPacket(vehicle, 1, 0);
    QVERIFY(!linkQualityPercent(vehicle, 0));
    QVERIFY(!linkQualityPercent(vehicle, 10 * kSecondUs));
}

void TestLinkQuality::longSilenceIsAGap()
{
    VehicleData vehicle;
    addPacket(vehicle, 1, 0);
    addPacket(vehicle, 2, 1);
    addPacket(vehicle, 12, 90);
    const std::vector<TimeRange> expected{{2 * kSecondUs, 12 * kSecondUs}};
    QVERIFY(linkGaps(vehicle) == expected);
}

void TestLinkQuality::shortSilenceIsNotAGap()
{
    VehicleData vehicle;
    QVERIFY(linkGaps(vehicle).empty());
    addPacket(vehicle, 1, 0);
    addPacket(vehicle, 4, 1);
    QVERIFY(linkGaps(vehicle).empty());
}

void TestLinkQuality::modeLastsUntilTheNextOne()
{
    VehicleData vehicle;
    QVERIFY(modeSpans(vehicle).empty());
    int second = 0;
    for (const char *mode : {"AUTO", "AUTO", "RTL", "RTL", "AUTO"})
        vehicle.heartbeats.append({.timestampUs = second++, .modeName = mode});
    const std::vector<ModeSpan> expected{{{0, 2}, "AUTO"}, {{2, 4}, "RTL"}, {{4, 4}, "AUTO"}};
    QVERIFY(modeSpans(vehicle) == expected);
}

QTEST_GUILESS_MAIN(TestLinkQuality)
#include "tst_link_quality.moc"
