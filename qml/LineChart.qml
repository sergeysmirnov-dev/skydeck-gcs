// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes
import GroundSeen.Models

// Draws a curve so that the whole flight takes the full width.
Item {
    id: root

    required property chartData chartData
    required property real durationS
    property color color: Theme.accent

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.color
            strokeWidth: 1.5
            fillColor: "transparent"

            PathMultiline {
                paths: root.durationS <= 0 ? [] : root.chartData.segments.map(
                    segment => segment.map(point => Qt.point(
                        point.x / root.durationS * root.width,
                        root.height * (root.chartData.maximum - point.y)
                            / (root.chartData.maximum - root.chartData.minimum))))
            }
        }
    }
}
