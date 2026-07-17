import QtQuick
import QtLocation
import QtPositioning

Map {
    id: map
    anchors.fill: parent
    plugin: Plugin {
        name: "osm"
        PluginParameter { name: "osm.mapping.providersrepository.disabled"; value: true }
        PluginParameter { name: "osm.mapping.host"; value: "https://basemaps.cartocdn.com/rastertiles/light_all/" }
        PluginParameter { name: "osm.mapping.copyright"; value: "© CARTO, © OpenStreetMap contributors" }
    }
    center: QtPositioning.coordinate(45.4215, -75.6972)
    zoomLevel: 14
    copyrightsVisible: false

    property real minZoom: 2
    property real maxZoom: 19

    MapPolyline {
        id: trailLine
        line.width: 3
        line.color: "blue"
        path: []
    }

    // Qt6's Map has no built-in interaction (unlike Qt5's "gesture" property).
    // Click-drag panning is wired up here via DragHandler, since regular mouse/touch
    // events reach QML fine. Wheel and native-gesture (trackpad pinch) events are NOT
    // reliably forwarded from QQuickWidget into the QML scene, so those are instead
    // handled in C++ (MapView::event) via the panBy/zoomStep/zoomBy functions below.
    DragHandler {
        target: null
        onTranslationChanged: (delta) => map.pan(-delta.x, -delta.y)
    }

    Column {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 8
        spacing: 4

        Rectangle {
            width: 32
            height: 32
            radius: 4
            color: "white"
            border.color: "#888"

            Text {
                anchors.centerIn: parent
                text: "+"
                font.pixelSize: 18
            }

            MouseArea {
                anchors.fill: parent
                onClicked: map.zoomLevel = Math.min(map.maxZoom, map.zoomLevel + 1)
            }
        }

        Rectangle {
            width: 32
            height: 32
            radius: 4
            color: "white"
            border.color: "#888"

            Text {
                anchors.centerIn: parent
                text: "−"
                font.pixelSize: 18
            }

            MouseArea {
                anchors.fill: parent
                onClicked: map.zoomLevel = Math.max(map.minZoom, map.zoomLevel - 1)
            }
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 4
        color: "white"
        opacity: 0.7
        width: attribution.width + 8
        height: attribution.height + 4

        Text {
            id: attribution
            anchors.centerIn: parent
            text: "© CARTO, © OpenStreetMap contributors"
            font.pixelSize: 10
        }
    }

    Component.onCompleted: {
        for (var i = 0; i < supportedMapTypes.length; i++) {
            if (supportedMapTypes[i].style === Map.StreetMap) {
                activeMapType = supportedMapTypes[i]
                break
            }
        }
    }

    function setPath(coords) {
        trailLine.path = coords
        if (coords.length > 0)
            map.fitViewportToMapItems()
    }

    // Called from C++ (MapView::event) for trackpad two-finger scroll.
    function panBy(dx, dy) {
        map.pan(dx, dy)
    }

    // Called from C++ for a physical mouse wheel notch.
    function zoomStep(steps) {
        map.zoomLevel = Math.max(map.minZoom, Math.min(map.maxZoom, map.zoomLevel + steps))
    }

    // Called from C++ for a macOS trackpad pinch (QNativeGestureEvent).
    function zoomBy(delta) {
        map.zoomLevel = Math.max(map.minZoom, Math.min(map.maxZoom, map.zoomLevel + Math.log2(1 + delta)))
    }
}
