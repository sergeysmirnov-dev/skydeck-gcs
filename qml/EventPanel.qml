// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root

    required property var events

    signal eventSelected(int index)

    color: Theme.panel
    implicitWidth: 300

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Label {
            text: qsTr("Events")
            font.pixelSize: Theme.fontNormal
            font.bold: true
            padding: Theme.spacing
        }

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.events
            currentIndex: -1

            Label {
                visible: list.count === 0
                width: parent.width
                padding: Theme.spacing
                topPadding: 0
                text: qsTr("Event detection is not implemented yet.")
                color: Theme.textMuted
                wrapMode: Text.Wrap
            }

            delegate: ItemDelegate {
                id: row

                required property int index
                required property var modelData

                width: ListView.view.width
                padding: Theme.spacing
                onClicked: root.eventSelected(index)

                background: Rectangle {
                    color: row.hovered || row.visualFocus ? Theme.panelRaised : "transparent"
                }
                contentItem: RowLayout {
                    spacing: Theme.spacing

                    EventIcon {
                        warning: row.modelData.warning
                        Layout.alignment: Qt.AlignTop
                    }
                    ColumnLayout {
                        spacing: 2

                        Label {
                            text: row.modelData.title
                            font.pixelSize: Theme.fontNormal
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                        Label {
                            text: row.modelData.detail
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                    Label {
                        text: Theme.clock(row.modelData.timeS)
                        color: Theme.textMuted
                        Layout.alignment: Qt.AlignTop
                    }
                }
            }
        }
    }
}
