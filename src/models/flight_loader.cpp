// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include "models/flight_loader.h"

#include "mavlink/message_decoder.h"

#include <QCoreApplication>
#include <QFile>

#include <span>

using namespace groundseen;

LoadedFlight loadFlight(const QString &path)
{
    LoadedFlight flight;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        flight.error = QCoreApplication::translate("FlightLoader", "Cannot open the file: %1")
                           .arg(file.errorString());
        return flight;
    }

    const QByteArray content = file.readAll();
    const std::span data(reinterpret_cast<const std::uint8_t *>(content.constData()),
                         std::size_t(content.size()));
    flight.stats =
        readTlog(data, [&flight](std::int64_t timestampUs, const mavlink_message_t &message) {
            decodeMessage(timestampUs, message, flight.store);
        });

    if (flight.stats.messageCount == 0)
        flight.error = QCoreApplication::translate("FlightLoader", "This is not a telemetry log.");
    else if (!flight.store.mainVehicle())
        flight.error =
            QCoreApplication::translate("FlightLoader", "The log contains no data from a drone.");
    return flight;
}
