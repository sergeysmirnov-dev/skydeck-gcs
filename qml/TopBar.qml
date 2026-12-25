// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import GroundSeen.Models

Rectangle {
    id: root

    required property FlightReplay flight

    signal openRequested()
    signal limitsRequested()
    signal reportRequested()

    color: Theme.panel
    implicitHeight: 52

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing
        spacing: Theme.spacing * 2

        Label {
            text: root.flight.loaded ? root.flight.title : Application.name
            font.pixelSize: Theme.fontLarge
        }
        Label {
            visible: root.flight.loaded
            text: qsTr("Duration %1").arg(Theme.clock(root.flight.durationS))
            color: Theme.textMuted
        }
        RowLayout {
            visible: root.flight.warningCount > 0
            spacing: 6

            EventIcon {}
            Label {
                text: root.flight.warningCount === 1 ? qsTr("1 warning")
                                                     : qsTr("%1 warnings").arg(root.flight.warningCount)
                color: Theme.warning
            }
        }
        Label {
            // Below 1 KB the number would round to zero.
            visible: root.flight.skippedBytes > 0
            text: qsTr("Damaged data skipped: %1 KB").arg(Math.ceil(root.flight.skippedBytes / 1024))
            color: Theme.warning
        }
        Item {
            Layout.fillWidth: true
        }
        Button {
            focusPolicy: Qt.TabFocus
            text: qsTr("Open log…")
            onClicked: root.openRequested()
        }
        Button {
            objectName: "limitsButton"
            focusPolicy: Qt.TabFocus
            text: qsTr("Limits…")
            onClicked: root.limitsRequested()
        }
        Button {
            focusPolicy: Qt.TabFocus
            text: qsTr("PDF report…")
            enabled: root.flight.loaded
            opacity: enabled ? 1 : 0.5
            onClicked: root.reportRequested()
        }
    }
}
