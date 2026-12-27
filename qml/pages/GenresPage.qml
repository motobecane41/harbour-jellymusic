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
        model: jellyfin.genres
        header: PageHeader { title: qsTr("Genres") }
        footer: Item { width: parent.width; height: playerBar.height }

        delegate: ListItem {
            width: ListView.view.width
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Lecture aléatoire")
                    enabled: !jellyfin.busy
                    onClicked: jellyfin.shuffleGenre(modelData.itemId)
                }
            }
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
            // A genre drills down to its albums (then album -> tracks)
            onClicked: pageStack.push(Qt.resolvedUrl("AlbumsPage.qml"),
                                      { genreId: modelData.itemId,
                                        genreName: modelData.name })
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

    Component.onCompleted: jellyfin.loadGenres()
}