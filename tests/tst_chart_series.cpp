// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/chart_series.h"

#include <QTest>

#include <algorithm>

using namespace groundseen;

class TestChartSeries : public QObject
{
    Q_OBJECT

private slots:
    void shortSeriesIsUnchanged();
    void thinningKeepsPeaksAndEnds();
    void samplesAtTheSameMomentAreHandled();
    void axisMaximumIsRound();
    void timeMarksAreRoundAndNotTooMany();
};

void TestChartSeries::shortSeriesIsUnchanged()
{
    const std::vector<ChartPoint> points{{0, 1}, {1, 5}, {2, 3}};
    QVERIFY(thinnedOut(points, 10) == points);
    QVERIFY(thinnedOut({}, 10).empty());
}

void TestChartSeries::thinningKeepsPeaksAndEnds()
{
    std::vector<ChartPoint> points;
    for (int i = 0; i < 10'000; ++i)
        points.push_back({double(i), 50});
    points[4'321].value = 125;
    points[7'777].value = -3;

    const auto result = thinnedOut(points, 100);
    QVERIFY(result.size() <= 202);
    QVERIFY(result.front() == points.front());
    QVERIFY(result.back() == points.back());
    QVERIFY(std::ranges::find(result, points[4'321]) != result.end());
    QVERIFY(std::ranges::find(result, points[7'777]) != result.end());
    QVERIFY(std::ranges::is_sorted(result, {}, &ChartPoint::timeS));
}

void TestChartSeries::samplesAtTheSameMomentAreHandled()
{
    const std::vector<ChartPoint> points(1'000, ChartPoint{5, 7});
    const auto result = thinnedOut(points, 10);
    QVERIFY(!result.empty());
    QVERIFY(result.size() <= 22);
}

void TestChartSeries::axisMaximumIsRound()
{
    QCOMPARE(roundAxisMaximum(-5), 1.0);
    QCOMPARE(roundAxisMaximum(4.2), 5.0);
    QCOMPARE(roundAxisMaximum(100), 100.0);
    QCOMPARE(roundAxisMaximum(125), 150.0);
    QCOMPARE(roundAxisMaximum(700), 750.0);
    QCOMPARE(roundAxisMaximum(800), 1000.0);
}

void TestChartSeries::timeMarksAreRoundAndNotTooMany()
{
    QCOMPARE(timeMarkStepS(8, 10), 1.0);
    QCOMPARE(timeMarkStepS(1'122, 10), 120.0);
    QCOMPARE(timeMarkStepS(1'200, 10), 120.0);
    QCOMPARE(timeMarkStepS(12'000, 10), 1'800.0);
    QCOMPARE(timeMarkStepS(100'000, 10), 10'800.0);
}

QTEST_GUILESS_MAIN(TestChartSeries)
#include "tst_chart_series.moc"
