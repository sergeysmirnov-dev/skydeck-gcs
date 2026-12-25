// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

Rectangle {
    id: root

    property bool warning: true

    implicitWidth: 18
    implicitHeight: implicitWidth
    radius: width / 2
    color: warning ? Theme.warning : Theme.panelRaised

    Text {
        anchors.centerIn: parent
        text: root.warning ? "!" : "i"
        color: root.warning ? Theme.background : Theme.text
        font.pixelSize: root.height * 0.7
        font.bold: true
    }
}
