// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

#include <cstdlib>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    // Settings are stored under these two names.
    QCoreApplication::setOrganizationName(QStringLiteral("GroundSeen"));
    QCoreApplication::setApplicationName(QStringLiteral("GroundSeen"));
    QCoreApplication::setApplicationVersion(QStringLiteral(GROUNDSEEN_VERSION));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    // The log to open can be given on the command line.
    const QString path = QCoreApplication::arguments().value(1);
    if (!path.isEmpty()) {
        const QUrl file = QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath());
        engine.setInitialProperties({{QStringLiteral("initialFile"), file}});
    }
    engine.loadFromModule("GroundSeen", "Main");

    return app.exec();
}
