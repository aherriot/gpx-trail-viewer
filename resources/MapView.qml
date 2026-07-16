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

    MapPolyline {
        id: trailLine
        line.width: 3
        line.color: "blue"
        path: []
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
}
