// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtLocation
import QtPositioning

// MapView adds drag, wheel and pinch handling on top of the plain Map item.
MapView {
    id: root

    map.plugin: Plugin {
        name: "osm"

        // The tile server requires a user agent that identifies the application.
        PluginParameter {
            name: "osm.useragent"
            value: "GroundSeen/" + Application.version
        }
        PluginParameter {
            name: "osm.mapping.custom.host"
            value: "https://tile.openstreetmap.org/"
        }
        PluginParameter {
            name: "osm.mapping.custom.datacopyright"
            value: "<a href='https://www.openstreetmap.org/copyright'>OpenStreetMap</a> contributors"
        }
        // Skip Qt's own provider list: we only use the server above.
        PluginParameter {
            name: "osm.mapping.providersrepository.disabled"
            value: true
        }
        // The tile server forbids loading tiles the user is not looking at.
        PluginParameter {
            name: "osm.mapping.prefetching_style"
            value: "NoPrefetching"
        }
    }

    // Default home position of the ArduPilot simulator.
    map.center: QtPositioning.coordinate(-35.3633, 149.1652)
    map.zoomLevel: 14

    Component.onCompleted: {
        for (const mapType of map.supportedMapTypes) {
            if (mapType.style === MapType.CustomMap)
                map.activeMapType = mapType
        }
    }
}
