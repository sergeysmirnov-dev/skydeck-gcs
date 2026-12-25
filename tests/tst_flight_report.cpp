// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/flight_replay.h"
#include "models/flight_report.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {

// Number of pages, or -1 when the file is not a PDF.
int pageCount(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return -1;
    const QByteArray content = file.readAll();
    if (!content.startsWith("%PDF-") || !content.trimmed().endsWith("%%EOF"))
        return -1;
    return int(content.count("/Type /Page\n"));
}

} // namespace

class TestFlightReport : public QObject
{
    Q_OBJECT

private slots:
    void surveyFlightIsSaved();
    void emptyReportIsSaved();
    void manyEventsTakeMorePages();
    void oneEventLongerThanAPageDoesNotHang();
    void failureIsReported();
};

void TestFlightReport::surveyFlightIsSaved()
{
    QTemporaryDir folder;
    const QUrl file = QUrl::fromLocalFile(folder.filePath("report.pdf"));
    FlightReplay replay;
    QVERIFY(!replay.saveReport(file));

    replay.open(QUrl::fromLocalFile(QStringLiteral(GROUNDSEEN_TEST_DATA_DIR "/survey_flight.tlog")));
    QVERIFY(QTest::qWaitFor([&replay] { return !replay.isLoading(); }));
    QCOMPARE(replay.reportName(), "flight_2026-05-12_1030.pdf");
    QVERIFY(replay.saveReport(file));
    QVERIFY(pageCount(file.toLocalFile()) >= 1);
    QVERIFY(replay.errorText().isEmpty());

    QVERIFY(!replay.saveReport(QUrl::fromLocalFile(folder.filePath("missing/report.pdf"))));
    QVERIFY(!replay.errorText().isEmpty());
}

void TestFlightReport::emptyReportIsSaved()
{
    QTemporaryDir folder;
    const QString path = folder.filePath("report.pdf");
    QCOMPARE(writePdf({}, path), "");
    QCOMPARE(pageCount(path), 1);
}

void TestFlightReport::manyEventsTakeMorePages()
{
    QTemporaryDir folder;
    const QString path = folder.filePath("report.pdf");
    FlightReport report;
    for (int i = 0; i < 200; ++i)
        report.events.append({.timeS = double(i), .warning = true, .title = "GPS lost", .detail = "Detail"});
    QCOMPARE(writePdf(report, path), "");
    QVERIFY(pageCount(path) >= 5);
}

void TestFlightReport::oneEventLongerThanAPageDoesNotHang()
{
    QTemporaryDir folder;
    const QString path = folder.filePath("report.pdf");
    FlightReport report;
    report.events.append({.title = QString("word ").repeated(5'000)});
    QCOMPARE(writePdf(report, path), "");
    QVERIFY(pageCount(path) >= 1);
}

void TestFlightReport::failureIsReported()
{
    QTemporaryDir folder;
    QVERIFY(!writePdf({}, folder.filePath("missing/report.pdf")).isEmpty());
}

QTEST_MAIN(TestFlightReport)
#include "tst_flight_report.moc"
