// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import GroundSeen.Models

FocusScope {
    id: root

    required property FlightReplay flight
    // Filled by the analysis rules when they are implemented.
    readonly property var events: []
    readonly property var phases: []

    focus: true

    // Buttons take focus only with Tab, so after a click these keys still control playback.
    Keys.onSpacePressed: flight.togglePlaying()
    Keys.onLeftPressed: flight.seek(flight.positionS - 5)
    Keys.onRightPressed: flight.seek(flight.positionS + 5)

    function showEvent(index: int) {
        const event = events[index]
        flight.seek(event.timeS)
        map.showCoordinate(event.coordinate)
    }

    FrameAnimation {
        running: root.flight.playing
        onTriggered: root.flight.advance(frameTime)
    }

    FileDialog {
        id: openDialog

        title: qsTr("Open flight log")
        nameFilters: [qsTr("Telemetry logs (*.tlog)"), qsTr("All files (*)")]
        onAccepted: root.flight.open(selectedFile)
    }

    Shortcut {
        sequences: [StandardKey.Open]
        onActivated: openDialog.open()
    }

    Connections {
        target: root.flight

        function onFlightChanged() {
            map.showTrack()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 1

        TopBar {
            flight: root.flight
            warningCount: root.events.filter(event => event.warning).length
            Layout.fillWidth: true
            onOpenRequested: openDialog.open()
        }
        RowLayout {
            spacing: 1

            EventPanel {
                events: root.events
                Layout.fillHeight: true
                onEventSelected: index => root.showEvent(index)
            }
            ColumnLayout {
                spacing: 1

                FlightMap {
                    id: map

                    objectName: "flightMap"
                    track: root.flight.track
                    markers: root.events
                    vehicle: root.flight.coordinate
                    headingDeg: root.flight.headingDeg
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    onMarkerClicked: index => root.showEvent(index)

                    Pane {
                        anchors.centerIn: parent
                        visible: !root.flight.loaded || root.flight.loading || root.flight.errorText !== ""
                        padding: Theme.spacing * 2
                        z: 1

                        ColumnLayout {
                            spacing: Theme.spacing

                            Label {
                                objectName: "statusText"
                                text: root.flight.loading ? qsTr("Reading the log…")
                                    : root.flight.errorText !== "" ? root.flight.errorText
                                    : qsTr("Open a flight log to start")
                                font.pixelSize: Theme.fontNormal
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.Wrap
                                Layout.maximumWidth: 360
                                Layout.alignment: Qt.AlignHCenter
                            }
                            RowLayout {
                                visible: !root.flight.loading
                                spacing: Theme.spacing
                                Layout.alignment: Qt.AlignHCenter

                                Button {
                                    focusPolicy: Qt.TabFocus
                                    text: qsTr("Open log…")
                                    onClicked: openDialog.open()
                                }
                                Button {
                                    objectName: "closeErrorButton"
                                    focusPolicy: Qt.TabFocus
                                    text: qsTr("Close")
                                    visible: root.flight.loaded
                                    onClicked: root.flight.clearError()
                                }
                            }
                        }
                    }
                }
                ReadoutBar {
                    flight: root.flight
                    Layout.fillWidth: true
                }
            }
        }
        Timeline {
            flight: root.flight
            events: root.events
            phases: root.phases
            Layout.fillWidth: true
        }
    }
}
