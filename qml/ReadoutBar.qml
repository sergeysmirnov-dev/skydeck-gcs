// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Vehicle state at the time cursor.
Rectangle {
    id: root

    required property MockFlight flight

    color: Theme.panel
    implicitHeight: 60

    component Readout: ColumnLayout {
        id: readout

        required property string name
        required property string value
        property bool warning: false

        spacing: 2
        Layout.fillWidth: true

        Label {
            text: readout.name
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
        }
        RowLayout {
            spacing: 6

            EventIcon {
                visible: readout.warning
            }
            Label {
                text: readout.value
                color: readout.warning ? Theme.warning : Theme.text
                font.pixelSize: Theme.fontLarge
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        // Keeps the values in place while the numbers change.
        uniformCellSizes: true
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing

        Readout {
            name: qsTr("Altitude")
            value: qsTr("%1 m").arg(root.flight.altitudeM.toFixed(0))
        }
        Readout {
            name: qsTr("Speed")
            value: qsTr("%1 m/s").arg(root.flight.speedMps.toFixed(1))
        }
        Readout {
            name: qsTr("Battery")
            value: qsTr("%1%").arg(root.flight.batteryPercent.toFixed(0))
            warning: root.flight.batteryPercent < 20
        }
        Readout {
            name: qsTr("GPS")
            value: root.flight.gpsLost ? qsTr("Lost") : qsTr("%1 sat").arg(root.flight.satellites)
            warning: root.flight.gpsLost
        }
        Readout {
            name: qsTr("Link")
            value: qsTr("%1%").arg(root.flight.linkPercent)
        }
        Readout {
            name: qsTr("Mode")
            value: root.flight.mode
        }
    }
}
