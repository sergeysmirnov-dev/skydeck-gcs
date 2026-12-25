// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/flight_report.h"

#include <QCoreApplication>
#include <QLineF>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace groundseen;

namespace {

constexpr int kDotsPerInch = 300;
constexpr double kMarginMm = 15;
constexpr double kFooterMm = 10;

const QColor kTextColor(0x20, 0x24, 0x2a);
const QColor kMutedColor(0x68, 0x70, 0x7a);
const QColor kLineColor(0xc8, 0xcd, 0xd3);
const QColor kTrackColor(0x17, 0x69, 0xc4);
const QColor kWarningColor(0xc4, 0x62, 0x00);

QString tr(const char *text)
{
    return QCoreApplication::translate("FlightReport", text);
}

constexpr double mm(double value)
{
    return value * kDotsPerInch / 25.4;
}

constexpr double kMarkRadius = mm(2.2);

QString clockText(double seconds)
{
    const auto whole = qint64(seconds);
    const QString minutesAndSeconds = QStringLiteral("%1:%2")
        .arg(whole / 60 % 60, whole >= 3600 ? 2 : 1, 10, QLatin1Char('0'))
        .arg(whole % 60, 2, 10, QLatin1Char('0'));
    return whole >= 3600 ? QStringLiteral("%1:%2").arg(whole / 3600).arg(minutesAndSeconds)
                         : minutesAndSeconds;
}

QString distanceText(double meters)
{
    return meters < 1000 ? tr("%1 m").arg(meters, 0, 'f', 0) : tr("%1 km").arg(meters / 1000, 0, 'f', 1);
}

// Draws from top to bottom and starts a new page when the next part does not fit.
class ReportPainter
{
public:
    ReportPainter(QPdfWriter &writer, const FlightReport &report)
        : m_writer(writer), m_report(report), m_painter(&writer)
    {
    }

    bool isActive() const { return m_painter.isActive(); }

    bool draw()
    {
        drawFooter();
        drawHeading();
        drawFacts();
        drawTrack();
        drawAltitude();
        drawEvents();
        return m_painter.end();
    }

private:
    double pageWidth() const { return m_writer.width(); }
    double pageBottom() const { return m_writer.height() - mm(kFooterMm); }

    void setFont(double points, const QColor &color, bool bold = false)
    {
        QFont font = m_painter.font();
        font.setPointSizeF(points);
        font.setBold(bold);
        m_painter.setFont(font);
        m_painter.setPen(color);
    }

    double textHeight(const QString &text, double width) const
    {
        return m_painter.boundingRect(QRectF(0, 0, width, mm(200)), Qt::TextWordWrap, text).height();
    }

    void ensureSpace(double height)
    {
        if (m_y + height <= pageBottom())
            return;
        m_writer.newPage();
        ++m_page;
        m_y = 0;
        drawFooter();
    }

    void drawFooter()
    {
        setFont(8, kMutedColor);
        const QRectF area(0, m_writer.height() - mm(6), pageWidth(), mm(6));
        m_painter.drawText(area, Qt::AlignLeft | Qt::AlignBottom,
                           tr("%1 %2, from %3").arg(QCoreApplication::applicationName(),
                                                    QCoreApplication::applicationVersion(),
                                                    m_report.logName));
        m_painter.drawText(area, Qt::AlignRight | Qt::AlignBottom, tr("Page %1").arg(m_page));
    }

    void drawSectionTitle(const QString &title, double spaceForContent)
    {
        ensureSpace(mm(14) + spaceForContent);
        m_y += mm(6);
        setFont(12, kTextColor, true);
        m_painter.drawText(QRectF(0, m_y, pageWidth(), mm(7)), Qt::AlignLeft | Qt::AlignVCenter, title);
        m_y += mm(8);
    }

    void drawHeading()
    {
        setFont(20, kTextColor, true);
        m_painter.drawText(QRectF(0, m_y, pageWidth(), mm(10)), Qt::AlignLeft | Qt::AlignVCenter,
                           tr("Flight report"));
        m_y += mm(11);
        setFont(12, kMutedColor);
        m_painter.drawText(QRectF(0, m_y, pageWidth(), mm(6)), Qt::AlignLeft | Qt::AlignVCenter,
                           m_report.title);
        m_y += mm(10);
    }

    void drawFacts()
    {
        const FlightSummary &summary = m_report.summary;
        const QString unknown = QStringLiteral("–");
        const auto warnings = std::ranges::count_if(m_report.events, &EventItem::warning);
        const QList<std::pair<QString, QString>> facts{
            {tr("Duration"), clockText(m_report.durationS)},
            {tr("Distance"), distanceText(summary.distanceM)},
            {tr("Highest above takeoff point"),
             summary.maxAltitudeAboveHomeM ? tr("%1 m").arg(*summary.maxAltitudeAboveHomeM, 0, 'f', 0) : unknown},
            {tr("Highest speed"),
             summary.maxGroundSpeedMps ? tr("%1 m/s").arg(*summary.maxGroundSpeedMps, 0, 'f', 1) : unknown},
            {tr("Battery"), summary.batteryStartPercent && summary.batteryEndPercent
                 ? tr("%1% to %2%").arg(*summary.batteryStartPercent).arg(*summary.batteryEndPercent)
                 : unknown},
            {tr("Warnings"), QString::number(warnings)},
            // For a flight register, filled in by hand.
            {tr("Operator"), QString()},
            {tr("Aircraft"), QString()},
        };

        const double columnWidth = pageWidth() / 2;
        const double rowHeight = mm(7);
        for (qsizetype i = 0; i < facts.size(); ++i) {
            const double x = i % 2 == 0 ? 0 : columnWidth;
            const double y = m_y + double(i / 2) * rowHeight;
            const QRectF nameArea(x, y, mm(48), rowHeight);
            const QRectF valueArea(x + mm(50), y, columnWidth - mm(55), rowHeight);
            setFont(10, kMutedColor);
            m_painter.drawText(nameArea, Qt::AlignLeft | Qt::AlignVCenter, facts[i].first);
            if (facts[i].second.isEmpty()) {
                m_painter.setPen(QPen(kLineColor, mm(0.2)));
                m_painter.drawLine(valueArea.bottomLeft() - QPointF(0, mm(1.5)),
                                   valueArea.bottomRight() - QPointF(0, mm(1.5)));
            } else {
                setFont(10, kTextColor, true);
                m_painter.drawText(valueArea, Qt::AlignLeft | Qt::AlignVCenter, facts[i].second);
            }
        }
        m_y += double((facts.size() + 1) / 2) * rowHeight;

        if (m_report.skippedBytes > 0) {
            setFont(9, kWarningColor);
            m_painter.drawText(QRectF(0, m_y, pageWidth(), rowHeight), Qt::AlignLeft | Qt::AlignVCenter,
                               tr("Part of the log was damaged and skipped: %1 KB. Events may be missing.")
                                   .arg(std::ceil(m_report.skippedBytes / 1024)));
            m_y += rowHeight;
        }
    }

    void drawMark(const QPointF &center, qsizetype number, bool warning)
    {
        const double radius = kMarkRadius;
        m_painter.setPen(QPen(Qt::white, mm(0.3)));
        m_painter.setBrush(warning ? kWarningColor : kMutedColor);
        m_painter.drawEllipse(center, radius, radius);
        m_painter.setBrush(Qt::NoBrush);
        setFont(7, Qt::white, true);
        m_painter.drawText(QRectF(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius),
                           Qt::AlignCenter, QString::number(number));
    }

    void drawTrack()
    {
        const double height = mm(75);
        drawSectionTitle(tr("Track, north is up"), height);
        const QRectF frame(0, m_y, pageWidth(), height);
        m_painter.setPen(QPen(kLineColor, mm(0.2)));
        m_painter.drawRect(frame);
        m_y += height;
        if (m_report.track.isEmpty()) {
            setFont(10, kMutedColor);
            m_painter.drawText(frame, Qt::AlignCenter, tr("The log has no positions."));
            return;
        }

        // Metres east and north of the first point. Exact enough for one flight.
        const QGeoCoordinate origin = m_report.track.first();
        const double metersPerDegree = 6'371'000 * std::numbers::pi / 180;
        const double eastScale = std::cos(origin.latitude() * std::numbers::pi / 180);
        const auto metersOf = [&](const QGeoCoordinate &coordinate) {
            // Crossing the 180th meridian must not send the line around the world.
            const double longitude = std::remainder(coordinate.longitude() - origin.longitude(), 360.0);
            return QPointF(longitude * metersPerDegree * eastScale,
                           -(coordinate.latitude() - origin.latitude()) * metersPerDegree);
        };
        QPolygonF line;
        for (const QGeoCoordinate &coordinate : m_report.track)
            line.append(metersOf(coordinate));

        const QRectF bounds = line.boundingRect();
        const QRectF inside = frame.adjusted(mm(6), mm(6), -mm(6), -mm(12));
        const double scale = std::min(inside.width() / std::max(bounds.width(), 10.0),
                                      inside.height() / std::max(bounds.height(), 10.0));
        const auto toPage = [&](const QPointF &meters) {
            return inside.center() + (meters - bounds.center()) * scale;
        };
        for (QPointF &point : line)
            point = toPage(point);
        m_painter.setPen(QPen(kTrackColor, mm(0.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        m_painter.drawPolyline(line);

        QList<QPointF> marks;
        for (qsizetype i = 0; i < m_report.events.size(); ++i) {
            const EventItem &event = m_report.events[i];
            if (!event.coordinate.isValid())
                continue;
            QPointF center = toPage(metersOf(event.coordinate));
            // Marks at the same place stand side by side, as far as the frame allows.
            const auto isTaken = [&](const QPointF &mark) {
                return QLineF(mark, center).length() < 1.9 * kMarkRadius;
            };
            while (std::ranges::any_of(marks, isTaken) && center.x() < frame.right() - 3 * kMarkRadius)
                center.rx() += kMarkRadius / 2;
            marks.append(center);
            drawMark(center, i + 1, event.warning);
        }
        drawScaleBar(frame, scale);
    }

    void drawScaleBar(const QRectF &frame, double dotsPerMeter)
    {
        const double wantedM = frame.width() / 5 / dotsPerMeter;
        const double power = std::pow(10, std::floor(std::log10(wantedM)));
        const double lengthM = wantedM >= 5 * power ? 5 * power : wantedM >= 2 * power ? 2 * power : power;
        const QPointF start(frame.left() + mm(4), frame.bottom() - mm(3));
        const QPointF end = start + QPointF(lengthM * dotsPerMeter, 0);
        m_painter.setPen(QPen(kTextColor, mm(0.4)));
        m_painter.drawLine(start, end);
        m_painter.drawLine(start, start - QPointF(0, mm(1.5)));
        m_painter.drawLine(end, end - QPointF(0, mm(1.5)));
        setFont(8, kTextColor);
        m_painter.drawText(QRectF(end.x() + mm(2), end.y() - mm(4), mm(30), mm(5)),
                           Qt::AlignLeft | Qt::AlignVCenter, distanceText(lengthM));
    }

    void drawAltitude()
    {
        const ChartData &chart = m_report.altitudeChart;
        if (chart.segments.isEmpty() || m_report.durationS <= 0)
            return;
        const double height = mm(35);
        drawSectionTitle(tr("Height above takeoff point, m"), height + mm(5));
        const QRectF frame(mm(10), m_y, pageWidth() - mm(10), height);
        m_painter.setPen(QPen(kLineColor, mm(0.2)));
        m_painter.drawRect(frame);

        const double range = chart.maximum - chart.minimum;
        const auto toPage = [&](const QPointF &point) {
            return QPointF(frame.left() + point.x() / m_report.durationS * frame.width(),
                           frame.top() + (chart.maximum - point.y()) / range * frame.height());
        };
        for (const EventItem &event : m_report.events) {
            const double x = toPage({event.timeS, 0}).x();
            m_painter.setPen(QPen(event.warning ? kWarningColor : kMutedColor, mm(0.2), Qt::DashLine));
            m_painter.drawLine(QPointF(x, frame.top()), QPointF(x, frame.bottom()));
        }
        m_painter.setPen(QPen(kTrackColor, mm(0.4)));
        for (const QList<QPointF> &segment : chart.segments) {
            QPolygonF line;
            for (const QPointF &point : segment)
                line.append(toPage(point));
            m_painter.drawPolyline(line);
        }

        setFont(8, kMutedColor);
        const QRectF label(0, 0, mm(9), mm(4));
        m_painter.drawText(label.translated(0, frame.top()), Qt::AlignRight | Qt::AlignTop,
                           QString::number(chart.maximum));
        m_painter.drawText(label.translated(0, frame.bottom() - mm(4)), Qt::AlignRight | Qt::AlignBottom,
                           QString::number(std::round(chart.minimum)));
        const QRectF times(frame.left(), frame.bottom() + mm(0.5), frame.width(), mm(4));
        m_painter.drawText(times, Qt::AlignLeft | Qt::AlignVCenter, clockText(0));
        m_painter.drawText(times, Qt::AlignRight | Qt::AlignVCenter, clockText(m_report.durationS));
        m_y += height + mm(5);
    }

    void drawEvents()
    {
        drawSectionTitle(tr("Events"), mm(12));
        if (m_report.events.isEmpty()) {
            setFont(10, kMutedColor);
            m_painter.drawText(QRectF(0, m_y, pageWidth(), mm(6)), Qt::AlignLeft, tr("Nothing unusual found."));
            m_y += mm(6);
        }
        const double textX = mm(26);
        const double textWidth = pageWidth() - textX;
        for (qsizetype i = 0; i < m_report.events.size(); ++i) {
            const EventItem &event = m_report.events[i];
            setFont(10, kTextColor, true);
            const double titleHeight = textHeight(event.title, textWidth);
            setFont(9, kMutedColor);
            const double detailHeight = event.detail.isEmpty() ? 0 : textHeight(event.detail, textWidth);
            const double rowHeight = titleHeight + detailHeight + mm(3);
            ensureSpace(rowHeight);

            drawMark({mm(3), m_y + titleHeight / 2}, i + 1, event.warning);
            setFont(10, kMutedColor);
            m_painter.drawText(QRectF(mm(8), m_y, mm(17), titleHeight), Qt::AlignLeft | Qt::AlignTop,
                               clockText(event.timeS));
            setFont(10, kTextColor, true);
            m_painter.drawText(QRectF(textX, m_y, textWidth, titleHeight), Qt::TextWordWrap, event.title);
            setFont(9, kMutedColor);
            m_painter.drawText(QRectF(textX, m_y + titleHeight, textWidth, detailHeight), Qt::TextWordWrap,
                               event.detail);
            m_y += rowHeight;
        }

        const QString note = tr("Times are counted from the start of the log. Heights are above the takeoff point, "
                                "not above the ground below. Found automatically in the telemetry log: check "
                                "important conclusions against the original data.");
        setFont(8, kMutedColor);
        const double noteHeight = textHeight(note, pageWidth());
        ensureSpace(noteHeight + mm(4));
        setFont(8, kMutedColor);
        m_painter.drawText(QRectF(0, m_y + mm(4), pageWidth(), noteHeight), Qt::TextWordWrap, note);
    }

    QPdfWriter &m_writer;
    const FlightReport &m_report;
    mutable QPainter m_painter;
    double m_y = 0;
    int m_page = 1;
};

} // namespace

QString writePdf(const FlightReport &report, const QString &path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();

    QPdfWriter writer(&file);
    writer.setResolution(kDotsPerInch);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(kMarginMm, kMarginMm, kMarginMm, kMarginMm), QPageLayout::Millimeter);
    writer.setTitle(tr("Flight report, %1").arg(report.title));

    ReportPainter painter(writer, report);
    if (!painter.isActive() || !painter.draw() || !file.commit())
        return file.error() != QFileDevice::NoError ? file.errorString() : tr("The PDF could not be written.");
    return {};
}
