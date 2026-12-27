import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations

    SilicaListView {
        id: view
        anchors.fill: parent
        clip: true
        model: jellyfin.playlists
        header: PageHeader { title: qsTr("Playlists") }
        footer: Item { width: parent.width; height: playerBar.height }

        delegate: ListItem {
            width: ListView.view.width
            CoverArt {
                id: art
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                imageId: modelData.itemId
            }
            Label {
                x: art.x + art.width + Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.name
                font.pixelSize: Theme.fontSizeMedium
                elide: Text.ElideRight
                width: parent.width - x - Theme.horizontalPageMargin
            }
            onClicked: pageStack.push(Qt.resolvedUrl("TracksPage.qml"),
                                      { kind: "playlist", albumId: modelData.itemId,
                                        heading: modelData.name })
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: jellyfin.busy
        visible: running
        size: BusyIndicatorSize.Large
    }

    PlayerBar {
        id: playerBar
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
    }

    Component.onCompleted: jellyfin.loadPlaylists()
}