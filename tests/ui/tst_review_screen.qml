// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtTest
import GroundSeen
import GroundSeen.Models

Item {
    width: 1280
    height: 800

    FlightReplay {
        id: replay
    }

    ReviewScreen {
        id: screen

        anchors.fill: parent
        flight: replay
    }

    TestCase {
        name: "ReviewScreen"
        when: windowShown

        function init() {
            failOnWarning(/QPainterPath|TypeError|ReferenceError|Unable to assign/)
            replay.open(Qt.resolvedUrl("../data/survey_flight.tlog"))
            tryCompare(replay, "loading", false)
            verify(replay.loaded)
            replay.playbackSpeed = 1
            screen.forceActiveFocus()
        }

        function test_playButton() {
            mouseClick(findChild(screen, "playButton"))
            verify(replay.playing)
            tryVerify(() => replay.positionS > 0.3)
            mouseClick(findChild(screen, "playButton"))
            verify(!replay.playing)
            const stoppedS = replay.positionS
            wait(100)
            compare(replay.positionS, stoppedS)
        }

        function test_speedBox() {
            const box = findChild(screen, "speedBox")
            mouseClick(box)
            tryVerify(() => box.popup.opened)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            compare(replay.playbackSpeed, 5)
            tryVerify(() => !box.popup.visible)
            keyClick(Qt.Key_Space)
            verify(replay.playing)
        }

        function test_timelineSeeks() {
            const area = findChild(screen, "seekArea")
            mouseClick(area, area.width / 2, 40)
            fuzzyCompare(replay.positionS, replay.durationS / 2, 2)

            mousePress(area, 10, 40)
            mouseMove(area, area.width + 500, 40)
            mouseRelease(area)
            compare(replay.positionS, replay.durationS)
        }

        function test_eventClickMovesCursorAndMap() {
            const list = findChild(screen, "eventList")
            compare(list.count, 7)
            const event = replay.events[1]
            mouseClick(list.itemAtIndex(1))
            fuzzyCompare(replay.positionS, event.timeS, 0.001)
            verify(replay.gpsLost)
            const center = findChild(screen, "flightMap").map.center
            verify(center.distanceTo(event.coordinate) < 1)
            keyClick(Qt.Key_Space)
            verify(replay.playing)
        }

        function test_messagesFollowCursor() {
            mouseClick(findChild(screen, "messagesTab"))
            const list = findChild(screen, "messageList")
            tryVerify(() => list.itemAtIndex(1))
            replay.seek(300)
            compare(list.currentIndex, 0)
            mouseClick(list.itemAtIndex(1))
            compare(list.currentIndex, 1)
            verify(replay.positionS > 929)
        }

        function test_limitChangesEvents() {
            mouseClick(findChild(screen, "limitsButton"))
            const box = findChild(screen.Overlay.overlay, "altitudeLimitBox")
            tryVerify(() => box.visible)
            mouseClick(box.up.indicator)
            compare(replay.altitudeLimitM, 130)
            compare(replay.warningCount, 4)
            keyClick(Qt.Key_Escape)
            tryVerify(() => !box.visible)
            replay.altitudeLimitM = 120
        }

        function test_hoverShowsTimeWithoutSeeking() {
            const area = findChild(screen, "seekArea")
            const label = findChild(screen, "hoverTime")
            mouseMove(area, area.width / 2, 40)
            tryVerify(() => label.visible)
            compare(label.text, "9:21")
            compare(replay.positionS, 0)
            mouseMove(screen, 5, 5)
            tryVerify(() => !label.visible)
        }

        function test_keyboard() {
            keyClick(Qt.Key_Right)
            compare(replay.positionS, 5)
            keyClick(Qt.Key_Left)
            keyClick(Qt.Key_Left)
            compare(replay.positionS, 0)
            keyClick(Qt.Key_Space)
            verify(replay.playing)
            keyClick(Qt.Key_Space)
            verify(!replay.playing)
        }

        function test_keyboardAfterClick() {
            mouseClick(findChild(screen, "chartsButton"))
            keyClick(Qt.Key_Space)
            verify(replay.playing)
            keyClick(Qt.Key_Space)
            verify(!replay.playing)
        }

        function test_droneIsDrawnAtItsPosition() {
            const view = findChild(screen, "flightMap")
            const arrow = findChild(view, "vehicleArrow")
            for (const timeS of [100, 255, 500, 1000]) {
                replay.seek(timeS)
                wait(50)
                const drawn = arrow.mapToItem(view, arrow.width / 2, arrow.height / 2)
                const expected = view.map.fromCoordinate(replay.coordinate, false)
                fuzzyCompare(drawn.x, expected.x, 1.5)
                fuzzyCompare(drawn.y, expected.y, 1.5)
            }
        }

        function test_wholeTrackIsVisible() {
            const view = findChild(screen, "flightMap")
            for (const coordinate of replay.track) {
                const point = view.map.fromCoordinate(coordinate, false)
                if (point.x < 0 || point.y < 0 || point.x > view.width || point.y > view.height)
                    fail("outside of the map: " + coordinate)
            }
        }

        function test_failedOpenShowsReason() {
            const status = findChild(screen, "statusText")
            verify(!status.visible)
            replay.open(Qt.resolvedUrl("no_such_file.tlog"))
            tryCompare(replay, "loading", false)
            verify(status.visible)
            compare(status.text, replay.errorText)
            mouseClick(findChild(screen, "closeErrorButton"))
            verify(!status.visible)
            verify(replay.loaded)
        }
    }
}
