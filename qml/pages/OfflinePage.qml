import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    property string query: ""
    readonly property var matches: {
        var tracks = downloads.tracks
        if (!query.length) return tracks
        var results = []
        for (var i = 0; i < tracks.length; ++i) {
            var t = tracks[i]
            if ([t.trkTitle, t.trkArtist, t.trkAlbum].join(" ").toLowerCase().indexOf(query) >= 0)
                results.push(t)
        }
        return results
    }
    allowedOrientations: defaultAllowedOrientations

    SilicaListView {
        id: view
        anchors.fill: parent
        anchors.bottomMargin: bar.height
        clip: true
        model: page.matches
        header: Column {
            width: view.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Hors connexion") }
            TextField {
                width: parent.width
                visible: downloads.tracks.length > 0
                placeholderText: qsTr("Titre, artiste ou album")
                label: qsTr("Rechercher hors connexion")
                onTextChanged: page.query = text.trim().toLowerCase()
                EnterKey.onClicked: focus = false
            }
            Label {
                visible: page.query.length > 0 && !page.matches.length
                x: Theme.horizontalPageMargin
                text: qsTr("Aucun résultat")
                color: Theme.highlightColor
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: downloads.tracks.length
                    ? downloads.tracks.length + qsTr(" morceaux · ")
                      + (downloads.bytes / 1048576).toFixed(1) + qsTr(" Mio")
                    : qsTr("Appui long sur un morceau pour le télécharger. Pour un album entier, tirez le menu de sa liste de morceaux.")
            }
            Label {
                visible: !downloads.pending && text.length > 0
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                text: downloads.status
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: downloads.pending > 0
                text: qsTr("Annuler les téléchargements")
                onClicked: downloads.cancel()
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: downloads.tracks.length > 0
                text: qsTr("Lecture aléatoire")
                enabled: page.matches.length > 0
                onClicked: player.playRandom(page.matches)
            }
            Item { width: 1; height: Theme.paddingMedium }
        }
        delegate: TrackDelegate {
            width: view.width
            track: modelData
            offline: true
            imageId: modelData.imageId
            trackTitle: modelData.trkTitle
            trackArtist: modelData.trkArtist
            trackAlbum: modelData.trkAlbum
            isCurrent: player.currentId === modelData.trackId
            onClicked: player.play(page.matches, index)
        }
        VerticalScrollDecorator {}
    }

    PlayerBar {
        id: bar
        anchors.bottom: parent.bottom
        width: parent.width
    }
}
