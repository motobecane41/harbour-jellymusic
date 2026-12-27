import QtQuick 2.6
import Sailfish.Silica 1.0
import JellyMusic 1.0

// Album/artist/genre thumbnail with disk-cached artwork (CoverLoader fetches
// once, later starts read the local copy) and a graceful placeholder: the
// note tile shows while loading and stays when the item has no artwork (404).
Item {
    id: root

    property string imageId: ""
    property int requestWidth: 200

    width: 120
    height: 120

    CoverLoader { id: loader }

    function refresh() {
        if (root.imageId.length > 0 && root.imageId.indexOf("file:") !== 0)
            loader.load(jellyfin.imageUrl(root.imageId, root.requestWidth))
        else
            loader.clear()
    }

    Component.onCompleted: refresh()
    onImageIdChanged: refresh()

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Theme.rgba(Theme.highlightBackgroundColor, 0.25)

        Label {
            anchors.centerIn: parent
            text: "♪"
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.secondaryColor
        }
    }

    Image {
        id: art
        anchors.fill: parent
        source: root.imageId.indexOf("file:") === 0 ? root.imageId : loader.url
        fillMode: Image.PreserveAspectCrop
        smooth: true
        visible: status === Image.Ready
    }
}