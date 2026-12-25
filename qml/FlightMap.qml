// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtLocation
import QtPositioning
import QtQuick.Controls.Basic
import QtQuick.Shapes

// MapView adds drag, wheel and pinch handling on top of the plain Map item.
MapView {
    id: root

    property alias track: trackLine.path
    // Objects with "coordinate", "warning" and "title".
    property alias markers: markerView.model
    property var vehicle: QtPositioning.coordinate()
    property real headingDeg: 0

    signal markerClicked(int index)

    clip: true

    function showCoordinate(coordinate) {
        map.center = coordinate
    }

    function showTrack() {
        if (track.length > 1)
            map.fitViewportToGeoShape(trackLine.geoShape, 60)
    }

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
    map.zoomLevel: 16.5

    MapPolyline {
        id: trackLine

        line.width: 3
        line.color: "#1769c4"
    }

    MapItemView {
        id: markerView

        delegate: MapQuickItem {
            id: marker

            required property int index
            required property var modelData

            coordinate: modelData.coordinate
            visible: coordinate.isValid
            anchorPoint: Qt.point(dot.width / 2, dot.height / 2)

            sourceItem: EventIcon {
                id: dot

                implicitWidth: 22
                warning: marker.modelData.warning
                border.color: Theme.background
                border.width: 2

                HoverHandler {
                    id: hover
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    onTapped: root.markerClicked(marker.index)
                }
                ToolTip.visible: hover.hovered
                ToolTip.text: marker.modelData.title
            }
        }
    }

    MapQuickItem {
        id: vehicleItem

        coordinate: root.vehicle
        visible: coordinate.isValid
        anchorPoint: Qt.point(15, 15)
        z: 1

        // The map rotates a source item around its corner, so the arrow needs a parent.
        sourceItem: Item {
            objectName: "vehicleArrow"
            width: 30
            height: 30

            Shape {
                anchors.fill: parent
                rotation: root.headingDeg - root.map.bearing
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: "#ffffff"
                    strokeColor: Theme.background
                    strokeWidth: 2
                    startX: 15
                    startY: 2

                    PathLine { x: 25; y: 27 }
                    PathLine { x: 15; y: 21 }
                    PathLine { x: 5; y: 27 }
                    PathLine { x: 15; y: 2 }
                }
            }
        }
    }

    Component.onCompleted: {
        // MapView is not a Map itself, so its overlays have to be added by hand.
        map.addMapItem(trackLine)
        map.addMapItemView(markerView)
        map.addMapItem(vehicleItem)

        for (const mapType of map.supportedMapTypes) {
            if (mapType.style === MapType.CustomMap)
                map.activeMapType = mapType
        }
    }
}
