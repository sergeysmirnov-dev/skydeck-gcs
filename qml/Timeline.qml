// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root

    required property MockFlight flight
    property bool allCharts: false

    color: Theme.panel
    implicitHeight: content.implicitHeight + 2 * Theme.spacing

    component Chart: Item {
        id: chart

        required property string name
        required property var values
        required property real maximum

        Layout.fillWidth: true
        Layout.preferredHeight: 64

        Rectangle {
            anchors.fill: parent
            color: Theme.background
            radius: 3
        }
        LineChart {
            anchors.fill: parent
            anchors.topMargin: 22
            anchors.bottomMargin: 4
            values: chart.values
            maximum: chart.maximum
        }
        Label {
            x: 6
            y: 3
            text: chart.name
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
        }
    }

    RowLayout {
        id: content

        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.spacing

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 150
            Layout.fillWidth: false

            RowLayout {
                Button {
                    objectName: "playButton"
                    text: root.flight.playing ? qsTr("Pause") : qsTr("Play")
                    Layout.preferredWidth: 72
                    onClicked: root.flight.togglePlaying()
                }
                ComboBox {
                    objectName: "speedBox"
                    model: [1, 2, 5, 10, 20]
                    displayText: currentValue + "x"
                    Layout.preferredWidth: 72
                    onActivated: root.flight.playbackSpeed = currentValue
                }
            }
            Label {
                text: Theme.clock(root.flight.positionS) + " / " + Theme.clock(root.flight.durationS)
                font.pixelSize: Theme.fontNormal
            }
            Button {
                objectName: "chartsButton"
                text: root.allCharts ? qsTr("Fewer charts") : qsTr("More charts")
                Layout.fillWidth: true
                onClicked: root.allCharts = !root.allCharts
            }
        }

        Item {
            id: plot

            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            implicitHeight: rows.implicitHeight

            function xAt(timeS: real): real {
                return timeS / root.flight.durationS * width
            }

            ColumnLayout {
                id: rows

                width: parent.width
                spacing: 4

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 22

                    Repeater {
                        model: root.flight.phases

                        Rectangle {
                            id: phase

                            required property var modelData

                            x: plot.xAt(modelData.startS)
                            width: plot.xAt(modelData.endS) - x - 2
                            height: parent.height
                            radius: 3
                            color: Theme.panelRaised

                            Label {
                                anchors.centerIn: parent
                                width: Math.min(implicitWidth, parent.width - 4)
                                text: phase.modelData.name
                                elide: Text.ElideRight
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                }
                Chart {
                    name: qsTr("Altitude, m")
                    values: root.flight.altitudesM
                    maximum: 60
                }
                Chart {
                    name: qsTr("Speed, m/s")
                    values: root.flight.speedsMps
                    maximum: 5
                    visible: root.allCharts
                }
                Chart {
                    name: qsTr("Battery, %")
                    values: root.flight.batteriesPercent
                    maximum: 100
                    visible: root.allCharts
                }
            }

            Repeater {
                model: root.flight.events

                Rectangle {
                    required property var modelData

                    x: plot.xAt(modelData.timeS) - 1
                    y: 26
                    width: 2
                    height: plot.height - y
                    color: modelData.warning ? Theme.warning : Theme.textMuted
                }
            }

            Rectangle {
                x: plot.xAt(root.flight.positionS) - 1
                width: 2
                height: parent.height
                color: Theme.text
            }

            MouseArea {
                objectName: "seekArea"
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onPressed: mouse => seekTo(mouse.x)
                onPositionChanged: mouse => seekTo(mouse.x)

                function seekTo(x: real) {
                    root.flight.seek(x / width * root.flight.durationS)
                }
            }
        }
    }
}
