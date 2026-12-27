import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

// Full-text search over the library (audio items): type a title or an
// artist, tap the results to play them.
Page {
    id: page
    allowedOrientations: defaultAllowedOrientations

    PageHeader { title: qsTr("Recherche") }

    Column {
        id: searchBox
        width: parent.width - 2 * Theme.horizontalPageMargin
        anchors {
            top: parent.top
            topMargin: parent.height / 7
            horizontalCenter: parent.horizontalCenter
        }
        spacing: Theme.paddingMedium

        TextField {
            id: searchField
            width: parent.width
            label: qsTr("Rechercher")
            placeholderText: qsTr("Titre, artiste…")
            EnterKey.onClicked: jellyfin.search(text)
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Rechercher")
            enabled: !jellyfin.busy && searchField.text.trim().length > 0
            onClicked: jellyfin.search(searchField.text)
        }
    }

    SilicaListView {
        anchors {
            top: searchBox.bottom
            topMargin: Theme.paddingLarge
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }
        clip: true
        model: jellyfin.searchResults

        delegate: TrackDelegate {
            width: ListView.view.width
            trackTitle: modelData.trkTitle
            trackArtist: modelData.trkArtist
            trackAlbum: modelData.trkAlbum
            imageId: modelData.imageId
            track: modelData
            isCurrent: player.currentId === modelData.trackId
            onClicked: player.play(jellyfin.searchResults, index)
        }

        footer: Item { width: parent.width; height: playerBar.height }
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
}