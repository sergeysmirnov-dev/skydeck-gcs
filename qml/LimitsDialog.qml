// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import GroundSeen.Models

// Limits for flight events. Changes apply at once.
Dialog {
    id: root

    required property FlightReplay flight

    title: qsTr("Limits for events")
    modal: true
    standardButtons: Dialog.Close

    GridLayout {
        columns: 2
        columnSpacing: Theme.spacing * 2
        rowSpacing: Theme.spacing

        Label {
            text: qsTr("Low battery, %")
        }
        SpinBox {
            objectName: "batteryLimitBox"
            from: 1
            to: 99
            editable: true
            value: root.flight.batteryLimitPercent
            onValueModified: root.flight.batteryLimitPercent = value
        }
        Label {
            text: qsTr("Height above takeoff point, m")
        }
        SpinBox {
            objectName: "altitudeLimitBox"
            from: 1
            to: 10000
            stepSize: 10
            editable: true
            value: root.flight.altitudeLimitM
            onValueModified: root.flight.altitudeLimitM = value
        }
    }
}
