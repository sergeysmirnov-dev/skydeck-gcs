// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtPositioning

// Invented flight for the layout prototype. A C++ model with the same properties will replace it.
QtObject {
    id: root

    readonly property string title: "12 May 2026, 10:30"
    readonly property real durationS: 1122

    property real positionS: 0
    property bool playing: false
    property real playbackSpeed: 1

    readonly property var phases: [
        { name: qsTr("Takeoff"), startS: 0, endS: 45 },
        { name: qsTr("Route"), startS: 45, endS: 936 },
        { name: qsTr("Return"), startS: 936, endS: 1122 }
    ]
    readonly property var events: [
        { timeS: 252, warning: true, title: qsTr("GPS lost for 6 s"),
          detail: qsTr("Position moved 18 m when it returned"), coordinate: coordinateAt(252) },
        { timeS: 930, warning: true, title: qsTr("Battery at 18%"),
          detail: qsTr("Below the 20% limit"), coordinate: coordinateAt(930) },
        { timeS: 936, warning: false, title: qsTr("Mode changed to RTL"),
          detail: qsTr("6 s after the battery warning"), coordinate: coordinateAt(936) }
    ]
    readonly property int warningCount: events.filter(event => event.warning).length

    readonly property var track: sampled(coordinateAt, 2)
    readonly property var altitudesM: sampled(altitudeAt, 4)
    readonly property var speedsMps: sampled(speedAt, 4)
    readonly property var batteriesPercent: sampled(batteryAt, 4)

    // State at the time cursor.
    readonly property var coordinate: coordinateAt(positionS)
    readonly property real headingDeg: headingAt(positionS)
    readonly property real altitudeM: altitudeAt(positionS)
    readonly property real speedMps: speedAt(positionS)
    readonly property real batteryPercent: batteryAt(positionS)
    readonly property bool gpsLost: isGpsLost(positionS)
    readonly property int satellites: gpsLost ? 0 : 14
    readonly property int linkPercent: Math.round(96 - distanceFromHomeM(positionS) / 20)
    readonly property string mode: positionS < 45 ? "GUIDED" : positionS < 936 ? "AUTO" : "RTL"

    // Metres east and north of home, and the time of arrival.
    readonly property var waypoints: [
        [0, 0, 0], [0, 0, 45], [-210, -100, 123],
        [210, -100, 263], [210, -60, 276], [-210, -60, 416], [-210, -20, 429],
        [210, -20, 569], [210, 20, 582], [-210, 20, 722], [-210, 60, 735],
        [210, 60, 875], [210, 100, 888], [66, 100, 936],
        [0, 0, 1040], [0, 0, 1122]
    ]

    readonly property FrameAnimation clock: FrameAnimation {
        running: root.playing
        onTriggered: {
            root.seek(root.positionS + frameTime * root.playbackSpeed)
            if (root.positionS >= root.durationS)
                root.playing = false
        }
    }

    function seek(timeS: real) {
        positionS = Math.max(0, Math.min(durationS, timeS))
    }

    function togglePlaying() {
        if (!playing && positionS >= durationS)
            positionS = 0
        playing = !playing
    }

    function sampled(valueAt, stepS) {
        const values = []
        for (let timeS = 0; timeS <= durationS; timeS += stepS)
            values.push(valueAt(timeS))
        return values
    }

    function isGpsLost(timeS) {
        return timeS >= 252 && timeS < 258
    }

    function segmentAt(timeS) {
        let i = 1
        while (i < waypoints.length - 1 && waypoints[i][2] < timeS)
            ++i
        return { from: waypoints[i - 1], to: waypoints[i] }
    }

    function offsetAt(timeS) {
        // The last known position stays until GPS returns.
        const knownS = isGpsLost(timeS) ? 252 : timeS
        const { from, to } = segmentAt(knownS)
        const part = (knownS - from[2]) / (to[2] - from[2])
        return { eastM: from[0] + (to[0] - from[0]) * part, northM: from[1] + (to[1] - from[1]) * part }
    }

    function coordinateAt(timeS) {
        const offset = offsetAt(timeS)
        return QtPositioning.coordinate(-35.3633 + offset.northM / 111320,
                                        149.1652 + offset.eastM / 90790)
    }

    function distanceFromHomeM(timeS) {
        const offset = offsetAt(timeS)
        return Math.hypot(offset.eastM, offset.northM)
    }

    function headingAt(timeS) {
        const { from, to } = segmentAt(timeS)
        return (Math.atan2(to[0] - from[0], to[1] - from[1]) * 180 / Math.PI + 360) % 360
    }

    function speedAt(timeS) {
        const { from, to } = segmentAt(timeS)
        return Math.hypot(to[0] - from[0], to[1] - from[1]) / (to[2] - from[2])
    }

    function altitudeAt(timeS) {
        if (timeS < 45)
            return 50 * timeS / 45
        if (timeS > 1040)
            return 50 * (durationS - timeS) / (durationS - 1040)
        return 50 + 1.5 * Math.sin(timeS / 17)
    }

    function batteryAt(timeS) {
        return 100 - 82 * timeS / 930
    }
}
