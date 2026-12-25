// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton

import QtQuick

QtObject {
    readonly property color background: "#14181d"
    readonly property color panel: "#1c2229"
    readonly property color panelRaised: "#28303a"
    readonly property color border: "#343d48"

    readonly property color text: "#e6eaef"
    readonly property color textMuted: "#98a4b3"

    // Orange is reserved for warnings.
    readonly property color accent: "#4aa8ff"
    readonly property color warning: "#ffab3d"

    readonly property int spacing: 12
    readonly property int fontSmall: 12
    readonly property int fontNormal: 14
    readonly property int fontLarge: 18

    function clock(seconds: real): string {
        const whole = Math.floor(seconds)
        const hours = Math.floor(whole / 3600)
        const minutes = Math.floor(whole / 60) % 60
        const start = hours > 0 ? hours + ":" + String(minutes).padStart(2, "0") : String(minutes)
        return start + ":" + String(whole % 60).padStart(2, "0")
    }
}
