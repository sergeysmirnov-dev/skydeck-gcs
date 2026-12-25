// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes

// Draws evenly spaced samples across the full width.
Item {
    id: root

    required property var values
    property real minimum: 0
    property real maximum: 100
    property color color: Theme.accent

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.color
            strokeWidth: 1.5
            fillColor: "transparent"

            PathPolyline {
                path: root.values.map((value, i) => Qt.point(
                    i * root.width / (root.values.length - 1),
                    root.height * (1 - (value - root.minimum) / (root.maximum - root.minimum))))
            }
        }
    }
}
