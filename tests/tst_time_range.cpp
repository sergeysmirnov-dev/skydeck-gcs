// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/time_range.h"

#include <QTest>

using namespace groundseen;

class TestTimeRange : public QObject
{
    Q_OBJECT

private slots:
    void durationIsDifferenceOfEnds();
    void containsIncludesBothEnds();
    void clampKeepsTimestampInside();
    void unitedCoversGapBetweenRanges();
};

void TestTimeRange::durationIsDifferenceOfEnds()
{
    QCOMPARE(durationUs({1'000, 5'000}), 4'000);
    QCOMPARE(durationUs({1'000, 1'000}), 0);
}

void TestTimeRange::containsIncludesBothEnds()
{
    const TimeRange range{1'000, 5'000};
    QVERIFY(contains(range, 1'000));
    QVERIFY(contains(range, 5'000));
    QVERIFY(!contains(range, 999));
    QVERIFY(!contains(range, 5'001));
}

void TestTimeRange::clampKeepsTimestampInside()
{
    const TimeRange range{1'000, 5'000};
    QCOMPARE(clampTo(range, 0), 1'000);
    QCOMPARE(clampTo(range, 3'000), 3'000);
    QCOMPARE(clampTo(range, 9'000), 5'000);
}

void TestTimeRange::unitedCoversGapBetweenRanges()
{
    const TimeRange telemetry{1'000, 5'000};
    const TimeRange video{7'000, 9'000};
    const TimeRange expected{1'000, 9'000};
    QVERIFY(united(telemetry, video) == expected);
    QVERIFY(united(video, telemetry) == expected);
}

QTEST_GUILESS_MAIN(TestTimeRange)
#include "tst_time_range.moc"
