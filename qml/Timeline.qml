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
    // Objects with "timeS" and "warning".
    required property var events
    property bool allCharts: false

    color: Theme.panel
    implicitHeight: content.implicitHeight + 2 * Theme.spacing

    component Chart: Item {
        id: chart

        required property string name
        required property chartData chartData
        // Value under the mouse, NaN if there is none.
        required property real hoverValue
        property int decimals: 0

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
            chartData: chart.chartData
            durationS: root.flight.durationS
        }
        Row {
            x: 6
            y: 3
            spacing: 8

            Label {
                text: chart.name
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }
            Label {
                text: isNaN(chart.hoverValue) ? "" : chart.hoverValue.toFixed(chart.decimals)
                font.pixelSize: Theme.fontSmall
            }
        }
        Label {
            anchors.right: parent.right
            anchors.rightMargin: 6
            y: 3
            visible: root.flight.loaded
            text: qsTr("max %1").arg(chart.chartData.maximum)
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
                    focusPolicy: Qt.TabFocus
                    text: root.flight.playing ? qsTr("Pause") : qsTr("Play")
                    Layout.preferredWidth: 72
                    enabled: root.flight.loaded
                    onClicked: root.flight.togglePlaying()
                }
                ComboBox {
                    objectName: "speedBox"
                    model: [1, 2, 5, 10, 20]
                    displayText: currentValue + "x"
                    Layout.preferredWidth: 72
                    onActivated: root.flight.playbackSpeed = currentValue
                    // Gives the keyboard back to playback control.
                    popup.onClosed: focus = false
                }
            }
            Label {
                text: Theme.clock(root.flight.positionS) + " / " + Theme.clock(root.flight.durationS)
                font.pixelSize: Theme.fontNormal
            }
            Button {
                objectName: "chartsButton"
                focusPolicy: Qt.TabFocus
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

            // Moment under the mouse, NaN when it is elsewhere.
            readonly property real hoverS: seekArea.containsMouse && root.flight.loaded
                                           ? Math.max(0, Math.min(1, seekArea.mouseX / width)) * root.flight.durationS
                                           : NaN

            function xAt(timeS: real): real {
                return root.flight.durationS > 0 ? timeS / root.flight.durationS * width : 0
            }

            ColumnLayout {
                id: rows

                width: parent.width
                spacing: 4

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 22

                    Repeater {
                        model: root.flight.modes

                        Rectangle {
                            id: mode

                            required property timelineSpan modelData

                            x: plot.xAt(modelData.startS)
                            width: Math.max(1, plot.xAt(modelData.endS) - x - 2)
                            height: parent.height
                            radius: 3
                            color: Theme.panelRaised

                            Label {
                                anchors.centerIn: parent
                                width: Math.max(0, Math.min(implicitWidth, parent.width - 4))
                                text: mode.modelData.name
                                elide: Text.ElideRight
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                }
                Chart {
                    name: qsTr("Altitude, m")
                    chartData: root.flight.altitudeChart
                    hoverValue: root.flight.altitudeAt(plot.hoverS)
                    decimals: 1
                }
                Chart {
                    name: qsTr("Speed, m/s")
                    chartData: root.flight.speedChart
                    hoverValue: root.flight.speedAt(plot.hoverS)
                    decimals: 1
                    visible: root.allCharts
                }
                Chart {
                    name: qsTr("Battery, %")
                    chartData: root.flight.batteryChart
                    hoverValue: root.flight.batteryAt(plot.hoverS)
                    visible: root.allCharts
                }
                Chart {
                    name: qsTr("Link, %")
                    chartData: root.flight.linkChart
                    hoverValue: root.flight.linkAt(plot.hoverS)
                    visible: root.allCharts
                }
                Item {
                    id: timeMarks

                    Layout.fillWidth: true
                    Layout.preferredHeight: 16

                    Repeater {
                        model: root.flight.loaded
                               ? Math.floor(root.flight.durationS / root.flight.timeMarkStepS) + 1 : 0

                        Label {
                            required property int index
                            readonly property real timeS: index * root.flight.timeMarkStepS

                            x: Math.max(0, Math.min(plot.width - width, plot.xAt(timeS) - width / 2))
                            text: Theme.clock(timeS)
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                }
            }

            Repeater {
                model: root.events

                Rectangle {
                    required property var modelData

                    x: plot.xAt(modelData.timeS) - 1
                    y: 26
                    width: 2
                    height: plot.height - y - timeMarks.height
                    color: modelData.warning ? Theme.warning : Theme.textMuted
                }
            }

            Rectangle {
                x: plot.xAt(root.flight.positionS) - 1
                width: 2
                height: parent.height - timeMarks.height
                color: Theme.text
            }

            Rectangle {
                visible: !isNaN(plot.hoverS)
                x: visible ? plot.xAt(plot.hoverS) : 0
                width: 1
                height: parent.height - timeMarks.height
                color: Theme.textMuted
            }
            Label {
                objectName: "hoverTime"
                visible: !isNaN(plot.hoverS)
                x: visible ? Math.max(0, Math.min(plot.width - width, plot.xAt(plot.hoverS) - width / 2)) : 0
                anchors.bottom: parent.bottom
                leftPadding: 4
                rightPadding: 4
                text: visible ? Theme.clock(plot.hoverS) : ""
                font.pixelSize: Theme.fontSmall
                background: Rectangle {
                    color: Theme.panelRaised
                    radius: 3
                }
            }

            MouseArea {
                id: seekArea

                objectName: "seekArea"
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onPressed: mouse => seekTo(mouse.x)
                onPositionChanged: mouse => {
                    if (pressed)
                        seekTo(mouse.x)
                }

                function seekTo(x: real) {
                    root.flight.seek(x / width * root.flight.durationS)
                }
            }
        }
    }
}
