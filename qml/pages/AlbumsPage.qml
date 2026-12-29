import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    property string sortBy: "SortName"
    allowedOrientations: defaultAllowedOrientations

    property string artistId: ""
    property string artistName: ""
    // When opened from the genres page: albums of that genre instead
    property string genreId: ""
    property string genreName: ""

    SilicaListView {
        id: view
        header: HeaderCover {
            pageOrientation: page.orientation
            width: view.width
            imageId: page.genreId.length > 0 ? page.genreId : page.artistId
            title: genreName.length > 0 ? genreName
                   : (artistName.length > 0 ? artistName : qsTr("Tous les albums"))
        }

        PullDownMenu {
            MenuItem {
                visible: page.genreId.length > 0
                enabled: !jellyfin.busy
                text: qsTr("Lecture aléatoire du genre")
                onClicked: jellyfin.shuffleGenre(page.genreId)
            }
            MenuItem {
                text: page.sortBy === "SortName" ? qsTr("Plus récents") : qsTr("Nom")
                onClicked: {
                    page.sortBy = page.sortBy === "SortName" ? "DateCreated" : "SortName"
                    page.reload()
                }
            }
        }
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: playerBar.top
        }
        clip: true
        model: jellyfin.albumsModel

        delegate: ListItem {
            width: ListView.view.width
            contentHeight: Math.max(Theme.itemSizeSmall, Math.max(art.height, details.height) + 2 * Theme.paddingSmall)
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Lecture aléatoire")
                    enabled: !jellyfin.busy
                    onClicked: jellyfin.shuffleAlbum(rowData.itemId)
                }
            }
            CoverArt {
                id: art
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                imageId: rowData.itemId
            }
            Column {
                id: details
                x: art.x + art.width + Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - x - Theme.horizontalPageMargin
                spacing: Theme.paddingSmall / 2

                Label {
                    width: parent.width
                    text: rowData.name
                    font.pixelSize: Theme.fontSizeSmall
                    elide: Text.ElideRight
                }
                Label {
                    width: parent.width
                    visible: rowData.artist.length > 0
                    text: rowData.artist
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    elide: Text.ElideRight
                }
            }
            onClicked: pageStack.push(Qt.resolvedUrl("TracksPage.qml"),
                                      { albumId: rowData.itemId,
                                        heading: rowData.name })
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

    Component.onCompleted: reload()
    function reload() {
        if (genreId.length)
            jellyfin.loadGenreAlbums(genreId, sortBy)
        else
            jellyfin.loadAlbums(artistId, sortBy)
    }
}
