// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import GroundSeen.Models

Rectangle {
    id: root

    required property FlightReplay flight

    signal eventSelected(int index)

    color: Theme.panel
    implicitWidth: 300

    component PanelTab: TabButton {
        id: tab

        focusPolicy: Qt.TabFocus
        contentItem: Label {
            text: tab.text
            font.pixelSize: Theme.fontNormal
            font.bold: tab.checked
            color: tab.checked ? Theme.text : Theme.textMuted
            horizontalAlignment: Text.AlignHCenter
        }
        background: Rectangle {
            color: tab.checked ? Theme.panel : Theme.background
        }
    }

    component EmptyHint: Label {
        visible: false
        width: parent.width
        padding: Theme.spacing
        color: Theme.textMuted
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabs

            Layout.fillWidth: true

            PanelTab {
                text: qsTr("Events")
            }
            PanelTab {
                objectName: "messagesTab"
                text: qsTr("Messages")
            }
        }

        StackLayout {
            currentIndex: tabs.currentIndex

            ListView {
                id: eventList

                objectName: "eventList"
                clip: true
                model: root.flight.events

                EmptyHint {
                    visible: root.flight.loaded && eventList.count === 0
                    text: qsTr("Nothing unusual found.")
                }

                delegate: ItemDelegate {
                    id: row

                    required property int index
                    required property eventItem modelData
                    readonly property bool isNow: root.flight.positionS >= modelData.timeS
                                                  && root.flight.positionS <= modelData.endS

                    width: ListView.view.width
                    padding: Theme.spacing
                    focusPolicy: Qt.TabFocus
                    onClicked: root.eventSelected(index)

                    background: Rectangle {
                        color: row.hovered || row.visualFocus || row.isNow ? Theme.panelRaised : "transparent"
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
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontNormal
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            Label {
                                visible: text !== ""
                                text: row.modelData.detail
                                textFormat: Text.PlainText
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

            // Everything the autopilot reported. The list follows the time cursor.
            ListView {
                id: messageList

                objectName: "messageList"
                clip: true
                model: root.flight.messages
                currentIndex: root.flight.currentMessage
                highlightMoveDuration: 0

                EmptyHint {
                    visible: root.flight.loaded && messageList.count === 0
                    text: qsTr("The autopilot sent no messages.")
                }

                delegate: ItemDelegate {
                    id: messageRow

                    required property int index
                    required property messageItem modelData

                    width: ListView.view.width
                    padding: Theme.spacing / 2
                    leftPadding: Theme.spacing
                    rightPadding: Theme.spacing
                    focusPolicy: Qt.TabFocus
                    onClicked: root.flight.seek(modelData.timeS)

                    background: Rectangle {
                        color: messageRow.hovered || messageRow.visualFocus || messageRow.ListView.isCurrentItem
                               ? Theme.panelRaised : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: Theme.spacing

                        Label {
                            text: messageRow.modelData.text
                            textFormat: Text.PlainText
                            color: messageRow.modelData.warning ? Theme.warning : Theme.text
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                        Label {
                            text: Theme.clock(messageRow.modelData.timeS)
                            color: Theme.textMuted
                            Layout.alignment: Qt.AlignTop
                        }
                    }
                }
            }
        }
    }
}
