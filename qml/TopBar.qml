// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root

    required property MockFlight flight

    color: Theme.panel
    implicitHeight: 52

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing
        spacing: Theme.spacing * 2

        Label {
            text: root.flight.title
            font.pixelSize: Theme.fontLarge
        }
        Label {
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
            text: qsTr("Demo data")
            color: Theme.textMuted
            leftPadding: 8
            rightPadding: 8
            topPadding: 3
            bottomPadding: 3
            background: Rectangle {
                color: "transparent"
                border.color: Theme.border
                radius: 4
            }
        }
        Item {
            Layout.fillWidth: true
        }
        Button {
            text: qsTr("PDF report")
            // Enabled when reports are implemented.
            enabled: false
            opacity: 0.5
        }
    }
}
