import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations

    property string kind: "album"
    property string albumId: ""
    property string heading: qsTr("Morceaux")
    property string sortBy: "SortName"   // or "DateCreated" (most recent)

    function loadTracks() {
        if (kind !== "album")
            jellyfin.loadCollection(kind, albumId)
        else if (albumId.length > 0)
            jellyfin.loadAlbumTracks(albumId, sortBy)
    }

    // Fixed top bar (does not scroll with the list)
    HeaderCover {
        id: heroHeader
        pageOrientation: page.orientation
        width: parent.width
        imageId: albumId
        title: heading
    }

    SilicaListView {
        id: view
        anchors {
            top: heroHeader.bottom
            left: parent.left
            right: parent.right
            bottom: playerBar.top
        }
        clip: true
        model: jellyfin.tracksModel
        PullDownMenu {
            MenuItem {
                text: page.kind === "album" ? qsTr("Télécharger l’album") : qsTr("Télécharger la liste")
                enabled: !jellyfin.busy && !jellyfin.error.length && jellyfin.tracks.length > 0
                onClicked: downloads.add(jellyfin.tracks)
            }
        }
        footer: Column {
            width: view.width
            spacing: Theme.paddingSmall

            Button {
                anchors { horizontalCenter: parent.horizontalCenter }
                visible: page.kind === "album"
                text: qsTr("Trier : ") + (page.sortBy === "SortName"
                      ? qsTr("Nom") : qsTr("Plus récents"))
                enabled: !jellyfin.busy
                onClicked: {
                    page.sortBy = page.sortBy === "SortName"
                                  ? "DateCreated" : "SortName"
                    page.loadTracks()
                }
            }
            Button {
                anchors { horizontalCenter: parent.horizontalCenter }
                text: qsTr("Lecture aléatoire")
                enabled: jellyfin.tracks.length > 0 && !jellyfin.busy
                onClicked: player.playRandom(jellyfin.tracks)
            }
        }

        delegate: TrackDelegate {
            width: ListView.view.width
            trackTitle: rowData.trkTitle + (page.kind === "popular" ? " · " + rowData.plays + qsTr(" écoutes") : "")
            trackArtist: rowData.trkArtist
            trackAlbum: rowData.trkAlbum
            imageId: rowData.imageId
            track: rowData
            isCurrent: player.currentId === rowData.trackId
            onClicked: player.play(jellyfin.tracks, index)
        }

        ViewPlaceholder {
            enabled: !view.count && !jellyfin.busy
            text: jellyfin.error || qsTr("Aucun morceau")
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

    Component.onCompleted: loadTracks()
}