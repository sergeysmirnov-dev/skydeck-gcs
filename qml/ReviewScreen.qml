// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts

FocusScope {
    id: root

    required property MockFlight flight

    focus: true

    Keys.onSpacePressed: flight.togglePlaying()
    Keys.onLeftPressed: flight.seek(flight.positionS - 5)
    Keys.onRightPressed: flight.seek(flight.positionS + 5)

    function showEvent(index: int) {
        const event = flight.events[index]
        flight.seek(event.timeS)
        map.showCoordinate(event.coordinate)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 1

        TopBar {
            flight: root.flight
            Layout.fillWidth: true
        }
        RowLayout {
            spacing: 1

            EventPanel {
                flight: root.flight
                Layout.fillHeight: true
                onEventSelected: index => root.showEvent(index)
            }
            ColumnLayout {
                spacing: 1

                FlightMap {
                    id: map

                    track: root.flight.track
                    markers: root.flight.events
                    vehicle: root.flight.coordinate
                    headingDeg: root.flight.headingDeg
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    onMarkerClicked: index => root.showEvent(index)
                }
                ReadoutBar {
                    flight: root.flight
                    Layout.fillWidth: true
                }
            }
        }
        Timeline {
            flight: root.flight
            Layout.fillWidth: true
        }
    }
}
